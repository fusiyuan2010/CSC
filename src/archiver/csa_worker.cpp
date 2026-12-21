#include <csa_worker.h>
#include <csa_adler32.h>
#include <csa_io.h>
#include <thread>

namespace {
constexpr size_t chunkSize = 2 << 20;

bool readBlock(std::ifstream &in, uint64_t size, BlockQueue &queue, uint32_t *checksum = nullptr) {
    while (size) {
        vector<char> buf(std::min<uint64_t>(chunkSize, size));
        if (!in.read(buf.data(), buf.size()))
            return false;
        size -= buf.size();
        if (checksum)
            *checksum =
                adler32(*checksum, reinterpret_cast<const uint8_t *>(buf.data()), buf.size());
        if (!queue.push(buf))
            break;
    }
    return true;
}

bool readFiles(MainTask &task, BlockQueue &queue) {
    for (auto &file : task.filelist) {
        file.checksum = 1;
        std::ifstream in(fs::u8path(file.filename), std::ios::binary);
        if (!in.seekg(file.off) || !readBlock(in, file.size, queue, &file.checksum)) {
            fprintf(stderr, "Cannot read %s\n", file.filename.c_str());
            return false;
        }
    }
    return true;
}

bool writeArchive(std::ofstream &out, std::mutex &lock, ArchiveBlocks &blocks, BlockQueue &queue) {
    vector<char> buf;
    while (queue.pop(buf)) {
        std::lock_guard<std::mutex> guard(lock);
        uint64_t off = out.tellp();
        if (!out.write(buf.data(), buf.size()))
            return false;
        blocks.blocks.push_back({off, buf.size()});
    }
    return true;
}

bool readArchive(const fs::path &path, const ArchiveBlocks &blocks, BlockQueue &queue) {
    std::ifstream in(path, std::ios::binary);
    for (const auto &block : blocks.blocks)
        if (!in.seekg(block.off) || !readBlock(in, block.size, queue))
            return false;
    return true;
}

bool writeFiles(const MainTask &task, bool test, BlockQueue &queue, Progress &progress) {
    vector<char> buf;
    uint64_t pos = 0;
    size_t offset = 0;
    for (const auto &file : task.filelist) {
        std::fstream out;
        if (!test) {
            out.open(fs::u8path(file.filename), std::ios::binary | std::ios::in | std::ios::out);
            if (!out.seekp(file.off))
                return false;
        }
        uint32_t checksum = 1;
        uint64_t remaining = file.size;
        while (remaining) {
            if (offset == buf.size()) {
                if (!queue.pop(buf))
                    return false;
                offset = 0;
            }
            if (pos < file.posblock) {
                size_t skip = std::min<uint64_t>(file.posblock - pos, buf.size() - offset);
                offset += skip;
                pos += skip;
                continue;
            }
            size_t n = std::min<uint64_t>(remaining, buf.size() - offset);
            const char *data = buf.data() + offset;
            if (!test && !out.write(data, n))
                return false;
            checksum = adler32(checksum, reinterpret_cast<const uint8_t *>(data), n);
            remaining -= n;
            offset += n;
            pos += n;
            progress.update(n);
        }
        if (!test) {
            out.close();
            if (!out)
                return false;
        }
        if (checksum != file.checksum) {
            fprintf(stderr, "Checksum mismatch: %s\n", file.filename.c_str());
            return false;
        }
    }
    return true;
}

// Closing either queue wakes the other end, including on errors and partial extraction.
template <class Read, class Code, class Write>
bool runTask(AsyncReader &in, AsyncWriter &out, Read read, Code code, Write write) {
    bool readOk = false, writeOk = false;
    std::thread reader([&] {
        readOk = read(in.queue);
        in.queue.close();
    });
    std::thread writer([&] {
        writeOk = write(out.queue);
        out.queue.close();
    });
    bool ok = code();
    in.queue.close();
    out.flush();
    out.queue.close();
    reader.join();
    writer.join();
    return ok && readOk && writeOk;
}

struct EncodeProgress : ICompressProgress {
    ::Progress &progress;
    uint64_t last = 0;
    static int update(void *p, UInt64 size, UInt64) {
        auto &self = *static_cast<EncodeProgress *>(p);
        self.progress.update(size - self.last);
        self.last = size;
        return 0;
    }
};
} // namespace

bool compressTask(MainTask &task, ArchiveBlocks &blocks, std::ofstream &archive, std::mutex &lock,
                  int level, uint32_t dictSize, Progress &progress) {
    AsyncReader in;
    AsyncWriter out;
    auto encode = [&] {
        CSCProps props;
        CSCEncProps_Init(&props, std::min<uint64_t>(dictSize, task.total_size), level);
        auto encoder = CSCEnc_Create(&props, &out, nullptr);
        if (!encoder)
            return false;
        uint8_t buf[CSC_PROP_SIZE];
        CSCEnc_WriteProperties(&props, buf, 0);
        out.Write(&out, buf, sizeof(buf));
        EncodeProgress callback{{EncodeProgress::update}, progress};
        bool ok = CSCEnc_Encode(encoder, &in, &callback) == 0 && CSCEnc_Encode_Flush(encoder) == 0;
        CSCEnc_Destroy(encoder);
        return ok;
    };
    return runTask(
        in, out, [&](BlockQueue &q) { return readFiles(task, q); }, encode,
        [&](BlockQueue &q) { return writeArchive(archive, lock, blocks, q); });
}

bool decompressTask(const MainTask &task, const ArchiveBlocks &blocks, const fs::path &archive,
                    bool test, Progress &progress) {
    AsyncReader in;
    AsyncWriter out;
    auto decode = [&] {
        uint8_t buf[CSC_PROP_SIZE];
        size_t size = sizeof(buf);
        in.Read(&in, buf, &size);
        if (size != sizeof(buf))
            return false;
        CSCProps props;
        CSCDec_ReadProperties(&props, buf);
        auto decoder = CSCDec_Create(&props, &in, nullptr);
        if (!decoder)
            return false;
        int result = CSCDec_Decode(decoder, &out, nullptr);
        CSCDec_Destroy(decoder);
        return result == 0;
    };
    return runTask(
        in, out, [&](BlockQueue &q) { return readArchive(archive, blocks, q); }, decode,
        [&](BlockQueue &q) { return writeFiles(task, test, q, progress); });
}
