#include <new>
#include <iterator>
#include <algorithm>
#include <csc_dec.h>
#include <csc_memio.h>
#include <csc_filters.h>
#include <csc_typedef.h>
#include <csc_default_alloc.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

class CSCDecoder {
    template <class T>
#ifdef __GNUC__
    __attribute__((always_inline))
#endif
    uint32_t decodeBit(T &prob, unsigned shift = 5) {
        if (rc_range_ < (1u << 24)) {
            if (rc_size_ == rc_bufsize_) {
                outsize_ += rc_size_;
                if (io_->ReadRCData(rc_buf_, rc_bufsize_) < 0)
                    throw (int)READ_ERROR;
                rc_size_ = 0;
            }
            rc_range_ <<= 8;
            rc_code_ = (rc_code_ << 8) | rc_buf_[rc_size_++];
        }

        uint32_t bound = (rc_range_ >> 12) * prob;
        bool bit = rc_code_ < bound;
        rc_range_ = bit ? bound : rc_range_ - bound;
        rc_code_ -= bit ? 0 : bound;
        prob = prob - (prob >> shift) + (bit ? (4095u >> shift) : 0);
        return bit;
    }

    bool startBlock() {
        if (io_->ReadRCData(rc_buf_, rc_bufsize_) < 5 || io_->ReadBCData(bc_buf_, bc_bufsize_) < 1)
            return false;
        rc_range_ = UINT32_MAX;
        rc_code_ =
            (uint32_t(rc_buf_[1]) << 24) | (rc_buf_[2] << 16) | (rc_buf_[3] << 8) | rc_buf_[4];
        rc_size_ = 5;
        bc_size_ = bc_curbits_ = bc_curval_ = 0;
        return true;
    }

    uint32_t directBits(uint32_t len) {
        while (bc_curbits_ < len) {
            if (bc_size_ == bc_bufsize_) {
                outsize_ += bc_size_;
                if (io_->ReadBCData(bc_buf_, bc_bufsize_) < 0)
                    throw (int)READ_ERROR;
                bc_size_ = 0;
            }
            bc_curval_ = (bc_curval_ << 8) | bc_buf_[bc_size_++];
            bc_curbits_ += 8;
        }
        bc_curbits_ -= len;
        return (bc_curval_ >> bc_curbits_) & ((1u << len) - 1);
    }

    uint32_t decode_int() {
        uint32_t slot = directBits(5);
        return slot ? (1u << slot) + directBits(slot) : directBits(1);
    }

    int decode_bad(uint8_t *dst, uint32_t *size, uint32_t max_bsize) {
        *size = decode_int();
        if (*size > max_bsize) {
            return -1;
        }

        bc_curbits_ = 0;
        for (uint32_t i = 0; i < *size;) {
            if (bc_size_ == bc_bufsize_) {
                outsize_ += bc_size_;
                if (io_->ReadBCData(bc_buf_, bc_bufsize_) < 0)
                    return READ_ERROR;
                bc_size_ = 0;
            }
            uint32_t n = std::min(*size - i, bc_bufsize_ - bc_size_);
            memcpy(dst + i, bc_buf_ + bc_size_, n);
            bc_size_ += n;
            i += n;
        }
        return 0;
    }

    int decode_rle(uint8_t *dst, uint32_t *size, uint32_t max_bsize) {
        uint32_t c, flag, len, i;
        uint32_t sCtx = 0;
        uint32_t *p = NULL;

        if (p_delta_ == NULL) {
            p_delta_ = (uint32_t *)alloc_->Alloc(alloc_, 256 * 256 * sizeof(uint32_t));
            if (!p_delta_)
                return MEMORY_ERROR;
            for (i = 0; i < 256 * 256; i++)
                p_delta_[i] = 2048;
        }

        *size = decode_int();
        if (*size > max_bsize) {
            return -1;
        }

        for (i = 0; i < *size;) {
            flag = decodeBit(p_rle_flag_);
            c = 1;
            if (flag == 0) {
                p = &p_delta_[sCtx * 256];
                do {
                    c = c * 2 + decodeBit(p[c]);
                } while (c < 0x100);
                dst[i] = c & 0xFF;
                sCtx = dst[i];
                i++;
            } else {
                len = decode_matchlen_2() + 11;
                if (i == 0) {
                    // invalid compression stream
                    return -1;
                }

                while (len-- > 0 && i < *size) {
                    dst[i] = dst[i - 1];
                    i++;
                }
                sCtx = dst[i - 1];
            }
        }
        return 0;
    }

    uint32_t decode_literal() {
        uint32_t i = 1;
        auto *p = &p_lit_[(literalContext(wnd_, wnd_curpos_) & (mode_.contexts - 1)) * 256];
        do {
            i = i * 2 + decodeBit(p[i], mode_.literalShift);
        } while (i < 0x100);

        ctx_ = i & 0xFF;
        state_ = (state_ * 4 + 0) & 0x3F;

        return ctx_;
    }

    int decode_literals(uint8_t *dst, uint32_t *size, uint32_t max_bsize) {
        *size = decode_int();
        if (*size > max_bsize) {
            return -1;
        }

        for (uint32_t i = 0; i < *size; i++) {
            uint32_t c = 1;
            auto *p = &p_lit_[ctx_ * 256];
            do {
                c = c * 2 + decodeBit(p[c], mode_.literalShift);
            } while (c < 0x100);
            ctx_ = c & 0xFF;
            dst[i] = ctx_;
        }
        return 0;
    }

    uint32_t decode_matchlen_1() {
        uint32_t lenbase;
        uint32_t *p;
        if (!decodeBit(p_matchlen_slot_[0])) {
            p = p_matchlen_extra1_;
            lenbase = 0;
        } else {
            if (!decodeBit(p_matchlen_slot_[1])) {
                p = p_matchlen_extra2_;
                lenbase = 8;
            } else {
                p = p_matchlen_extra3_;
                lenbase = 16;
            }
        }

        uint32_t i = 1;
        if (lenbase == 16) { // decode 7 bits
            do {
                i = i * 2 + decodeBit(p[i]);
            } while (i < 0x80);
            return lenbase + (i & 0x7F);
        } else { // decode 3 bits
            do {
                i = i * 2 + decodeBit(p[i]);
            } while (i < 0x08);
            return lenbase + (i & 0x07);
        }
    }

    uint32_t decode_matchlen_2() {
        uint32_t len = decode_matchlen_1();
        if (len == 143) {
            while (!decodeBit(p_longlen_)) {
                if (len > (1u << 24))
                    throw (int)DECODE_ERROR;
                len += 143;
            }
            return len + decode_matchlen_1();
        } else
            return len;
    }

    void decode_match(uint32_t &dist, uint32_t &len) {
        len = decode_matchlen_2();
        auto [pdist_pos, sbits] = distanceTree(len);
        uint32_t *p = p_dist_ + pdist_pos;
        uint32_t slot, i = 1;
        do {
            i = i * 2 + decodeBit(p[i]);
        } while (i < (1u << sbits));
        slot = i & ((1 << sbits) - 1);
        if (slot <= 2)
            dist = slot;
        else {
            uint32_t ebits = slot - 2;
            dist = (1u << ebits) + 1;
            if (mode_.modelAlignment) {
                unsigned low = decodeBit(p_align_[1]);
                dist += low;
                if (ebits > 1)
                    dist += decodeBit(p_align_[2 + low]) << 1;
                if (ebits > 2)
                    dist += directBits(ebits - 2) << 2;
            } else {
                dist += directBits(ebits);
            }
        }
        state_ = (state_ * 4 + 1) & 0x3F;

        return;
    }

    void set_lit_ctx(uint32_t c) { ctx_ = c; }

    void decode_repdist_match(uint32_t &rep_idx, uint32_t &match_len) {
        uint32_t i = 1;
        do {
            i = i * 2 + decodeBit(p_repdist_[state_ * 3 + i - 1]);
        } while (i < 0x4);
        rep_idx = i & 0x3;
        match_len = decode_matchlen_2();
        state_ = (state_ * 4 + 3) & 0x3F;
    }

    int lz_decode(uint8_t *dst, uint32_t *size, uint32_t limit);
    void lz_copy2dict(uint8_t *src, uint32_t size);

  public:
    int Init(MemIO *io, uint32_t dict_size, uint32_t csc_blocksize, ISzAlloc *alloc) {
        io_ = io;
        alloc_ = alloc;

        outsize_ = 0;

        filters_.Init(alloc_);
        rc_buf_ = (uint8_t *)alloc_->Alloc(alloc_, csc_blocksize);
        bc_buf_ = (uint8_t *)alloc_->Alloc(alloc_, csc_blocksize);
        if (!rc_buf_ || !bc_buf_ || !startBlock())
            return -1;

        // model
        mode_ = codingMode(dict_size);
        p_lit_ = (uint16_t *)alloc_->Alloc(alloc_, mode_.contexts * 256 * sizeof(uint16_t));
        if (!p_lit_)
            return -1;

        std::fill_n(p_align_, std::size(p_align_), 2048);
        std::fill_n(p_state_, std::size(p_state_), 2048);
        std::fill_n(p_lit_, mode_.contexts * 256, 2048);
        std::fill_n(p_repdist_, std::size(p_repdist_), 2048);
        std::fill_n(p_dist_, std::size(p_dist_), 2048);
        std::fill_n(p_rle_len_, std::size(p_rle_len_), 2048);

        std::fill_n(p_matchlen_slot_, std::size(p_matchlen_slot_), 2048);
        std::fill_n(p_matchlen_extra1_, std::size(p_matchlen_extra1_), 2048);
        std::fill_n(p_matchlen_extra2_, std::size(p_matchlen_extra2_), 2048);
        std::fill_n(p_matchlen_extra3_, std::size(p_matchlen_extra3_), 2048);

        p_longlen_ = 2048;
        p_rle_flag_ = 2048;
        state_ = 0;
        ctx_ = 0;

        // LZ engine
        wnd_size_ = dict_size;
        wnd_ = (uint8_t *)alloc_->Alloc(alloc_, wnd_size_ + 8);
        if (!wnd_)
            return -1;

        wnd_curpos_ = 0;
        rep_dist_[0] = rep_dist_[1] = rep_dist_[2] = rep_dist_[3] = 0;
        return 0;
    }

    void Destroy() {
        alloc_->Free(alloc_, p_lit_);
        alloc_->Free(alloc_, p_delta_);
        alloc_->Free(alloc_, wnd_);
        alloc_->Free(alloc_, rc_buf_);
        alloc_->Free(alloc_, bc_buf_);
        filters_.Destroy();
    }

    int Decompress(uint8_t *dst, uint32_t *size, uint32_t max_bsize);
    uint64_t GetCompressedSize() { return outsize_ + rc_size_ + bc_size_; }

  private:
    ISzAlloc *alloc_;
    MemIO *io_;
    Filters filters_;

    // For entropy coder
    uint8_t *rc_buf_;
    uint8_t *bc_buf_;

    // indicates the full size of buffer range/bit coder
    uint32_t rc_bufsize_;
    uint32_t bc_bufsize_;

    uint32_t rc_range_, rc_code_;

    // for bit coder
    uint32_t bc_curbits_;
    uint64_t bc_curval_;

    // byte counts of output bytes by range coder and bit coder
    uint32_t bc_size_;
    uint32_t rc_size_;
    int64_t outsize_;

    // For model
    uint32_t p_rle_flag_;
    uint32_t p_rle_len_[16];

    CodingMode mode_;
    uint32_t p_align_[4];
    uint16_t *p_lit_;
    uint32_t *p_delta_;

    uint32_t p_repdist_[64 * 3];
    uint32_t p_dist_[8 + 16 * 2 + 32 * 4]; // len 0 , < 64

    uint32_t p_matchlen_slot_[2];
    uint32_t p_matchlen_extra1_[8];
    uint32_t p_matchlen_extra2_[8];
    uint32_t p_matchlen_extra3_[128];

    uint32_t p_longlen_;
    uint32_t ctx_;
    uint32_t p_state_[64 * 2];
    uint32_t state_;

    // For LZ Engine
    uint32_t rep_dist_[4];
    uint32_t wnd_size_;
    uint8_t *wnd_;
    uint32_t wnd_curpos_;
    bool wrapped_ = false;
};

int CSCDecoder::lz_decode(uint8_t *dst, uint32_t *size, uint32_t limit) {
    uint32_t start = wnd_curpos_;
    uint32_t written = 0;
    uint32_t i = 0;
    for (;;) {
        uint32_t *flags = p_state_ + state_ * 2;
        if (!decodeBit(flags[0])) {
            if (i == limit)
                throw (int)DECODE_ERROR;
            wnd_[wnd_curpos_++] = decode_literal();
            ++i;
        } else {
            uint32_t dist, len;
            if (decodeBit(flags[1])) {
                decode_match(dist, len);
                if (!len && dist == 64)
                    break;
                ++dist;
                len += 2;
                rep_dist_[3] = rep_dist_[2];
                rep_dist_[2] = rep_dist_[1];
                rep_dist_[1] = rep_dist_[0];
                rep_dist_[0] = dist;
            } else {
                uint32_t index;
                decode_repdist_match(index, len);
                len += 2;
                dist = rep_dist_[index];
                for (uint32_t j = index; j > 0; --j)
                    rep_dist_[j] = rep_dist_[j - 1];
                rep_dist_[0] = dist;
            }

            uint32_t pos =
                wnd_curpos_ >= dist ? wnd_curpos_ - dist : wnd_curpos_ + wnd_size_ - dist;
            if (!dist || dist > (wrapped_ ? wnd_size_ : wnd_curpos_) || len > limit - i ||
                len > wnd_size_ - pos || len > wnd_size_ - wnd_curpos_)
                throw (int)DECODE_ERROR;

            uint8_t *to = wnd_ + wnd_curpos_;
            const uint8_t *from = wnd_ + pos;
            if (dist >= len) {
                memmove(to, from, len);
            } else {
                // Short distances repeat the bytes we just copied.
                for (uint32_t j = 0; j < len; ++j)
                    to[j] = from[j];
            }
            i += len;
            wnd_curpos_ += len;
            set_lit_ctx(to[len - 1]);
        }

        if (wnd_curpos_ == wnd_size_) {
            memcpy(dst + written, wnd_ + start, i - written);
            wrapped_ = true;
            start = wnd_curpos_ = 0;
            written = i;
        }
    }
    *size = i;
    memcpy(dst + written, wnd_ + start, i - written);
    return 0;
}

void CSCDecoder::lz_copy2dict(uint8_t *src, uint32_t size) {
    for (uint32_t i = 0; i < size;) {
        uint32_t cur_block;
        cur_block = MIN(wnd_size_ - wnd_curpos_, size - i);
        memcpy(wnd_ + wnd_curpos_, src + i, cur_block);
        wnd_curpos_ += cur_block;
        if (wnd_curpos_ == wnd_size_) {
            wrapped_ = true;
            wnd_curpos_ = 0;
        }
        i += cur_block;
    }
}

int CSCDecoder::Decompress(uint8_t *dst, uint32_t *size, uint32_t max_bsize) {
    int ret = 0;
    uint32_t type = decode_int();
    switch (type) {
    case DT_NORMAL:
        ret = lz_decode(dst, size, max_bsize);
        if (ret < 0)
            return ret;
        break;
    case DT_EXE:
        ret = lz_decode(dst, size, max_bsize);
        if (ret < 0)
            return ret;
        filters_.Inverse_E89(dst, *size);
        break;
    case DT_ENGTXT: {
        uint32_t raw = decode_int();
        if (!raw || raw > max_bsize || lz_decode(dst, size, raw) < 0 ||
            !filters_.Inverse_Dict(dst, *size, raw))
            return DECODE_ERROR;
        *size = raw;
        break;
    }
    case DT_BAD:
        ret = decode_bad(dst, size, max_bsize);
        if (ret < 0) {
            return ret;
        }
        lz_copy2dict(dst, *size);
        break;
    case DT_ENTROPY:
        ret = decode_literals(dst, size, max_bsize);
        if (ret < 0) {
            return ret;
        }
        lz_copy2dict(dst, *size);
        break;
    case SIG_EOF:
        *size = 0;
        return 0;
    default:
        if (type >= DT_DLT && type < DT_DLT + DLT_CHANNEL_MAX) {
            uint32_t chnNum = DltIndex[type - DT_DLT];
            ret = decode_rle(dst, size, max_bsize);
            if (ret < 0) {
                return ret;
            }
            filters_.Inverse_Delta(dst, *size, chnNum);
            lz_copy2dict(dst, *size);
        } else {
            throw (int)DECODE_ERROR;
        }
        break;
    }
    if (!*size)
        return DECODE_ERROR;
    if (decode_int() == 1) {
        // The encoder normalizes after the last bit, the decoder before the next one.
        if (rc_range_ < (1u << 24) && rc_size_ == rc_bufsize_) {
            if (io_->ReadRCData(rc_buf_, rc_bufsize_) != 1)
                return READ_ERROR;
        }
        outsize_ += bc_size_ + rc_size_;
        if (!startBlock())
            return READ_ERROR;
    }
    return ret;
}

struct CSCDecInstance {
    CSCDecoder decoder;
    MemIO io;
    ISzAlloc *alloc;
    uint32_t raw_blocksize;
};

CSCDecHandle CSCDec_Create(const CSCProps *props, ISeqInStream *instream, ISzAlloc *alloc) {
    if (!validBlockSizes(*props))
        return nullptr;
    if (!alloc)
        alloc = default_alloc;
    void *memory = alloc->Alloc(alloc, sizeof(CSCDecInstance));
    if (!memory)
        return nullptr;
    auto *csc = new (memory) CSCDecInstance{};
    csc->alloc = alloc;
    csc->raw_blocksize = props->raw_blocksize;
    csc->io.Init(instream, props->csc_blocksize, alloc);
    if (csc->decoder.Init(&csc->io, props->dict_size, props->csc_blocksize, alloc) < 0) {
        CSCDec_Destroy(csc);
        return nullptr;
    }
    return csc;
}

void CSCDec_Destroy(CSCDecHandle p) {
    auto *csc = static_cast<CSCDecInstance *>(p);
    ISzAlloc *alloc = csc->alloc;
    csc->decoder.Destroy();
    csc->io.Destroy();
    csc->~CSCDecInstance();
    alloc->Free(alloc, csc);
}

void CSCDec_ReadProperties(CSCProps *props, uint8_t *s) {
    props->dict_size = (uint32_t(s[0] & ~CSC_V2) << 24) | (s[1] << 16) | (s[2] << 8) | s[3];
    if (!(s[0] & CSC_V2))
        props->dict_size = 0;
    props->csc_blocksize = ((uint32_t)s[4] << 16) + (s[5] << 8) + s[6];
    props->raw_blocksize = ((uint32_t)s[7] << 16) + (s[8] << 8) + s[9];
}

int CSCDec_Decode(CSCDecHandle p, ISeqOutStream *os, ICompressProgress *progress) {
    int ret = 0;
    CSCDecInstance *csc = (CSCDecInstance *)p;
    uint8_t *buf = (uint8_t *)csc->alloc->Alloc(csc->alloc, csc->raw_blocksize);
    if (!buf)
        return MEMORY_ERROR;
    uint64_t outsize = 0;

    for (;;) {
        uint32_t size = 0;
        try {
            ret = csc->decoder.Decompress(buf, &size, csc->raw_blocksize);
        } catch (int errcode) {
            ret = errcode;
        }
        if (ret == 0)
            outsize += size;

        if (progress)
            progress->Progress(progress, csc->decoder.GetCompressedSize(), outsize);

        if (size == 0 || ret < 0)
            break;

        size_t wrote = os->Write(os, buf, size);
        if (wrote == CSC_WRITE_ABORT)
            break;
        else if (wrote < size) {
            ret = WRITE_ERROR;
            break;
        }
    }
    csc->alloc->Free(csc->alloc, buf);
    return ret;
}
