#pragma once

#include <csa_file.h>
#include <csa_progress.h>
#include <fstream>

bool compressTask(MainTask &task, ArchiveBlocks &blocks, std::ofstream &archive, std::mutex &lock,
                  int level, uint32_t dictSize, Progress &progress);
bool decompressTask(const MainTask &task, const ArchiveBlocks &blocks, const fs::path &archive,
                    bool test, Progress &progress);
