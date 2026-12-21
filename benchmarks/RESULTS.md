# CSArc round trips on enwik8

Each pair shows commit `c5dbe09` → this working tree. The archive size includes
file metadata, checksums and the compressed index. Smaller is better in the first
table. Percentages are relative reductions.

| Level | Archive (bytes) | Compress (s) | Extract (s) | Round trip (s) |
| --- | ---: | ---: | ---: | ---: |
| `-m1` | 28,785,051 → 27,580,924 (4.18%) | 2.839 → 2.450 (13.70%) | 1.093 → 0.726 (33.58%) | 3.934 → 3.171 (19.40%) |
| `-m2` | 27,440,138 → 26,548,424 (3.25%) | 3.662 → 3.025 (17.39%) | 1.035 → 0.690 (33.33%) | 4.695 → 3.713 (20.92%) |
| `-m3` | 26,621,352 → 25,423,539 (4.50%) | 8.003 → 6.279 (21.54%) | 1.094 → 0.803 (26.60%) | 9.095 → 7.083 (22.12%) |
| `-m4` | 25,840,570 → 24,798,070 (4.03%) | 9.851 → 7.787 (20.95%) | 1.041 → 0.779 (25.17%) | 10.893 → 8.567 (21.35%) |
| `-m5` | 24,907,389 → 24,169,823 (2.96%) | 22.006 → 15.788 (28.26%) | 1.001 → 0.748 (25.27%) | 23.012 → 16.537 (28.14%) |

Throughput uses the original 100 MB in each direction. Round-trip throughput
counts that input once and divides by the combined wall time. Percentages show
throughput gains. A 20% time saving corresponds to a 25% throughput gain.

| Level | Compress (MB/s) | Extract (MB/s) | Round trip (MB/s) | Bits per input byte |
| --- | ---: | ---: | ---: | ---: |
| `-m1` | 35.22 → 40.82 (+15.9%) | 91.49 → 137.74 (+50.6%) | 25.42 → 31.54 (+24.1%) | 2.3028 → 2.2065 |
| `-m2` | 27.31 → 33.06 (+21.1%) | 96.62 → 144.93 (+50.0%) | 21.30 → 26.93 (+26.4%) | 2.1952 → 2.1239 |
| `-m3` | 12.50 → 15.93 (+27.5%) | 91.41 → 124.53 (+36.2%) | 11.00 → 14.12 (+28.4%) | 2.1297 → 2.0339 |
| `-m4` | 10.15 → 12.84 (+26.5%) | 96.06 → 128.37 (+33.6%) | 9.18 → 11.67 (+27.2%) | 2.0672 → 1.9838 |
| `-m5` | 4.54 → 6.33 (+39.4%) | 99.90 → 133.69 (+33.8%) | 4.35 → 6.05 (+39.2%) | 1.9926 → 1.9336 |

The larger match tables trade encoder memory for better candidate coverage.
The decoder only needs the history window and coding state.

| Level | Compression peak RSS (MiB) | Extraction peak RSS (MiB) | Bytes saved |
| --- | ---: | ---: | ---: |
| `-m1` | 108.9 → 117.6 | 56.9 → 51.0 | 1,204,127 |
| `-m2` | 140.9 → 181.6 | 53.7 → 51.1 | 891,714 |
| `-m3` | 141.0 → 181.6 | 57.7 → 51.1 | 1,197,813 |
| `-m4` | 141.0 → 181.6 | 57.8 → 51.1 | 1,042,500 |
| `-m5` | 301.0 → 373.7 | 57.8 → 49.9 | 737,566 |

## Other inputs

Archive sizes in bytes. Each run used the same command line and byte comparison.
The small files make process startup a large part of their wall time.

| Input | Input bytes | `-m2` | `-m5` |
| --- | ---: | ---: | ---: |
| code.tar | 276,480 | 52,301 → 51,306 | 48,799 → 47,960 |
| words | 2,493,885 | 671,979 → 674,547 | 613,713 → 603,406 |
| macho | 223,320 | 77,417 → 76,629 | 76,173 → 75,199 |
| random.bin | 12,000,001 | 12,003,325 → 12,002,311 | 12,003,346 → 12,002,313 |

`code.tar` is a Git archive of the baseline. `words` is the local macOS word
list. `macho` is the baseline executable. `random.bin` was generated with
`random.Random(23).randbytes(12000001)` in Python 3.9.

## Model inputs

The active text filter has the same 122 nonempty entries in the same order as
`c5dbe09`. There is no corpus-specific dictionary, preloaded history, file-name
switch or trained probability snapshot. Both sides select the same model from
the dictionary size in the stream header. Windows below 4 MiB use a smaller
literal context and learn two low distance bits from the current stream.

## Method

- macOS 26.6.2, arm64, Apple Clang 21.0.0. Both versions used their release
  Makefiles. The original needed `-Dunix` to select POSIX headers on macOS.
- [enwik8](https://mattmahoney.net/dc/enwik8.zip) contains 100,000,000 bytes.
  The uncompressed file has MD5 `a1fa5ffddb56f4953e226637dabbb36a`.
- Each run invoked `csarc a -f -t1 -mN -d32m bench.csa enwik8`, then
  `csarc x -t1 -o out bench.csa`. One codec worker ran with its I/O threads.
  The corpus and output directory were on the local temporary volume.
  Timing includes process startup, reading, coding, index handling, checksums
  and writing. The OS file cache stayed enabled. No explicit disk sync was used.
- The script compares the extracted file with `cmp` after stopping the clock.
  It alternates the two builds and reports the median of three runs per build
  and level. Each column has its own median, so the two time medians may not
  sum to the round-trip median. RSS comes from `wait4` for each process.
  Percentages use the rounded timings in the [run log](enwik8.txt).
- These are single-machine results. File timestamps and permissions can affect
  the index size. The other files provide spot checks only.

## Reproduce

From the repository root, place the uncompressed corpus in `benchmarks/enwik8`.
The script uses Python 3.9+ and POSIX `wait4`.

```sh
baseline=$(mktemp -d)
git archive c5dbe09 | tar -x -C "$baseline"
make -C "$baseline/src" TEST=-Dunix csarc
make -C src -j4 csarc
python3 src/bench.py benchmarks/enwik8 --baseline "$baseline/src/csarc" --levels 1 2 3 4 5
```
