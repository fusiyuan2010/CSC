#pragma once

#include <csa_typedef.h>
#include <filesystem>

namespace fs = std::filesystem;

void scan(FileIndex &index, const fs::path &path, bool recurse);
fs::path outputPath(const fs::path &root, const string &name);
void restoreAttributes(const fs::path &path, const FileEntry &entry);
