# CSC decoder performance

The encoder and stream format are unchanged. For all 67 file and level
combinations, the new build produced byte-identical compressed output to
`967675f`. Both `csc d` and the standalone `decomp` restored the original
files from the baseline archives.

## Single-threaded file decompression

[Per-file timings](decoder-runs.csv) · [Corpus inventory](CORPORA.md)

macOS arm64, Apple Clang 21, release Makefile, 32 MiB dictionary request.
Each process decoded one file to disk. The timer includes process startup,
reads, writes and shutdown. Each file was checked with `cmp` outside the
timer. After one warm-up, the execution order alternated over five runs.
Throughput is total uncompressed MB divided by median elapsed seconds
for the group. MB means 1,000,000 bytes.

| Input | Level | Baseline MB/s | New MB/s | Gain |
|---|---|---:|---:|---:|
| enwik8 | m1 | 139.27 | 181.86 | 30.59% |
| enwik8 | m2 | 144.93 | 190.12 | 31.18% |
| enwik8 | m3 | 124.44 | 157.52 | 26.58% |
| enwik8 | m4 | 129.52 | 164.48 | 26.99% |
| enwik8 | m5 | 134.84 | 171.56 | 27.23% |
| Silesia | m2 | 132.32 | 171.02 | 29.24% |
| Silesia | m5 | 121.68 | 153.63 | 26.25% |
| Calgary | m2 | 61.46 | 68.58 | 11.58% |
| Canterbury | m2 | 75.40 | 83.21 | 10.36% |
| Large | m2 | 157.08 | 198.70 | 26.50% |
| Large | m5 | 180.77 | 222.45 | 23.06% |
| Snappy | m2 | 74.82 | 82.81 | 10.67% |
| All 47 public entries excluding enwik8 | m2 | 129.37 | 165.29 | 27.77% |

Silesia accounts for 92% of the bytes in the public aggregate. The smaller
collections spend a larger fraction of their time starting each process.

With input and output in memory, enwik8 m3 went from 129.08 to 164.08 MB/s
(+27.1%). The median of seven timed runs after one warm-up includes
decoder creation and destruction. Output verification ran after timing.

The only slower per-file median in the five-run test was Canterbury
`xargs.1` (4,227 bytes). A separate test with 10 warm-ups and 100 timed
runs in alternating order measured 1.804 ms before and 1.801 ms after.
The difference is small compared with run-to-run variation.

## enwik8 comparison with 7-Zip

A separate run rotated the order of all four decoders after each pass.
These are medians of eight measured runs after one warm-up, including
file I/O. Each output passed `cmp`. See the [7-Zip commands](7ZIP-LEVELS.md#reproduction)
for the single-thread settings and 32 MiB dictionary request. Archive
sizes include each format's own headers.

| Build | Bytes | Seconds | MB/s |
|---|---:|---:|---:|
| CSC m3 baseline | 25,423,236 | 0.8081 | 123.75 |
| CSC m3 updated | 25,423,236 | 0.6446 | 155.12 |
| 7-Zip 26.06 LZMA mx5 | 25,394,647 | 0.4649 | 215.12 |
| 7-Zip 26.06 LZMA2 mx5 | 25,399,882 | 0.4653 | 214.93 |
