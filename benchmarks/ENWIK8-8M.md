# CSC on enwik8 with an 8 MiB dictionary

[All 30 runs](enwik8-8m.csv) · [Decoder benchmarks](DECODER.md) · [7-Zip comparison](7ZIP-LEVELS.md)

Each pair goes from `c5dbe09` to `9675392`. The standalone CSC command
ran single-threaded on macOS arm64 with Apple Clang 21, C++17 and `-O3`.
Both builds used `-d8m` and applied the same internal 10 KiB allowance.
The input contains 100,000,000 bytes. Size is the compressed percentage
of that input, including the stream header.

| Level | Size | Bytes saved | Compress (s) | Decompress (s) | Round trip (s) | Time saved |
|---|---:|---:|---:|---:|---:|---:|
| m1 | 29.196% → 28.041% | 1,155,084 | 2.451 → 2.199 | 1.116 → 0.563 | 3.564 → 2.762 | 22.5% |
| m2 | 28.018% → 27.165% | 853,023 | 3.213 → 2.647 | 1.049 → 0.533 | 4.260 → 3.180 | 25.4% |
| m3 | 27.135% → 25.940% | 1,194,816 | 6.938 → 5.586 | 1.110 → 0.663 | 8.053 → 6.250 | 22.4% |
| m4 | 26.496% → 25.450% | 1,046,290 | 8.429 → 6.559 | 1.071 → 0.631 | 9.497 → 7.190 | 24.3% |
| m5 | 25.785% → 24.966% | 818,633 | 16.498 → 12.901 | 1.025 → 0.615 | 17.522 → 13.517 | 22.9% |

Each build ran one m1 warm-up. Three timed passes alternated build order.
Times are wall-clock medians including process startup and file I/O.
Round-trip time is the median of paired sums. All outputs passed `cmp`
outside the timer. Compressed sizes were stable across all three passes.

Run each level with its own matching encoder and decoder.

```sh
for level in 1 2 3 4 5
do
    csc c -m"$level" -d8m enwik8 sample.csc
    csc d sample.csc restored
    cmp enwik8 restored
done
```
