# CSArc on public compression corpora

The baseline is `c5dbe09`. The comparison build is the same local release
used for [enwik8](RESULTS.md). No model changes or tuning were made during
this benchmark. Every pair below runs from baseline to current. Negative
changes mean fewer bytes or less elapsed time.

## Key findings

- Across 47 file entries and five levels, all 235 comparisons improved
  compression and total time. Extraction was faster in 234. Archive size
  fell in 208 cases and grew in 27.
- Silesia round trips took 19.55–22.94% less time. The total archive size
  fell by 0.26–1.75%. At m2, mozilla alone added 287,049 bytes, offsetting
  part of the savings from the other files.
- The largest relative size increase was kennedy.xls at m3, up 3,650 bytes
  (6.37%). The only slower extraction, sao at m5, remained slower on the
  nine-run recheck below.
- All 1,458 full round trips passed byte comparison, including the extra
  batch tests. The recheck added 18 successful extractions.

## Separate archives

Each file starts with an empty history. Rows sum per-file medians, including
archive headers, the compressed file index and checksums. These are workload
totals for the named files, not the mean of file compression ratios.

| Corpus and level | Archive bytes | Compress (s) | Extract (s) | Round trip (s) |
| --- | ---: | ---: | ---: | ---: |
| Silesia m1 | 56,193,614 → 55,575,910 (-1.10%) | 4.696 → 3.827 (-18.52%) | 2.322 → 1.680 (-27.64%) | 7.022 → 5.512 (-21.51%) |
| Silesia m2 | 54,078,492 → 53,940,122 (-0.26%) | 6.114 → 4.809 (-21.35%) | 2.226 → 1.616 (-27.39%) | 8.341 → 6.427 (-22.94%) |
| Silesia m3 | 53,437,292 → 52,504,444 (-1.75%) | 10.538 → 8.526 (-19.10%) | 2.408 → 1.889 (-21.55%) | 12.946 → 10.416 (-19.55%) |
| Silesia m4 | 51,858,235 → 51,249,391 (-1.17%) | 13.861 → 10.802 (-22.07%) | 2.293 → 1.835 (-19.96%) | 16.163 → 12.634 (-21.83%) |
| Silesia m5 | 49,791,658 → 49,532,817 (-0.52%) | 31.794 → 24.443 (-23.12%) | 2.195 → 1.757 (-19.97%) | 33.983 → 26.203 (-22.89%) |
| Canterbury Large m1 | 2,935,061 → 2,854,540 (-2.74%) | 0.271 → 0.195 (-27.83%) | 0.143 → 0.084 (-40.99%) | 0.409 → 0.279 (-31.67%) |
| Canterbury Large m2 | 2,799,271 → 2,755,788 (-1.55%) | 0.324 → 0.260 (-19.78%) | 0.128 → 0.077 (-39.70%) | 0.447 → 0.338 (-24.56%) |
| Canterbury Large m3 | 2,710,766 → 2,628,572 (-3.03%) | 0.712 → 0.631 (-11.31%) | 0.129 → 0.077 (-39.90%) | 0.839 → 0.709 (-15.50%) |
| Canterbury Large m4 | 2,633,320 → 2,566,401 (-2.54%) | 0.960 → 0.852 (-11.31%) | 0.128 → 0.074 (-42.46%) | 1.087 → 0.926 (-14.82%) |
| Canterbury Large m5 | 2,543,546 → 2,501,928 (-1.64%) | 2.031 → 1.778 (-12.46%) | 0.114 → 0.068 (-40.03%) | 2.142 → 1.847 (-13.80%) |
| Calgary m1 | 918,734 → 901,436 (-1.88%) | 0.265 → 0.100 (-62.30%) | 0.244 → 0.067 (-72.45%) | 0.509 → 0.167 (-67.22%) |
| Calgary m2 | 901,093 → 890,157 (-1.21%) | 0.271 → 0.108 (-60.21%) | 0.242 → 0.067 (-72.53%) | 0.511 → 0.174 (-65.94%) |
| Calgary m3 | 875,633 → 861,278 (-1.64%) | 0.328 → 0.167 (-49.06%) | 0.240 → 0.067 (-72.07%) | 0.557 → 0.234 (-58.06%) |
| Calgary m4 | 866,064 → 854,253 (-1.36%) | 0.342 → 0.188 (-44.84%) | 0.239 → 0.067 (-72.06%) | 0.580 → 0.255 (-56.01%) |
| Calgary m5 | 859,073 → 848,801 (-1.20%) | 0.369 → 0.231 (-37.35%) | 0.241 → 0.067 (-72.32%) | 0.609 → 0.298 (-51.08%) |
| Canterbury m1 | 556,029 → 528,390 (-4.97%) | 0.191 → 0.074 (-61.26%) | 0.190 → 0.050 (-73.58%) | 0.379 → 0.124 (-67.22%) |
| Canterbury m2 | 543,130 → 518,563 (-4.52%) | 0.213 → 0.081 (-61.90%) | 0.189 → 0.049 (-73.80%) | 0.401 → 0.130 (-67.53%) |
| Canterbury m3 | 513,916 → 507,431 (-1.26%) | 0.261 → 0.146 (-43.93%) | 0.189 → 0.050 (-73.81%) | 0.448 → 0.195 (-56.47%) |
| Canterbury m4 | 515,104 → 502,467 (-2.45%) | 0.287 → 0.160 (-44.28%) | 0.190 → 0.050 (-73.70%) | 0.477 → 0.209 (-56.13%) |
| Canterbury m5 | 510,267 → 499,728 (-2.07%) | 0.341 → 0.192 (-43.59%) | 0.189 → 0.050 (-73.38%) | 0.523 → 0.243 (-53.60%) |
| Snappy subset m1 | 457,956 → 453,912 (-0.88%) | 0.123 → 0.045 (-63.03%) | 0.119 → 0.031 (-73.73%) | 0.240 → 0.077 (-67.94%) |
| Snappy subset m2 | 448,748 → 446,808 (-0.43%) | 0.139 → 0.050 (-64.21%) | 0.120 → 0.032 (-73.66%) | 0.255 → 0.081 (-68.19%) |
| Snappy subset m3 | 443,443 → 440,767 (-0.60%) | 0.132 → 0.065 (-50.77%) | 0.122 → 0.032 (-73.66%) | 0.253 → 0.097 (-61.60%) |
| Snappy subset m4 | 437,608 → 435,422 (-0.50%) | 0.168 → 0.079 (-53.24%) | 0.123 → 0.032 (-73.84%) | 0.291 → 0.111 (-61.89%) |
| Snappy subset m5 | 429,048 → 427,245 (-0.42%) | 0.192 → 0.122 (-36.43%) | 0.122 → 0.032 (-73.80%) | 0.314 → 0.154 (-51.11%) |

## One invocation per small collection

These runs pass all filenames to a single archive command in lexical order.
They reduce process startup overhead, and CSArc can group related files.
Compare the two builds within a row. The packaging differs from the first test.

| Corpus and level | Archive bytes | Compress (s) | Extract (s) | Round trip (s) |
| --- | ---: | ---: | ---: | ---: |
| Calgary m2 | 874,513 → 869,729 (-0.55%) | 0.101 → 0.080 (-20.61%) | 0.049 → 0.030 (-38.46%) | 0.150 → 0.110 (-26.43%) |
| Calgary m5 | 828,542 → 826,395 (-0.26%) | 0.251 → 0.224 (-10.84%) | 0.049 → 0.031 (-35.98%) | 0.300 → 0.255 (-14.97%) |
| Canterbury m2 | 526,136 → 505,160 (-3.99%) | 0.074 → 0.054 (-27.21%) | 0.034 → 0.023 (-30.22%) | 0.103 → 0.077 (-24.78%) |
| Canterbury m5 | 488,354 → 482,242 (-1.25%) | 0.204 → 0.169 (-17.12%) | 0.033 → 0.024 (-27.76%) | 0.235 → 0.193 (-17.83%) |
| Canterbury Large m2 | 2,792,744 → 2,755,851 (-1.32%) | 0.310 → 0.256 (-17.27%) | 0.108 → 0.070 (-35.17%) | 0.418 → 0.326 (-21.94%) |
| Canterbury Large m5 | 2,533,455 → 2,500,564 (-1.30%) | 2.107 → 1.783 (-15.39%) | 0.091 → 0.061 (-33.19%) | 2.200 → 1.844 (-16.20%) |
| Snappy subset m2 | 434,557 → 433,046 (-0.35%) | 0.044 → 0.031 (-30.66%) | 0.033 → 0.016 (-53.24%) | 0.077 → 0.046 (-40.01%) |
| Snappy subset m5 | 415,560 → 414,191 (-0.33%) | 0.118 → 0.099 (-15.91%) | 0.032 → 0.016 (-49.20%) | 0.151 → 0.115 (-23.62%) |

## Silesia detail

Throughput uses the sum of original file sizes divided by summed median wall
time. Memory is the largest per-file median peak RSS in each direction.
The final two columns count files with strictly better results.

| Level | Encode MB/s | Decode MB/s | Encode MiB | Decode MiB | Smaller | Faster decode |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| m1 | 45.13 → 55.39 | 91.29 → 126.15 | 108.9 → 118.8 | 51.6 → 53.1 | 10/12 | 12/12 |
| m2 | 34.66 → 44.07 | 95.20 → 131.11 | 140.8 → 182.1 | 53.1 → 51.3 | 9/12 | 12/12 |
| m3 | 20.11 → 24.86 | 88.03 → 112.22 | 140.9 → 182.1 | 51.6 → 53.3 | 11/12 | 12/12 |
| m4 | 15.29 → 19.62 | 92.44 → 115.49 | 140.9 → 182.1 | 53.0 → 53.3 | 9/12 | 12/12 |
| m5 | 6.67 → 8.67 | 96.55 → 120.65 | 301.0 → 374.1 | 51.5 → 51.3 | 10/12 | 11/12 |

| File | m2 size | m2 extract time | m5 size | m5 extract time |
| --- | ---: | ---: | ---: | ---: |
| dickens | -1.55% | -36.65% | -0.59% | -34.82% |
| mozilla | +1.91% | -20.94% | +1.51% | -17.33% |
| mr | -0.70% | -33.53% | -4.35% | -4.87% |
| nci | +0.14% | -39.54% | -0.08% | -39.94% |
| ooffice | -0.37% | -22.54% | -0.38% | -16.38% |
| osdb | -2.59% | -25.83% | -1.41% | -15.03% |
| reymont | -3.51% | -37.99% | -0.93% | -26.80% |
| samba | -0.80% | -28.40% | -0.47% | -24.84% |
| sao | +1.19% | -15.99% | -2.00% | +3.61% |
| webster | -2.43% | -31.61% | -1.89% | -24.80% |
| x-ray | −<0.01% | -31.93% | −<0.01% | -29.49% |
| xml | -0.27% | -40.41% | +0.77% | -43.62% |

## Extraction recheck

Every file and level whose initial median extraction time increased was
tested again. Each build created its own archive once, then extracted it nine
times, alternating build order. Each output was checked and removed before
reuse. These medians in milliseconds are independent of the primary table.

| Corpus | File | Level | Baseline ms | Current ms | Time change |
| --- | --- | ---: | ---: | ---: | ---: |
| Silesia | sao | m5 | 213.315 | 216.790 | +1.63% |

## Inputs and method

- [Silesia](https://sun.aei.polsl.pl/~sdeor/index.php?page=silesia) has 12 files
  totaling 211,938,580 bytes. The original ZIP matched the author's file sizes
  and MD5 checksums.
- [Calgary, Canterbury and Large](https://corpus.canterbury.ac.nz/descriptions/)
  use the 14, 11 and 3 listed files respectively. Calgary excludes paper3
  through paper6. Calgary pic and Canterbury ptt5 are identical, so the
  corpora are reported separately. The Large row covers only the three
  named files in the [CSV](corpora.csv).
- These three sets and seven Snappy samples came from a
  [pinned zlib-ng mirror](https://github.com/zlib-ng/corpora/tree/fd01e05b0e8d1736e7178427297f3790402d4bf4).
  The mirror had normalized line endings in alice29.txt, lcet10.txt,
  plrabn12.txt and world192.txt. Restoring CRLF produced exact matches to the
  [published SHA-1 values](https://q4.github.io/thesis-nsc.pdf#page=188).
  The 14 Calgary and 11 Canterbury files and two Large files matched those
  hashes. The mirror's bible.txt matched the published size. Mirror files
  used a common timestamp. Snappy here denotes the mirror's subset only.
- macOS arm64, Apple Clang 21. Both builds used their release Makefiles,
  with `TEST=-Dunix` on the baseline. Each invocation used one codec worker,
  its I/O threads and a 32 MiB dictionary limit. Levels ran in order 2, 5,
  1, 3, 4. The three pairs alternated old/new, new/old, old/new.
- Timing includes CLI launch, filesystem I/O, indexing and checksums, with
  normal OS caching. After each extraction, `cmp` verified every file outside
  the timer. Per-file medians are computed independently for each metric.
  The median of paired totals can differ from the sum of medians. Startup
  costs dominate many small files. The baseline progress thread polls for
  completion every 10 ms (csa_progress.cpp, line 33 in the baseline). The
  current CLI updates progress from workers. Small-file gains include this
  change and do not measure steady-state codec speed.
- [All per-file and batch medians](corpora.csv) include exact byte counts,
  elapsed seconds, peak RSS in MiB and relative changes. To reproduce a
  single file, build the baseline as in [the enwik8 report](RESULTS.md)
  and run the following from the project root.

```sh
python3 src/bench.py /path/to/file --baseline "$baseline/src/csarc" --levels 2 5 1 3 4
```
