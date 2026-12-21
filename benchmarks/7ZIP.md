# CSC and 7-Zip on one thread

7-Zip encoded each file with LZMA or LZMA2 in a separate 7z archive.
CSC uses its standalone stream format.
The tables show file-to-file results, including stream and archive overhead.

On the 47 public inputs (230,792,956 bytes), CSC -m5 and LZMA2 -mx5
produced nearly equal totals. CSC saved 149,314 bytes (0.28%) and encoded
at 1.59 times the throughput. LZMA2 decoded at 1.54 times the throughput.
CSC -m5 produced smaller files on 25 of the 47 entries. The largest saving
was 470,379 bytes on webster and the largest increase was 943,875 on mozilla.

Silesia accounts for about 92% of the public input bytes. On enwik8, which is
reported separately, CSC -m3 was within 0.1% of the LZMA2 -mx5 size.
CSC -m4 was within 1,407 bytes of the native LZMA2 -mx9 preset. That extra
preset advertised a 96 MiB dictionary for enwik8, versus the 32 MiB request
for CSC. The 7-Zip native -mx1 stream advertised 256 KiB.

## Totals for 47 public corpus entries

Each file was encoded separately. These totals weight large files by their size and time.
The same content occurs twice as Calgary pic and Canterbury ptt5. enwik8 is separate.

| Codec | Bytes | Input % | Encode s | Decode s | Encode MB/s | Decode MB/s | Smaller than LZMA2 -mx5 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| CSC -m2 | 58,545,440 | 25.37 | 5.309 | 1.793 | 43.47 | 128.74 | 4 |
| CSC -m3 | 56,936,533 | 24.67 | 9.413 | 2.057 | 24.52 | 112.22 | 12 |
| CSC -m4 | 55,601,978 | 24.09 | 11.946 | 1.998 | 19.32 | 115.51 | 15 |
| CSC -m5 | 53,804,573 | 23.31 | 26.821 | 1.934 | 8.60 | 119.33 | 25 |
| LZMA2 -mx3 | 60,778,710 | 26.33 | 7.993 | 1.297 | 28.87 | 177.96 | 0 |
| LZMA2 -mx5 | 53,953,887 | 23.38 | 42.615 | 1.254 | 5.42 | 184.09 | — |
| LZMA -mx5 | 53,947,371 | 23.37 | 42.636 | 1.260 | 5.41 | 183.19 | 44 |

## CSC -m2 relative to 7-Zip LZMA2 -mx3

Throughput is CSC divided by LZMA2. Values above 1 favor CSC. Negative size changes mean fewer bytes.

| Input | CSC bytes | LZMA2 bytes | Size change | Encode speed | Decode speed | Round-trip speed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| enwik8 | 26,548,122 | 30,574,358 | -13.17% | 2.01× | 0.77× | 1.78× |
| Silesia | 53,938,325 | 55,885,625 | -3.48% | 1.54× | 0.70× | 1.33× |
| Calgary | 888,528 | 923,449 | -3.78% | 1.04× | 0.98× | 1.02× |
| Canterbury | 517,226 | 560,158 | -7.66% | 0.97× | 0.97× | 0.97× |
| Large | 2,755,407 | 2,960,774 | -6.94% | 1.25× | 0.92× | 1.17× |
| Snappy | 445,954 | 448,704 | -0.61% | 0.96× | 0.96× | 0.96× |

## CSC -m3 relative to 7-Zip LZMA2 -mx5

Throughput is CSC divided by LZMA2. Values above 1 favor CSC. Negative size changes mean fewer bytes.

| Input | CSC bytes | LZMA2 bytes | Size change | Encode speed | Decode speed | Round-trip speed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| enwik8 | 25,423,236 | 25,399,882 | +0.09% | 6.64× | 0.57× | 5.94× |
| Silesia | 52,502,681 | 49,608,648 | +5.83% | 4.63× | 0.58× | 3.90× |
| Calgary | 859,651 | 849,294 | +1.22% | 2.38× | 0.96× | 2.00× |
| Canterbury | 506,095 | 496,943 | +1.84% | 2.42× | 1.02× | 2.10× |
| Large | 2,628,192 | 2,573,854 | +2.11% | 4.34× | 0.76× | 3.97× |
| Snappy | 439,914 | 425,148 | +3.47% | 2.39× | 0.95× | 1.94× |

## CSC -m5 relative to 7-Zip LZMA2 -mx5

Throughput is CSC divided by LZMA2. Values above 1 favor CSC. Negative size changes mean fewer bytes.

| Input | CSC bytes | LZMA2 bytes | Size change | Encode speed | Decode speed | Round-trip speed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| enwik8 | 24,169,532 | 25,399,882 | -4.84% | 2.63× | 0.62× | 2.54× |
| Silesia | 49,531,067 | 49,608,648 | -0.16% | 1.59× | 0.62× | 1.53× |
| Calgary | 847,174 | 849,294 | -0.25% | 1.67× | 0.94× | 1.52× |
| Canterbury | 498,391 | 496,943 | +0.29% | 1.80× | 1.02× | 1.66× |
| Large | 2,501,548 | 2,573,854 | -2.81% | 1.54× | 0.86× | 1.52× |
| Snappy | 426,393 | 425,148 | +0.29% | 1.19× | 0.94× | 1.14× |

## enwik8

| Codec | Output bytes | Input % | Encode s | Decode s | Total s | Encode MB/s | Decode MB/s | Runs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| CSC -m1 | 27,580,614 | 27.58 | 2.386 | 0.718 | 3.105 | 41.90 | 139.27 | 1 |
| CSC -m2 | 26,548,122 | 26.55 | 3.050 | 0.688 | 3.738 | 32.79 | 145.41 | 3 |
| CSC -m3 | 25,423,236 | 25.42 | 6.279 | 0.811 | 7.090 | 15.93 | 123.24 | 3 |
| CSC -m4 | 24,797,775 | 24.80 | 7.762 | 0.773 | 8.535 | 12.88 | 129.36 | 3 |
| CSC -m5 | 24,169,532 | 24.17 | 15.820 | 0.748 | 16.568 | 6.32 | 133.75 | 1 |
| LZMA2 -mx1 (native) | 32,984,096 | 32.98 | 2.191 | 0.611 | 2.802 | 45.64 | 163.56 | 1 |
| LZMA2 -mx3 | 30,574,358 | 30.57 | 6.118 | 0.528 | 6.647 | 16.34 | 189.25 | 4 |
| LZMA2 -mx5 | 25,399,882 | 25.40 | 41.667 | 0.463 | 42.130 | 2.40 | 216.03 | 1 |
| LZMA2 -mx9 (native) | 24,799,182 | 24.80 | 48.247 | 0.463 | 48.710 | 2.07 | 215.97 | 1 |
| LZMA -mx5 | 25,394,647 | 25.39 | 41.689 | 0.467 | 42.156 | 2.40 | 214.11 | 1 |

## Silesia

| Codec | Output bytes | Input % | Encode s | Decode s | Total s | Encode MB/s | Decode MB/s | Runs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| CSC -m2 | 53,938,325 | 25.45 | 4.843 | 1.602 | 6.444 | 43.76 | 132.32 | 1 |
| CSC -m3 | 52,502,681 | 24.77 | 8.448 | 1.865 | 10.312 | 25.09 | 113.66 | 1 |
| CSC -m4 | 51,247,634 | 24.18 | 10.714 | 1.811 | 12.525 | 19.78 | 117.01 | 1 |
| CSC -m5 | 49,531,067 | 23.37 | 24.561 | 1.749 | 26.310 | 8.63 | 121.16 | 1 |
| LZMA2 -mx3 | 55,885,625 | 26.37 | 7.464 | 1.115 | 8.579 | 28.40 | 190.08 | 1 |
| LZMA2 -mx5 | 49,608,648 | 23.41 | 39.093 | 1.082 | 40.175 | 5.42 | 195.88 | 1 |
| LZMA -mx5 | 49,601,673 | 23.40 | 39.132 | 1.085 | 40.218 | 5.42 | 195.27 | 1 |

## Calgary

| Codec | Output bytes | Input % | Encode s | Decode s | Total s | Encode MB/s | Decode MB/s | Runs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| CSC -m2 | 888,528 | 28.28 | 0.093 | 0.053 | 0.146 | 33.69 | 59.36 | 1 |
| CSC -m3 | 859,651 | 27.36 | 0.151 | 0.055 | 0.206 | 20.77 | 57.60 | 1 |
| CSC -m4 | 852,625 | 27.14 | 0.172 | 0.054 | 0.226 | 18.27 | 58.42 | 1 |
| CSC -m5 | 847,174 | 26.97 | 0.215 | 0.055 | 0.270 | 14.60 | 56.86 | 1 |
| LZMA2 -mx3 | 923,449 | 29.39 | 0.097 | 0.052 | 0.149 | 32.41 | 60.31 | 1 |
| LZMA2 -mx5 | 849,294 | 27.03 | 0.360 | 0.052 | 0.412 | 8.74 | 60.17 | 1 |
| LZMA -mx5 | 849,085 | 27.03 | 0.360 | 0.053 | 0.413 | 8.72 | 59.59 | 1 |

## Canterbury

| Codec | Output bytes | Input % | Encode s | Decode s | Total s | Encode MB/s | Decode MB/s | Runs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| CSC -m2 | 517,226 | 18.40 | 0.073 | 0.040 | 0.113 | 38.65 | 69.72 | 1 |
| CSC -m3 | 506,095 | 18.01 | 0.134 | 0.040 | 0.174 | 20.93 | 70.93 | 1 |
| CSC -m4 | 501,131 | 17.83 | 0.148 | 0.039 | 0.187 | 18.98 | 72.01 | 1 |
| CSC -m5 | 498,391 | 17.73 | 0.180 | 0.039 | 0.220 | 15.58 | 71.35 | 1 |
| LZMA2 -mx3 | 560,158 | 19.93 | 0.071 | 0.039 | 0.110 | 39.81 | 72.03 | 1 |
| LZMA2 -mx5 | 496,943 | 17.68 | 0.324 | 0.040 | 0.365 | 8.66 | 69.81 | 1 |
| LZMA -mx5 | 496,800 | 17.67 | 0.328 | 0.041 | 0.369 | 8.57 | 68.58 | 1 |

## Large

| Codec | Output bytes | Input % | Encode s | Decode s | Total s | Encode MB/s | Decode MB/s | Runs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| CSC -m2 | 2,755,407 | 24.69 | 0.258 | 0.073 | 0.331 | 43.20 | 153.30 | 1 |
| CSC -m3 | 2,628,192 | 23.55 | 0.623 | 0.072 | 0.695 | 17.91 | 154.66 | 1 |
| CSC -m4 | 2,566,020 | 22.99 | 0.842 | 0.068 | 0.911 | 13.25 | 162.94 | 1 |
| CSC -m5 | 2,501,548 | 22.42 | 1.750 | 0.064 | 1.814 | 6.38 | 174.38 | 1 |
| LZMA2 -mx3 | 2,960,774 | 26.53 | 0.322 | 0.067 | 0.389 | 34.68 | 166.80 | 1 |
| LZMA2 -mx5 | 2,573,854 | 23.06 | 2.703 | 0.055 | 2.758 | 4.13 | 203.95 | 1 |
| LZMA -mx5 | 2,574,067 | 23.07 | 2.681 | 0.055 | 2.736 | 4.16 | 204.23 | 1 |

## Snappy

| Codec | Output bytes | Input % | Encode s | Decode s | Total s | Encode MB/s | Decode MB/s | Runs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| CSC -m2 | 445,954 | 25.59 | 0.042 | 0.025 | 0.067 | 41.54 | 69.86 | 1 |
| CSC -m3 | 439,914 | 25.25 | 0.057 | 0.026 | 0.082 | 30.74 | 67.91 | 1 |
| CSC -m4 | 434,568 | 24.94 | 0.070 | 0.025 | 0.096 | 24.82 | 68.45 | 1 |
| CSC -m5 | 426,393 | 24.47 | 0.114 | 0.026 | 0.140 | 15.27 | 66.61 | 1 |
| LZMA2 -mx3 | 448,704 | 25.75 | 0.040 | 0.024 | 0.064 | 43.42 | 72.98 | 1 |
| LZMA2 -mx5 | 425,148 | 24.40 | 0.135 | 0.025 | 0.160 | 12.88 | 71.12 | 1 |
| LZMA -mx5 | 425,746 | 24.43 | 0.135 | 0.026 | 0.161 | 12.92 | 66.66 | 1 |

## Method and reproduction

- macOS arm64, Apple Clang 21, CSC at `967675f` built with the release Makefile,
  [official 7-Zip 26.06 for Mac arm64](https://github.com/ip7z/7zip/releases/tag/26.06).
- The standalone `csc` path reads, encodes or decodes, and writes synchronously.
  CSArc would still have separate I/O threads at `-t1`. Both 7-Zip commands
  specify one thread and turn off filter multithreading.
- All main rows request a 32 MiB dictionary, with normal file-size limits.
  The two extra enwik8 rows marked native use 7-Zip's own dictionary settings
  at levels 1 and 9. Matching level numbers across codecs has no special meaning.
- Each entry is a separate input file. There is no shared history between files.
  Inputs were read before timing. Times cover process startup, file I/O and close
  with warm filesystem caches. Each decode wrote a fresh file and passed `cmp`
  outside the timer. File size includes any metadata, checksums and headers.
  A 7z archive stores a file name and checksum. CSC's stream omits these, which
  affects very small files in particular.
- Within each pass, elapsed times and output bytes are summed across files.
  Multi-pass rows show the median for each phase. Total is the sum of the
  two displayed phases before rounding. Throughput uses original decimal MB.
  Single-pass results can vary with system load, especially on small files.
- See [raw measurements](7zip-runs.csv) for actual method strings, CPU time,
  peak RSS and each run. See [corpus notes](CORPORA.md) for the 47 entries
  across five public sets. Snappy is a seven-file subset. Large refers to
  E.coli, bible.txt and world192.txt from the Canterbury collection.

Run the following in a fresh directory with both binaries on PATH, an input
named `enwik8` and an empty output directory. Change the level or replace
`LZMA2` with `LZMA` as appropriate. Omit `:d=32m` for the native preset rows.
Use fresh output and archive paths on every pass.

```sh
mkdir -p out
csc c -m3 -d32m enwik8 sample.csc
csc d sample.csc restored
cmp enwik8 restored
7zz a -t7z -mx=5 -m0=LZMA2:d=32m -mmt=1 -mmtf=off -bso0 -bsp0 sample.7z enwik8
7zz x -mmt=1 -mmtf=off -bso0 -bsp0 -oout sample.7z
cmp enwik8 out/enwik8
7zz l -slt sample.7z
```
