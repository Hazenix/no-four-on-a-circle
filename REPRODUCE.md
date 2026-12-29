# Reproducing the results

All paths below start at the project root. Check the certificates first. Rediscovering them takes much longer and is unnecessary for the lower bounds.

## 1. Verify the point lists

```sh
python3 verify_all.py
python3 -B -m unittest discover -s tests
```

Use Python 3.9 or later without `-O`. The two certificate checkers have no common search or geometry code. They reject invalid counts, repeated points, malformed pairs, nonintegral coordinates and out-of-range points. Each test enumerates unordered four-subsets, including all subsets of five or more points on the same curve. [The frozen record](evidence/verification.json) includes all failed quadruples of the predecessors and the SHA-256 digest of each input file. The runner compares the full output with this record and rejects missing or unregistered certificates.

| Order | Size | Four-subsets per file | Predecessor violations | Final violations |
|---:|---:|---:|---:|---:|
| 32 | 62 | 557,845 | 4 | 0 |
| 33 | 64 | 635,376 | 8 | 0 |
| 48 | 90 | 2,555,190 | 6 | 0 |

Check an individual file with either command below. An invalid point set gives a nonzero exit status.

```sh
python3 -I -S -B verify/determinant.py 48 90 data/solutions/n48-k90.json
python3 -I -S -B verify/geometry.py 48 90 data/solutions/n48-k90.json
```

## 2. Verify the repair distances

```sh
python3 verify/buckets.py
python3 verify/experiments.py
```

The first method uses only Python. For every triple it enumerates the intersections of the corresponding circle or line with the grid. To test an outsider it builds deletion sets by adding one member of each still unhit constraint. It also includes supersets, up to the size of the displayed repair. Exactly one deletion set per board admits as many individual insertions as deletions. The verified final set realizes it.

The second method uses `c++` or the compiler named by `CXX`. Use Clang or GCC with C++17 and unsigned 128-bit integer support. The program compiles in a temporary directory. [distance.cpp](verify/distance.cpp) checks each outsider against all old triples and branches on disjoint choices of the first removed point of a still unhit edge. It counts the nonempty lists, checks completions and tests all one-point extensions of the final sets. [minors.cpp](verify/minors.cpp) supplies a third independent determinant calculation. It also checks all 2,906 training rows. The training audit processes over seven billion four-subsets. See [expected output](evidence/experiments.txt).

## 3. Replay the discovery runs

```sh
python3 reproduce.py 32
python3 reproduce.py 33
python3 reproduce.py 48
python3 reproduce.py 48 --trace
```

Without an order, `python3 reproduce.py` runs all three full searches sequentially. Give a single compiler executable via `CXX` if necessary. Replay was designed for arm64 macOS, Apple Clang 16.0.0, libc++ 180100 and Python 3.9.6. The original host reported macOS 27.3.1. The Python verifiers do not depend on this toolchain. Other C++ libraries can change random permutations, floating-point rounding or tie ordering. A trajectory mismatch raises an error. Leave several GiB free for order 48. Each solver is single-threaded.

| Order | Master seed | Maximum restarts × steps | Winning restart / step | Ordinary exchanges | Wall s | CPU s | Max RSS bytes |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 32132 | 400 × 250000 | 90 / 3508 | 22,503,508 | 344.74 | 315.03 | 604,504,064 |
| 33 | 33009 | 130 × 200000 | 37 / 89470 | 7,489,470 | 139.50 | 114.20 | 819,216,384 |
| 48 | 4815488 | 264 × 168000 | 225 / 162639 | 37,962,639 | 2086.47 | 1512.01 | 2,205,351,936 |

These are individual discovery runs. Compilation, other trials and creation of the training examples are excluded. CPU time is user plus system time. A step counts an ordinary exchange, excluding the terminal repair. Restart numbering starts at zero. [Machine-readable timings](evidence/discovery.csv) preserve both CPU components. Runtime varies with machine load.

`reproduce.py` builds the exact source variants used for the certificates. The first two use `-O3 -std=c++17 -DPACKED -DPREFETCH`. The order-48 build uses `-O3 -std=c++17 -DDEEPER -DEXTRA_CENTER -DJOIN -DISLAND -DREFIT -DLEARN -DPOLICIES` with `-mcpu=native` on Arm. Other conditional branches belong to exploratory variants and are outside the supported builds. Launch through the runner with the supplied inputs. The C++ solvers are research programs for these bounded parameters and trusted files.

The order-32 predecessor was recorded on replay. Order 33 wrote both states directly. A full order-48 replay starts at restart 0 and checks the final bytes. The optional `--trace` diagnostic uses a temporary instrumented copy, skips the first 225 restarts and saves the state before the final exchange. It checks both files. The restart seed is 27316163. Substituting it for the master seed changes the training subsamples. The [frozen training file](data/training/elite48.txt) is an input to reproduction, with a documented [origin](NOTICE.md). Regenerating the exploratory corpus is outside these commands.

## 4. Rebuild the figures and note

```sh
python3 src/tools/figures.py
(cd report && tectonic note.tex)
```

The Python generator reads the coordinates and frozen evidence, then writes SVG plates, the offline data script and the TeX figure and table inputs. The exchange lists and disjoint conflict witnesses in the proof are mathematical statements. The typeset PDF uses Tectonic 0.17.0 with BibTeX. First use may fetch TeX packages. The PDF includes build metadata, so compare pages and content across fresh builds.

The SVG files require no additional software. For optional PNG exports use Node.js and Sharp 0.35.6, with `node src/tools/raster.cjs`. The rasterizer uses local fonts. For the optional offline Chromium test, install Playwright and its Chromium browser in a separate environment and run `node tests/site.cjs`. Set `BROWSER` only to override the browser executable. These tools are unnecessary for the mathematics. The interactive page has no third-party scripts and makes no network requests.
