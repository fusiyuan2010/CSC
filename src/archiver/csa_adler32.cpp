// Adapted from Mark Adler's adler32.c (zlib), copyright 1995-2007 Mark Adler.
#include <csa_adler32.h>
#include <algorithm>

uint32_t adler32(uint32_t checksum, const uint8_t *buf, uint64_t len) {
    constexpr uint32_t base = 65521;
    // At most 5552 bytes can be added before the second sum could overflow.
    constexpr uint32_t chunk = 5552;
    uint32_t a = checksum & 0xffff;
    uint32_t b = checksum >> 16;
    while (len) {
        uint32_t n = std::min<uint64_t>(len, chunk);
        len -= n;
        while (n--) {
            a += *buf++;
            b += a;
        }
        a %= base;
        b %= base;
    }
    return a | (b << 16);
}
