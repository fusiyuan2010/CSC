# CSC and 7-Zip across compression levels

[Summary CSV](7zip-levels.csv) · [Individual runs](7zip-levels-runs.csv) · [Earlier comparison](7ZIP.md)

All measurements are single-threaded, one command at a time. The 47 public
files and enwik8 are reported separately. CSC uses its standalone stream
format with a 32 MiB dictionary request at all five levels. Both 7-Zip
methods were tested at all nine compression levels with their own presets
and with the dictionary fixed at 32 MiB. The level numbers have different
meanings across codecs.

## Reading the results

- At the fast end, CSC m1 and native LZMA2 mx1 took 4.20 and 4.22 seconds
  to encode the public set. CSC m1 used 4.90% fewer bytes. LZMA2 decoded
  in 1.41 seconds compared with 1.86 for CSC.
- CSC m2 used 4.21% fewer bytes than native LZMA2 mx3 on that set.
  Encoding throughput was about 12% higher. Including decoding, the total
  time advantage fell to about 2%, small enough to warrant a repeat before
  choosing based on round-trip time alone.
- Moving from CSC m4 to m5 on the public set reduced output by 1.80 MB
  (3.23%) and increased encoding time from 11.95 to 26.82 seconds. The two
  levels decoded in roughly two seconds.
- On enwik8, CSC m4 finished encoding in 7.76 seconds. Its output was
  1,407 bytes smaller than native LZMA2 mx9, which took 48.25 seconds.
  The corresponding decoding times were 0.77 and 0.46 seconds.
- On the public aggregate the smallest output was 53,072,168 bytes with
  native LZMA levels 7, 8 and 9. CSC m5 used 1.38% more space. Against
  native LZMA2 mx9, CSC m5 had 1.88 times the encoding throughput and
  0.65 times the decoding throughput. Its round trip took 28.75 seconds,
  compared with 51.61 seconds for LZMA2 mx9.
- All three native levels 7 through 9 had equal output sizes on each file
  within each 7-Zip method. Larger inputs or different file types could
  separate those presets.
- Fixing the dictionary changes the comparison. On all 48 inputs the 32 MiB
  tests produced three groups of equal lengths within each 7-Zip codec.
  Setting the dictionary back to the preset changes the result especially
  at the fast end. The stream_method column in the run CSV records the archive's
  declared dictionary, which can be lower than the nominal preset. At mx5
  both dictionary settings produced identical lengths on all 48 inputs
  for each method.

The 47 public entries include the 12 Silesia files, which account for about
92% of their input bytes. File sizes include the raw CSC stream header or
7z archive metadata as applicable. The per-file CSV is useful for small
files where that distinction and process startup matter most.

## Selected comparisons

Size change is relative to the named 7-Zip setting. Speed is CSC throughput divided by 7-Zip throughput. A value above 1 favors CSC.

| Input | CSC | 7-Zip | Size change | Encode speed | Decode speed | Round-trip speed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Public | CSC m1 | LZMA2 mx1 native | -4.90% | 1.00× | 0.76× | 0.93× |
| Public | CSC m2 | LZMA2 mx3 native | -4.21% | 1.12× | 0.73× | 1.02× |
| Public | CSC m3 | LZMA2 mx5 native | +5.53% | 4.54× | 0.61× | 3.84× |
| Public | CSC m4 | LZMA2 mx5 native | +3.05% | 3.58× | 0.63× | 3.16× |
| Public | CSC m5 | LZMA2 mx5 native | -0.28% | 1.59× | 0.65× | 1.53× |
| Public | CSC m5 | LZMA2 mx9 | +1.35% | 1.87× | 0.64× | 1.79× |
| Public | CSC m5 | LZMA2 mx9 native | +1.37% | 1.88× | 0.65× | 1.79× |
| Public | CSC m5 | LZMA mx9 native | +1.38% | 1.88× | 0.65× | 1.79× |
| enwik8 | CSC m1 | LZMA2 mx1 native | -16.38% | 0.92× | 0.85× | 0.90× |
| enwik8 | CSC m2 | LZMA2 mx3 native | -14.90% | 1.14× | 0.79× | 1.08× |
| enwik8 | CSC m3 | LZMA2 mx5 native | +0.09% | 6.65× | 0.57× | 5.95× |
| enwik8 | CSC m4 | LZMA2 mx5 native | -2.37% | 5.38× | 0.60× | 4.94× |
| enwik8 | CSC m5 | LZMA2 mx5 native | -4.84% | 2.64× | 0.62× | 2.55× |
| enwik8 | CSC m5 | LZMA2 mx9 | -4.13% | 2.75× | 0.66× | 2.66× |
| enwik8 | CSC m5 | LZMA2 mx9 native | -2.54% | 3.05× | 0.62× | 2.94× |
| enwik8 | CSC m5 | LZMA mx9 native | -2.52% | 3.04× | 0.61× | 2.93× |
| Silesia | CSC m1 | LZMA2 mx1 native | -4.93% | 0.97× | 0.73× | 0.90× |
| Silesia | CSC m2 | LZMA2 mx3 native | -4.06% | 1.11× | 0.70× | 1.01× |
| Silesia | CSC m3 | LZMA2 mx5 native | +5.83% | 4.64× | 0.58× | 3.90× |
| Silesia | CSC m4 | LZMA2 mx5 native | +3.30% | 3.66× | 0.60× | 3.21× |
| Silesia | CSC m5 | LZMA2 mx5 native | -0.16% | 1.59× | 0.62× | 1.53× |
| Silesia | CSC m5 | LZMA2 mx9 | +1.56% | 1.89× | 0.61× | 1.80× |
| Silesia | CSC m5 | LZMA2 mx9 native | +1.59% | 1.90× | 0.62× | 1.81× |
| Silesia | CSC m5 | LZMA mx9 native | +1.59% | 1.90× | 0.62× | 1.81× |

## Moving up one CSC level on the 47 public files

Time changes are relative to the preceding level. Positive values mean more time.

| Step | Bytes saved | Size reduction | Extra encode s | Decode change s | Round-trip change s |
| --- | ---: | ---: | ---: | ---: | ---: |
| m1 → m2 | 1,762,749 | 2.92% | +1.108 | -0.071 | +1.036 |
| m2 → m3 | 1,608,907 | 2.75% | +4.104 | +0.264 | +4.368 |
| m3 → m4 | 1,334,555 | 2.34% | +2.533 | -0.059 | +2.475 |
| m4 → m5 | 1,797,405 | 3.23% | +14.875 | -0.064 | +14.811 |

## Moving up one CSC level on enwik8

Time changes are relative to the preceding level. Positive values mean more time.

| Step | Bytes saved | Size reduction | Extra encode s | Decode change s | Round-trip change s |
| --- | ---: | ---: | ---: | ---: | ---: |
| m1 → m2 | 1,032,492 | 3.74% | +0.663 | -0.030 | +0.633 |
| m2 → m3 | 1,124,886 | 4.24% | +3.229 | +0.124 | +3.353 |
| m3 → m4 | 625,461 | 2.46% | +1.483 | -0.038 | +1.444 |
| m4 → m5 | 628,243 | 2.53% | +8.059 | -0.025 | +8.033 |

## 47 public files (230,792,956 input bytes)

| CSC, 32 MiB | Output MB | Encode MB/s | Decode MB/s | Total s |
| --- | ---: | ---: | ---: | ---: |
| m1 | 60.308 | 54.93 | 123.81 | 6.065 |
| m2 | 58.545 | 43.47 | 128.74 | 7.102 |
| m3 | 56.937 | 24.52 | 112.22 | 11.470 |
| m4 | 55.602 | 19.32 | 115.51 | 13.944 |
| m5 | 53.805 | 8.61 | 119.33 | 28.755 |

7-Zip presets on the left and the same levels with a 32 MiB dictionary on the right. Both groups use MB, MB/s and seconds.

| 7-Zip | Preset MB | Enc | Dec | Total s | Fixed MB | Enc | Dec | Total s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| LZMA2 mx1 | 63.417 | 54.68 | 163.96 | 5.629 | 60.779 | 28.89 | 178.99 | 9.277 |
| LZMA2 mx2 | 61.987 | 49.73 | 170.54 | 5.994 | 60.779 | 28.20 | 177.49 | 9.485 |
| LZMA2 mx3 | 61.117 | 38.97 | 177.20 | 7.225 | 60.779 | 28.87 | 177.96 | 9.290 |
| LZMA2 mx4 | 60.827 | 29.83 | 177.53 | 9.036 | 60.779 | 28.90 | 178.81 | 9.278 |
| LZMA2 mx5 | 53.954 | 5.40 | 183.20 | 44.001 | 53.954 | 5.42 | 184.09 | 43.869 |
| LZMA2 mx6 | 53.942 | 5.41 | 183.28 | 43.951 | 53.954 | 5.43 | 183.93 | 43.767 |
| LZMA2 mx7 | 53.075 | 4.60 | 184.71 | 51.393 | 53.090 | 4.62 | 185.47 | 51.237 |
| LZMA2 mx8 | 53.075 | 4.58 | 184.69 | 51.616 | 53.090 | 4.62 | 185.52 | 51.220 |
| LZMA2 mx9 | 53.075 | 4.58 | 184.63 | 51.608 | 53.090 | 4.61 | 185.44 | 51.341 |
| LZMA mx1 | 63.406 | 54.64 | 162.28 | 5.646 | 60.770 | 29.05 | 177.67 | 9.243 |
| LZMA mx2 | 61.977 | 50.26 | 171.43 | 5.938 | 60.770 | 28.55 | 177.40 | 9.384 |
| LZMA mx3 | 61.108 | 39.16 | 176.20 | 7.203 | 60.770 | 28.89 | 176.76 | 9.294 |
| LZMA mx4 | 60.818 | 30.24 | 177.40 | 8.933 | 60.770 | 29.07 | 178.20 | 9.234 |
| LZMA mx5 | 53.947 | 5.40 | 182.61 | 43.987 | 53.947 | 5.41 | 183.19 | 43.896 |
| LZMA mx6 | 53.935 | 5.37 | 183.33 | 44.257 | 53.947 | 5.43 | 183.66 | 43.784 |
| LZMA mx7 | 53.072 | 4.60 | 181.27 | 51.460 | 53.086 | 4.61 | 183.53 | 51.318 |
| LZMA mx8 | 53.072 | 4.59 | 184.79 | 51.528 | 53.086 | 4.62 | 184.66 | 51.214 |
| LZMA mx9 | 53.072 | 4.59 | 184.24 | 51.546 | 53.086 | 4.61 | 184.88 | 51.293 |

## enwik8 (100,000,000 input bytes)

| CSC, 32 MiB | Output MB | Encode MB/s | Decode MB/s | Total s |
| --- | ---: | ---: | ---: | ---: |
| m1 | 27.581 | 41.90 | 139.27 | 3.105 |
| m2 | 26.548 | 32.79 | 145.41 | 3.738 |
| m3 | 25.423 | 15.93 | 123.24 | 7.090 |
| m4 | 24.798 | 12.88 | 129.36 | 8.535 |
| m5 | 24.170 | 6.32 | 133.75 | 16.568 |

7-Zip presets on the left and the same levels with a 32 MiB dictionary on the right. Both groups use MB, MB/s and seconds.

| 7-Zip | Preset MB | Enc | Dec | Total s | Fixed MB | Enc | Dec | Total s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| LZMA2 mx1 | 32.984 | 45.64 | 163.56 | 2.802 | 30.574 | 16.40 | 190.33 | 6.624 |
| LZMA2 mx2 | 31.895 | 41.23 | 174.97 | 2.997 | 30.574 | 16.26 | 182.66 | 6.699 |
| LZMA2 mx3 | 31.196 | 28.70 | 185.15 | 4.025 | 30.574 | 16.34 | 189.25 | 6.647 |
| LZMA2 mx4 | 30.732 | 18.03 | 189.47 | 6.074 | 30.574 | 16.14 | 189.19 | 6.726 |
| LZMA2 mx5 | 25.400 | 2.40 | 216.54 | 42.193 | 25.400 | 2.40 | 216.03 | 42.130 |
| LZMA2 mx6 | 25.072 | 2.22 | 215.42 | 45.494 | 25.400 | 2.40 | 216.43 | 42.063 |
| LZMA2 mx7 | 24.799 | 2.08 | 216.22 | 48.535 | 25.211 | 2.29 | 218.23 | 44.041 |
| LZMA2 mx8 | 24.799 | 2.08 | 212.93 | 48.531 | 25.211 | 2.30 | 217.53 | 43.949 |
| LZMA2 mx9 | 24.799 | 2.07 | 215.97 | 48.710 | 25.211 | 2.30 | 203.22 | 44.056 |
| LZMA mx1 | 32.978 | 45.73 | 161.54 | 2.806 | 30.568 | 16.40 | 189.62 | 6.625 |
| LZMA mx2 | 31.889 | 41.50 | 175.60 | 2.979 | 30.568 | 15.98 | 188.94 | 6.788 |
| LZMA mx3 | 31.190 | 28.55 | 184.89 | 4.044 | 30.568 | 16.14 | 189.15 | 6.726 |
| LZMA mx4 | 30.726 | 17.78 | 189.71 | 6.150 | 30.568 | 16.29 | 190.16 | 6.666 |
| LZMA mx5 | 25.395 | 2.40 | 215.99 | 42.057 | 25.395 | 2.40 | 214.11 | 42.156 |
| LZMA mx6 | 25.067 | 2.22 | 215.65 | 45.560 | 25.395 | 2.40 | 216.41 | 42.167 |
| LZMA mx7 | 24.794 | 2.08 | 217.08 | 48.620 | 25.206 | 2.30 | 216.64 | 43.952 |
| LZMA mx8 | 24.794 | 2.07 | 216.22 | 48.739 | 25.206 | 2.30 | 217.99 | 43.995 |
| LZMA mx9 | 24.794 | 2.08 | 217.90 | 48.544 | 25.206 | 2.29 | 218.26 | 44.125 |

## Silesia (211,938,580 input bytes)

| CSC, 32 MiB | Output MB | Encode MB/s | Decode MB/s | Total s |
| --- | ---: | ---: | ---: | ---: |
| m1 | 55.574 | 55.37 | 126.89 | 5.498 |
| m2 | 53.938 | 43.76 | 132.32 | 6.444 |
| m3 | 52.503 | 25.09 | 113.66 | 10.312 |
| m4 | 51.248 | 19.78 | 117.01 | 12.525 |
| m5 | 49.531 | 8.63 | 121.16 | 26.310 |

7-Zip presets on the left and the same levels with a 32 MiB dictionary on the right. Both groups use MB, MB/s and seconds.

| 7-Zip | Preset MB | Enc | Dec | Total s | Fixed MB | Enc | Dec | Total s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| LZMA2 mx1 | 58.456 | 56.98 | 172.74 | 4.947 | 55.886 | 28.40 | 190.72 | 8.575 |
| LZMA2 mx2 | 57.084 | 51.73 | 182.08 | 5.261 | 55.886 | 27.68 | 189.59 | 8.776 |
| LZMA2 mx3 | 56.224 | 39.28 | 188.43 | 6.520 | 55.886 | 28.40 | 190.08 | 8.579 |
| LZMA2 mx4 | 55.934 | 29.39 | 189.08 | 8.333 | 55.886 | 28.40 | 190.36 | 8.575 |
| LZMA2 mx5 | 49.609 | 5.41 | 195.30 | 40.245 | 49.609 | 5.42 | 195.88 | 40.175 |
| LZMA2 mx6 | 49.597 | 5.40 | 195.21 | 40.306 | 49.609 | 5.43 | 195.60 | 40.142 |
| LZMA2 mx7 | 48.757 | 4.56 | 196.88 | 47.528 | 48.772 | 4.58 | 197.68 | 47.365 |
| LZMA2 mx8 | 48.757 | 4.54 | 196.83 | 47.755 | 48.772 | 4.58 | 197.61 | 47.351 |
| LZMA2 mx9 | 48.757 | 4.55 | 196.97 | 47.663 | 48.772 | 4.57 | 197.69 | 47.436 |
| LZMA mx1 | 58.445 | 57.20 | 172.30 | 4.935 | 55.877 | 28.56 | 189.53 | 8.538 |
| LZMA mx2 | 57.075 | 51.90 | 181.86 | 5.249 | 55.877 | 28.05 | 189.58 | 8.673 |
| LZMA mx3 | 56.215 | 39.49 | 187.64 | 6.496 | 55.877 | 28.40 | 188.83 | 8.585 |
| LZMA mx4 | 55.925 | 29.83 | 189.43 | 8.223 | 55.877 | 28.57 | 189.99 | 8.534 |
| LZMA mx5 | 49.602 | 5.40 | 194.45 | 40.302 | 49.602 | 5.42 | 195.27 | 40.218 |
| LZMA mx6 | 49.590 | 5.36 | 195.40 | 40.603 | 49.602 | 5.43 | 195.92 | 40.131 |
| LZMA mx7 | 48.754 | 4.56 | 192.97 | 47.600 | 48.768 | 4.58 | 195.56 | 47.341 |
| LZMA mx8 | 48.754 | 4.55 | 197.14 | 47.605 | 48.768 | 4.58 | 197.08 | 47.330 |
| LZMA mx9 | 48.754 | 4.55 | 196.69 | 47.678 | 48.768 | 4.57 | 197.15 | 47.433 |

## Identical output lengths across levels

These groups had exactly the same output length on each of the 48 inputs. They were timed independently. Equal lengths do not establish byte-identical archives.

| Method | 32 MiB groups | Preset groups |
| --- | ---: | ---: |
| LZMA2 | 1, 2, 3, 4 / 5, 6 / 7, 8, 9 | 7, 8, 9 |
| LZMA | 1, 2, 3, 4 / 5, 6 / 7, 8, 9 | 7, 8, 9 |

## 7-Zip dictionary sizes reported for enwik8

| Level | LZMA2 preset | LZMA preset | Both fixed |
| --- | ---: | ---: | ---: |
| mx1 | 256 KiB | 256 KiB | 32 MiB |
| mx2 | 1 MiB | 1 MiB | 32 MiB |
| mx3 | 4 MiB | 4 MiB | 32 MiB |
| mx4 | 16 MiB | 16 MiB | 32 MiB |
| mx5 | 32 MiB | 32 MiB | 32 MiB |
| mx6 | 64 MiB | 64 MiB | 32 MiB |
| mx7 | 96 MiB | 96 MiB | 32 MiB |
| mx8 | 96 MiB | 96 MiB | 32 MiB |
| mx9 | 96 MiB | 96 MiB | 32 MiB |

## Method

- CSC at `967675f` built using Apple Clang 21 and the release Makefile. The
  executable was `csc`, which performs synchronous I/O. CSArc starts separate
  I/O threads even at one codec worker. The reference was the
  [official macOS arm64 build of 7-Zip 26.06](https://github.com/ip7z/7zip/releases/tag/26.06).
- Each command ran alone with one compression or decompression thread.
  CSC wrote a bare stream. 7-Zip wrote one LZMA or LZMA2 stream in a 7z
  archive with a file name, timestamp and checksum. Sizes include these
  differences. There was no cross-file history. Filters were left enabled.
  Level zero is a raw copy and is excluded.
- CSC requested 32 MiB throughout. Each 7-Zip level was measured once with
  the dictionary set to 32 MiB and separately with no dictionary override.
  A preset dictionary can be capped by file size. The method field in the
  raw CSV comes from the 7-Zip archive listing.
- All input files were read once before the timed process to warm the file
  cache. Wall times cover startup, file I/O and close. Byte comparisons
  and archive listings ran outside the timer. Each timed round trip
  extracted to a fresh path and passed an exact byte comparison.
- The initial single-thread measurements were reused. On enwik8, CSC m2,
  m3 and m4 each have three measurements, and fixed-dictionary LZMA2 mx3
  has four. Repeats use separate medians for each phase. All other settings
  have one measurement per file. Small timing differences can be noise.
- Totals sum bytes and times over independent files. Throughput divides
  original bytes by elapsed seconds and uses decimal MB. Total time adds
  compression and decompression. Peak memory is the largest per-process
  RSS in the group. See the [corpus inventory](CORPORA.md) for file sets.
  The 47-entry group excludes enwik8. Silesia contributes about 92% of
  the group's input bytes. Calgary pic and Canterbury ptt5 contain the
  same data and are counted in their respective groups.
- The summary CSV contains 41 settings for each of the six individual
  inputs or collections plus a public aggregate. The run CSV contains
  1,977 measured compress/decompress pairs, without duplicating aggregates.

### Reproduction

Run from an input directory with fresh output paths. Vary CSC from 1 to 5
and 7-Zip from 1 to 9. Use either LZMA or LZMA2. For native 7-Zip presets
omit the dictionary suffix. Both 7-Zip commands set a single thread and
disable filter multithreading.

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
