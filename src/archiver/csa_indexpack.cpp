#include <csa_indexpack.h>
#include <string.h>
#include <algorithm>
#include <stdexcept>

char *Put8(uint64_t i, char *buf) {
    for (int j = 0; j < 8; j++) {
        *buf++ = (i & 0xFF);
        i >>= 8;
    }
    return buf;
}

char *Get8(uint64_t &i, char *buf) {
    i = 0;
    for (int j = 7; j >= 0; j--) {
        i = (i << 8) + (uint8_t)buf[j];
    }
    return buf + 8;
}

char *Get8(int64_t &i, char *buf) {
    uint64_t j;
    char *ret = Get8(j, buf);
    i = j;
    return ret;
}

char *Put4(uint32_t i, char *buf) {
    for (int j = 0; j < 4; j++) {
        *buf++ = (i & 0xFF);
        i >>= 8;
    }
    return buf;
}

char *Get4(uint32_t &i, char *buf) {
    i = 0;
    for (int j = 3; j >= 0; j--) {
        i = (i << 8) + (uint8_t)buf[j];
    }
    return buf + 4;
}

vector<char> PackIndex(const FileIndex &files, const ABIndex &blocks) {
    uint64_t size = 8;
    for (const auto &[name, entry] : files)
        size += 29 + name.size() + 32 * entry.frags.size();
    for (const auto &[id, group] : blocks)
        size += 12 + 16 * group.blocks.size();
    if (size > UINT32_MAX)
        throw std::runtime_error("Archive index too large");

    vector<char> data(size);
    char *p = Put4(files.size(), data.data());
    for (const auto &[name, entry] : files) {
        p = Put4(name.size(), p);
        p = std::copy(name.begin(), name.end(), p);
        p = Put8(entry.edate, p);
        p = Put8(entry.esize, p);
        p = Put8(entry.eattr, p);
        *p++ = entry.frags.size();
        for (const auto &f : entry.frags) {
            p = Put4(f.bid, p);
            p = Put4(f.checksum, p);
            p = Put8(f.posblock, p);
            p = Put8(f.size, p);
            p = Put8(f.posfile, p);
        }
    }
    p = Put4(blocks.size(), p);
    for (const auto &[id, group] : blocks) {
        p = Put8(id, p);
        p = Put4(group.blocks.size(), p);
        for (const auto &block : group.blocks) {
            p = Put8(block.off, p);
            p = Put8(block.size, p);
        }
    }
    return data;
}

bool UnpackIndex(FileIndex &files, ABIndex &blocks, vector<char> &data, uint64_t indexPos) {
    if (data.size() < 8)
        return false;
    char *p = data.data();
    const char *end = p + data.size();
    uint32_t count;
    p = Get4(count, p);
    for (uint32_t i = 0; i < count; ++i) {
        if (end - p < 29)
            return false;
        uint32_t len;
        p = Get4(len, p);
        if (!len || len > end - p - 25 || memchr(p, 0, len))
            return false;
        string name(p, len);
        p += len;
        auto [it, inserted] = files.try_emplace(name);
        if (!inserted)
            return false;
        auto &entry = it->second;
        p = Get8(entry.edate, p);
        p = Get8(entry.esize, p);
        p = Get8(entry.eattr, p);
        unsigned n = static_cast<uint8_t>(*p++);
        if (entry.esize < 0 || n * 32 > end - p)
            return false;
        entry.frags.resize(n);
        for (auto &f : entry.frags) {
            p = Get4(f.bid, p);
            p = Get4(f.checksum, p);
            p = Get8(f.posblock, p);
            p = Get8(f.size, p);
            p = Get8(f.posfile, p);
        }
        std::sort(entry.frags.begin(), entry.frags.end(),
                  [](const auto &a, const auto &b) { return a.posfile < b.posfile; });
        uint64_t off = 0;
        for (const auto &f : entry.frags) {
            if (f.posfile != off || f.size > uint64_t(entry.esize) - off ||
                f.posblock > UINT64_MAX - f.size)
                return false;
            off += f.size;
        }
        if (off != uint64_t(entry.esize))
            return false;
    }

    if (end - p < 4)
        return false;
    p = Get4(count, p);
    for (uint32_t i = 0; i < count; ++i) {
        if (end - p < 12)
            return false;
        uint64_t id;
        uint32_t n;
        p = Get8(id, p);
        p = Get4(n, p);
        if (!n || n > (end - p) / 16 || blocks.count(id))
            return false;
        auto &group = blocks[id].blocks;
        group.resize(n);
        for (auto &block : group) {
            p = Get8(block.off, p);
            p = Get8(block.size, p);
            if (block.off < 24 || block.off > indexPos || !block.size ||
                block.size > indexPos - block.off)
                return false;
        }
    }
    for (const auto &[name, entry] : files)
        for (const auto &f : entry.frags)
            if (f.size && !blocks.count(f.bid))
                return false;

    return p == end;
}
