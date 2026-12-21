#pragma once

#include <csa_thread.h>
#include <csc_enc.h>
#include <csc_dec.h>
#include <algorithm>
#include <cstring>

class AsyncReader : public ISeqInStream {
    std::vector<char> block_;
    size_t pos_ = 0;

    static int read(void *stream, void *buf, size_t *size) {
        auto &r = *static_cast<AsyncReader *>(stream);
        size_t done = 0;
        while (done < *size) {
            if (r.pos_ == r.block_.size()) {
                if (!r.queue.pop(r.block_))
                    break;
                r.pos_ = 0;
            }
            size_t n = std::min(*size - done, r.block_.size() - r.pos_);
            memcpy(static_cast<char *>(buf) + done, r.block_.data() + r.pos_, n);
            done += n;
            r.pos_ += n;
        }
        *size = done;
        return 0;
    }

  public:
    BlockQueue queue;
    AsyncReader() : ISeqInStream{read} {}
};

class AsyncWriter : public ISeqOutStream {
    std::vector<char> block_;
    static constexpr size_t blockSize = 1 << 20;

    static size_t write(void *stream, const void *buf, size_t size) {
        auto &w = *static_cast<AsyncWriter *>(stream);
        if (w.block_.size() + size > blockSize && !w.flush())
            return CSC_WRITE_ABORT;
        const char *p = static_cast<const char *>(buf);
        w.block_.insert(w.block_.end(), p, p + size);
        if (w.block_.size() >= blockSize && !w.flush())
            return CSC_WRITE_ABORT;
        return size;
    }

  public:
    BlockQueue queue;
    AsyncWriter() : ISeqOutStream{write} {}

    bool flush() {
        if (!block_.empty() && !queue.push(block_))
            return false;
        block_.clear();
        return true;
    }
};
