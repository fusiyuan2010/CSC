#pragma once

#include <csa_typedef.h>

char *Put8(uint64_t i, char *buf);
char *Get8(uint64_t &i, char *buf);
char *Put4(uint32_t i, char *buf);
char *Get4(uint32_t &i, char *buf);
vector<char> PackIndex(const FileIndex &files, const ABIndex &blocks);
bool UnpackIndex(FileIndex &files, ABIndex &blocks, vector<char> &data, uint64_t indexPos);
