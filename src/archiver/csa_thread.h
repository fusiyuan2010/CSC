#pragma once

#include <condition_variable>
#include <mutex>
#include <vector>

// A single producer and a single consumer share each queue.
class BlockQueue {
    std::mutex mutex_;
    std::condition_variable changed_;
    std::vector<char> pending_;
    bool closed_ = false;

  public:
    bool push(std::vector<char> &block) {
        std::unique_lock<std::mutex> lock(mutex_);
        changed_.wait(lock, [&] { return closed_ || pending_.empty(); });
        if (closed_)
            return false;
        pending_.swap(block);
        changed_.notify_one();
        return true;
    }

    bool pop(std::vector<char> &block) {
        std::unique_lock<std::mutex> lock(mutex_);
        changed_.wait(lock, [&] { return closed_ || !pending_.empty(); });
        if (pending_.empty())
            return false;
        block.clear();
        pending_.swap(block);
        changed_.notify_one();
        return true;
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
        changed_.notify_all();
    }
};
