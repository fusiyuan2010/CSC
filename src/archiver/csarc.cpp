#include <csa_common.h>
#include <csa_indexpack.h>
#include <csa_worker.h>
#include <csc_enc.h>
#include <csc_dec.h>
#include <algorithm>
#include <atomic>
#include <csc_options.h>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
constexpr uint32_t version = 0x20130331;
constexpr size_t headerSize = 24;
constexpr uint32_t MiB = 1 << 20;

struct Options {
    char command;
    fs::path archive;
    fs::path output = ".";
    vector<string> files;
    bool recursive = false;
    bool overwrite = false;
    bool verbose = false;
    int threads = 1;
    int split = 1;
    int level = 2;
    uint32_t dictSize = 32000000;
};

void usage() {
    std::cerr << "CSArc " CSC_VERSION "\n"
                 "Usage: csarc <command> [options] archive [files...]\n"
                 "  a   Create archive    -r recurse   -f overwrite   -m1..5 level\n"
                 "                        -d32k..1024m dictionary   -p1..255 split a single file\n"
                 "  x   Extract files     -o directory\n"
                 "  l   List contents     -v show fragments and checksums\n"
                 "  t   Test archive\n"
                 "  -t1..8 sets the number of worker threads.\n";
}

Options parseArgs(const vector<string> &args) {
    if (args.size() < 3 || args[1].size() != 1 || string("axlt").find(args[1]) == string::npos)
        throw std::invalid_argument("Expected a, x, l or t and an archive name");
    Options opt;
    opt.command = args[1][0];
    size_t i = 2;
    while (i < args.size() && args[i][0] == '-') {
        const string &arg = args[i++];
        if (arg == "--")
            break;
        if (arg == "-r")
            opt.recursive = true;
        else if (arg == "-v")
            opt.verbose = true;
        else if (arg == "-f")
            opt.overwrite = true;
        else if (arg[1] == 'o') {
            if (arg == "-o" && i == args.size())
                throw std::invalid_argument("Missing output directory");
            opt.output = fs::u8path(arg == "-o" ? args[i++] : arg.substr(2));
            if (opt.output.empty())
                throw std::invalid_argument("Empty output directory");
        } else if (arg[1] == 'm')
            opt.level = number(arg, 1, 5);
        else if (arg[1] == 't')
            opt.threads = number(arg, 1, 8);
        else if (arg[1] == 'p')
            opt.split = number(arg, 1, 255);
        else if (arg[1] == 'd')
            opt.dictSize = number(arg, 32 * 1024, 1024 * MiB);
        else
            throw std::invalid_argument("Unknown option: " + arg);
    }
    if (i == args.size() || args[i].empty())
        throw std::invalid_argument("Missing archive name");
    opt.archive = fs::u8path(args[i++]);
    opt.files.assign(args.begin() + i, args.end());
    if (opt.command == 'a' && opt.files.empty())
        throw std::invalid_argument("No input files");
    return opt;
}

bool sameChar(unsigned char a, unsigned char b) {
#ifdef _WIN32
    return std::tolower(a) == std::tolower(b);
#else
    return a == b;
#endif
}

bool matches(const char *pattern, const char *name) {
    const char *star = nullptr, *retry = nullptr;
    while (*name) {
        if (!*pattern && *name == '/')
            return true;
        if (*pattern == '*') {
            star = ++pattern;
            retry = name;
        } else if (*pattern == '?' || sameChar(*pattern, *name)) {
            if (*pattern == '/' && !pattern[1])
                return true;
            ++pattern;
            ++name;
        } else if (star) {
            pattern = star;
            name = ++retry;
        } else
            return false;
    }
    while (*pattern == '*')
        ++pattern;
    return !*pattern;
}

bool selected(const Options &opt, const string &name) {
    return opt.files.empty() ||
           std::any_of(opt.files.begin(), opt.files.end(), [&](const string &pattern) {
               return matches(pattern.c_str(), name.c_str());
           });
}

struct IndexReader : ISeqInStream {
    const vector<char> &data;
    size_t pos = 0;
    static int read(void *p, void *buf, size_t *size) {
        auto &r = *static_cast<IndexReader *>(p);
        *size = std::min(*size, r.data.size() - r.pos);
        memcpy(buf, r.data.data() + r.pos, *size);
        r.pos += *size;
        return 0;
    }
};

struct IndexWriter : ISeqOutStream {
    vector<char> data;
    size_t limit;
    static size_t write(void *p, const void *buf, size_t size) {
        auto &w = *static_cast<IndexWriter *>(p);
        if (size > w.limit - w.data.size())
            return 0;
        const char *src = static_cast<const char *>(buf);
        w.data.insert(w.data.end(), src, src + size);
        return size;
    }
};

void writeIndex(std::ofstream &out, const FileIndex &files, const ABIndex &blocks) {
    auto data = PackIndex(files, blocks);
    IndexReader reader{{IndexReader::read}, data};
    IndexWriter writer{{IndexWriter::write}, {}, UINT32_MAX - CSC_PROP_SIZE};
    CSCProps props;
    CSCEncProps_Init(&props, 256 * 1024, 2);
    auto encoder = CSCEnc_Create(&props, &writer, nullptr);
    if (!encoder)
        throw std::runtime_error("Cannot create index encoder");
    bool ok = CSCEnc_Encode(encoder, &reader, nullptr) == 0 && CSCEnc_Encode_Flush(encoder) == 0;
    CSCEnc_Destroy(encoder);
    if (!ok)
        throw std::runtime_error("Cannot compress index");

    char header[headerSize] = "CSA";
    Put4(version, header + 3);
    header[7] = '2';
    Put8(out.tellp(), header + 8);
    Put4(CSC_PROP_SIZE + writer.data.size(), header + 16);
    Put4(data.size(), header + 20);

    uint8_t buf[CSC_PROP_SIZE];
    CSCEnc_WriteProperties(&props, buf, 0);
    out.write(reinterpret_cast<char *>(buf), sizeof(buf));
    out.write(writer.data.data(), writer.data.size());
    out.seekp(0).write(header, sizeof(header));
    out.close();
    if (!out)
        throw std::runtime_error("Cannot write archive index");
}

bool readIndex(const fs::path &path, FileIndex &files, ABIndex &blocks) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in)
        throw std::runtime_error("Cannot open " + path.u8string());
    uint64_t length = in.tellg();
    char header[headerSize];
    if (!in.seekg(0).read(header, sizeof(header)))
        return false;
    uint32_t ver, compressed, raw;
    uint64_t pos;
    Get4(ver, header + 3);
    Get8(pos, header + 8);
    Get4(compressed, header + 16);
    Get4(raw, header + 20);
    if (memcmp(header, "CSA", 3) || ver != version || header[7] != '2' || pos < headerSize ||
        pos > length || compressed > length - pos || compressed <= CSC_PROP_SIZE || raw < 8)
        return false;

    vector<char> data(compressed);
    if (!in.seekg(pos).read(data.data(), data.size()))
        return false;
    IndexReader reader{{IndexReader::read}, data, CSC_PROP_SIZE};
    IndexWriter writer{{IndexWriter::write}, {}, raw};
    CSCProps props;
    CSCDec_ReadProperties(&props, reinterpret_cast<uint8_t *>(data.data()));
    auto decoder = CSCDec_Create(&props, &reader, nullptr);
    if (!decoder)
        return false;
    int result = CSCDec_Decode(decoder, &writer, nullptr);
    CSCDec_Destroy(decoder);
    return result == 0 && writer.data.size() == raw && UnpackIndex(files, blocks, writer.data, pos);
}

template <class Work> void runTasks(vector<MainTask> &tasks, int threads, Work work) {
    if (tasks.empty())
        return;
    std::sort(tasks.begin(), tasks.end(),
              [](const auto &a, const auto &b) { return a.total_size > b.total_size; });
    uint64_t total = 0;
    for (const auto &task : tasks)
        total += task.total_size;
    Progress progress(total);
    std::atomic<size_t> next{0};
    std::atomic<bool> failed{false};
    auto run = [&] {
        while (!failed) {
            size_t i = next++;
            if (i >= tasks.size())
                return;
            if (!work(tasks[i], progress))
                failed = true;
        }
    };
    vector<std::thread> workers;
    for (int i = 1; i < threads && size_t(i) < tasks.size(); ++i)
        workers.emplace_back(run);
    run();
    for (auto &worker : workers)
        worker.join();
    if (failed)
        throw std::runtime_error("Archive operation failed");
    progress.update(0, true);
}

vector<MainTask> makeTasks(FileIndex &files, int split) {
    vector<IterFileEntry> entries;
    for (auto it = files.begin(); it != files.end(); ++it) {
        if (!it->second.esize)
            continue;
        auto &ext = it->second.ext;
        auto dot = it->first.find_last_of("./");
        if (dot != string::npos && it->first[dot] == '.') {
            ext = it->first.substr(dot + 1, 4);
            for (auto &c : ext)
                c = std::tolower(static_cast<unsigned char>(c));
        }
        entries.push_back(it);
    }
    vector<MainTask> tasks;
    if (entries.size() == 1) {
        const auto &[name, entry] = *entries.front();
        uint64_t size = entry.esize;
        uint64_t chunk = std::max<uint64_t>(MiB, (size + split - 1) / split);
        for (uint64_t off = 0; off < size; off += chunk)
            tasks.emplace_back().add(name, off, std::min(chunk, size - off));
        return tasks;
    }

    std::stable_sort(entries.begin(), entries.end(), [](auto a, auto b) {
        const auto &x = a->second;
        const auto &y = b->second;
        if (x.ext != y.ext)
            return x.ext < y.ext;
        return std::max(x.esize, y.esize) > 65536 && x.esize < y.esize;
    });
    string lastExt;
    for (auto it : entries) {
        const auto &[name, entry] = *it;
        if (tasks.empty() || (entry.ext != lastExt && tasks.back().total_size > 65536))
            tasks.emplace_back();
        auto &task = tasks.back();
        task.add(name, 0, entry.esize, task.total_size);
        lastExt = entry.ext;
    }
    return tasks;
}

void add(const Options &opt) {
    bool exists = fs::exists(opt.archive);
    if (exists && !opt.overwrite)
        throw std::runtime_error("Archive already exists, use -f to overwrite");
    FileIndex files;
    for (const auto &name : opt.files) {
        auto path = fs::u8path(name);
        if (std::find(path.begin(), path.end(), "..") != path.end())
            path = fs::canonical(path);
        scan(files, path, opt.recursive);
    }
    if (files.empty())
        throw std::runtime_error("No input files");
    if (exists)
        for (const auto &[name, entry] : files)
            if (fs::equivalent(opt.archive, fs::u8path(name)))
                throw std::runtime_error("Archive is also an input file");

    auto tasks = makeTasks(files, opt.split);
    ABIndex blocks;
    for (uint32_t i = 0; i < tasks.size(); ++i) {
        tasks[i].ab_id = i;
        blocks.try_emplace(i);
    }
    std::ofstream out(opt.archive, std::ios::binary);
    if (!out.seekp(headerSize))
        throw std::runtime_error("Cannot create " + opt.archive.u8string());
    std::mutex lock;
    runTasks(tasks, opt.threads, [&](MainTask &task, Progress &progress) {
        return compressTask(task, blocks.at(task.ab_id), out, lock, opt.level, opt.dictSize,
                            progress);
    });
    for (const auto &task : tasks)
        for (const auto &b : task.filelist)
            files.at(b.filename)
                .frags.push_back({task.ab_id, b.checksum, b.posblock, b.size, b.off});
    writeIndex(out, files, blocks);
    std::cout << "Compressed Size: " << fs::file_size(opt.archive) << '\n';
}

void list(const Options &opt, const FileIndex &files) {
    for (const auto &[name, entry] : files) {
        if (!selected(opt, name))
            continue;
        if (opt.verbose) {
            for (size_t i = 0; i < entry.frags.size(); ++i) {
                const auto &f = entry.frags[i];
                printf("Fragment %zu, in archive block %u, Adler32: 0x%08x\n", i, f.bid,
                       f.checksum);
            }
        }
        std::cout << name << ' ' << entry.esize << '\n';
    }
}

void extract(const Options &opt, const FileIndex &files, const ABIndex &blocks) {
    bool test = opt.command == 't';
    map<uint32_t, size_t> ids;
    vector<MainTask> tasks;
    struct Output {
        fs::path path;
        const FileEntry &entry;
        bool directory;
    };
    vector<Output> outputs;
    for (const auto &[name, entry] : files) {
        if (!selected(opt, name))
            continue;
        string filename = name;
        if (!test) {
            auto path = outputPath(opt.output, name);
            if (fs::exists(path) && fs::equivalent(path, opt.archive))
                throw std::runtime_error("Cannot overwrite the input archive");
            outputs.push_back({path, entry, name.back() == '/'});
            filename = path.u8string();
        }
        for (const auto &f : entry.frags) {
            if (!f.size)
                continue;
            auto [it, inserted] = ids.emplace(f.bid, tasks.size());
            if (inserted)
                tasks.emplace_back().ab_id = f.bid;
            tasks[it->second].add(filename, f.posfile, f.size, f.posblock, f.checksum);
        }
    }
    for (auto &task : tasks) {
        auto &list = task.filelist;
        std::sort(list.begin(), list.end(),
                  [](const auto &a, const auto &b) { return a.posblock < b.posblock; });
    }
    for (const auto &[path, entry, dir] : outputs) {
        auto parent = dir ? path : path.parent_path();
        if (!parent.empty())
            fs::create_directories(parent);
        if (!dir && !std::ofstream(path, std::ios::binary))
            throw std::runtime_error("Cannot create " + path.u8string());
    }
    runTasks(tasks, opt.threads, [&](const MainTask &task, Progress &progress) {
        return decompressTask(task, blocks.at(task.ab_id), opt.archive, test, progress);
    });
    for (auto it = outputs.rbegin(); it != outputs.rend(); ++it)
        restoreAttributes(it->path, it->entry);
}
} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
    vector<string> args;
    for (int i = 0; i < argc; ++i)
        args.push_back(fs::path(argv[i]).generic_u8string());
#else
int main(int argc, char **argv) {
    vector<string> args(argv, argv + argc);
#endif
    if (args.size() == 2 && args[1] == "--version") {
        std::cout << "CSArc " CSC_VERSION "\n";
        return 0;
    }
    try {
        auto opt = parseArgs(args);
        if (opt.command == 'a') {
            add(opt);
        } else {
            FileIndex files;
            ABIndex blocks;
            if (!readIndex(opt.archive, files, blocks))
                throw std::runtime_error("Unsupported archive version or damaged index");
            if (opt.command == 'l')
                list(opt, files);
            else
                extract(opt, files, blocks);
        }
        return 0;
    } catch (const std::invalid_argument &e) {
        std::cerr << e.what() << '\n';
        usage();
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
    }
    return 1;
}
