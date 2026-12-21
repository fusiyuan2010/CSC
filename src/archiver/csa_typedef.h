#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

using std::map;
using std::string;
using std::vector;

struct FileEntry {
    int64_t edate = 0;
    int64_t esize = 0;
    int64_t eattr = 0;
    string ext;
    struct Frag {
        uint32_t bid;
        uint32_t checksum;
        uint64_t posblock;
        uint64_t size;
        uint64_t posfile;
    };
    vector<Frag> frags;
};

using FileIndex = map<string, FileEntry>;
using IterFileEntry = FileIndex::iterator;

struct FileBlock {
    string filename;
    uint64_t off;
    uint64_t size;
    uint64_t posblock;
    uint32_t checksum;
};

struct ArchiveBlocks {
    struct Block {
        uint64_t off;
        uint64_t size;
    };
    vector<Block> blocks;
};

using ABIndex = map<uint64_t, ArchiveBlocks>;

struct MainTask {
    uint64_t total_size = 0;
    uint32_t ab_id = 0;
    vector<FileBlock> filelist;

    void add(const string &name, uint64_t off, uint64_t size, uint64_t pos = 0,
             uint32_t checksum = 0) {
        filelist.push_back({name, off, size, pos, checksum});
        total_size += size;
    }
};
