#pragma once

#include <chrono>
#include <cstdint>
#include <mutex>

class Progress {
    std::mutex mutex_;
    std::chrono::steady_clock::time_point next_;
    uint64_t done_ = 0;
    uint64_t total_;

  public:
    explicit Progress(uint64_t total) : total_(total) {}
    void update(uint64_t bytes, bool final = false);
};
