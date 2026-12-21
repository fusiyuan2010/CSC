#include <csa_progress.h>
#include <algorithm>
#include <cstdio>
#include <string>

void Progress::update(uint64_t bytes, bool final) {
    std::lock_guard<std::mutex> lock(mutex_);
    done_ += bytes;
    auto now = std::chrono::steady_clock::now();
    if (!final && (now < next_ || done_ == total_))
        return;
    next_ = now + std::chrono::milliseconds(300);

    int percent = total_ ? int(100.0 * std::min(done_, total_) / total_) : 100;
    std::string bar(50, ' ');
    std::fill_n(bar.begin(), percent / 2, '=');
    if (percent < 100)
        bar[percent / 2] = '>';
    fprintf(stderr, "\r[%s] %3d%% done%s", bar.c_str(), percent, final ? "\n" : "");
}
