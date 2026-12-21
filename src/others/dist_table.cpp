#include <cstdint>
#include <cstdio>

int main() {
    for (uint32_t slot = 0; slot <= 32; ++slot) {
        uint32_t first = slot <= 2 ? slot : (1u << (slot - 2)) + 1;
        printf("%u,%s", first, slot % 4 == 3 ? "\n" : "\t");
    }
    puts("");

    uint32_t distance;
    while (scanf("%u", &distance) == 1) {
        uint32_t slot = distance;
        if (distance > 2) {
            slot = 2;
            for (uint32_t n = distance - 1; n >>= 1;)
                ++slot;
        }
        uint32_t bits = slot > 2 ? slot - 2 : 0;
        uint32_t extra = bits ? distance - (1u << bits) - 1 : 0;
        printf("%u -> slot %u, extra bits %u, extra value %u\n", distance, slot, bits, extra);
    }
}
