# QuickFPS on CPU — Ordered Exactness and Performance

[Back to the project overview](../README.md)

**Both tree samplers matched the CPU reference at every step** on the
tested inputs, including the integer grid with frequent ties.
We compared [`ac883a3`](https://github.com/hanm2019/bucket-based_farthest-point-sampling_CPU/commit/ac883a37a1696c1a996e6dc1f4285a487330a9b3)
(**before**) with `ef6ddbd` (**after**), which resolves ties by original
input index and uses consistent FP32 distance calculations.

## Ordered exactness

We compared the original input index at each position with the index selected
by the CPU `baseline`. A mismatch counts one position where those indices
differ. Even swapping two points counts as two mismatches.

| Input | Program | Samples | Mismatches before | Mismatches after |
| --- | --- | ---: | ---: | ---: |
| Bundled cloud | `kdline 7` | 16,384 | 14 | **0** |
| Bundled cloud | `kdtree` | 16,384 | 32 | **0** |
| Integer grid | `kdline 7` | 4,096 | 4,083 | **0** |

We recorded these sequences separately from the timing runs. The
[regression test](../tests/ordered_exact.cpp) checks the full order on
the bundled cloud and on smaller inputs with ties and duplicate points.

## Performance

- **Bundled point cloud.** Across nine test cases, changes in median total
  CPU time ranged from −1.18% to +0.85%. At 4,096 samples, the fastest
  configuration was `kdline` at height 6, with a median of 17.43 ms.
- **Integer grid.** Many points were equally far from the selected set.
  At height 7, the new tie rule changed 4,083 of 4,096 selections and
  median total time rose by 17.69%.

All times are **medians in milliseconds**. Total time includes tree
construction, initialization, and sampling. Sampling time excludes tree
construction. The change column compares total times. A positive value
means the updated program took longer.

### Bundled cloud · 4,096 samples

The [example cloud](../data/000000.txt) contains 49,497 points. The number
after `kdline` is the tree height.

| Program | Total before | Total after | Change | Sampling before | Sampling after |
| --- | ---: | ---: | ---: | ---: | ---: |
| `kdline 5` | 21.483 | 21.358 | -0.58% | 20.030 | 19.908 |
| `kdline 6` | 17.593 | 17.430 | -0.92% | 15.828 | 15.693 |
| `kdline 7` | 19.099 | 19.030 | -0.36% | 17.017 | 16.948 |
| `kdline 8` | 28.183 | 28.123 | -0.21% | 25.719 | 25.661 |
| `kdline 9` | 50.199 | 50.312 | +0.23% | 47.328 | 47.438 |
| `kdtree` | 60.658 | 61.172 | +0.85% | 43.255 | 43.844 |
| `baseline` | 476.310 | 422.497 | -11.30% | 476.310 | 422.497 |

### Bundled cloud · 16,384 samples

| Program | Total before | Total after | Change | Sampling before | Sampling after |
| --- | ---: | ---: | ---: | ---: | ---: |
| `kdline 6` | 63.699 | 62.949 | -1.18% | 61.945 | 61.194 |
| `kdline 7` | 67.088 | 66.770 | -0.47% | 64.981 | 64.654 |
| `kdtree` | 99.926 | 99.228 | -0.70% | 83.047 | 82.683 |
| `baseline` | 1900.735 | 1676.780 | -11.78% | 1900.735 | 1676.780 |

### Synthetic clouds · 4,096 samples

We used `kdline` at height 7 for both inputs. For the uniform cloud, we
generated 49,497 points with Python's `random.Random(42)`, drawing each
coordinate independently from `[0, 1)`. The 64 × 64 × 12 grid contains
49,152 integer points, with x varying fastest.

| Input | Total before | Total after | Change | Sampling before | Sampling after |
| --- | ---: | ---: | ---: | ---: | ---: |
| Uniform | 34.193 | 33.239 | -2.79% | 29.989 | 29.053 |
| Grid | 22.401 | 26.363 | +17.69% | 20.378 | 24.404 |

## Frequent ties

A different choice between equally distant points can change later
selections and the number of buckets that need updating. To measure the
cost of handling ties while keeping the selections fixed, we ran a separate
experiment with `kdline` at height 7.

We temporarily assigned indices in partition order after building the tree.
After mapping the results back to the original indices, we verified that
both versions selected the same 4,096 points in the same order. Median
sampling time changed by **−0.17%** on the bundled cloud and **+14.36%**
on the grid. Renumbering also changes which index comparisons succeed,
so these figures give only an estimate of the cost of handling ties.

## Measurement method

| Setting | Value |
| --- | --- |
| Platform | Linux x86-64, virtual Intel Xeon Ice Lake, one pinned CPU |
| Build | GCC 13.3, CMake Release, `-O3 -ffp-contract=off` |
| Runs per version and configuration | 2 warmups followed by 20 measured runs |
| Run order | Alternating which version ran first in each pair |
| Timer | Process CPU time, excluding file input and report output |

For each run, we subtract `Build` from `RunTime` before computing the median
sampling time. The dense baseline has no tree, so its two times are equal.
We calculate the percentage change as `100 × (after / before − 1)` using
the median total times.

These timings reflect the combined effects of changes to storage, loops,
and tie handling. The baseline already visits points in input order, so it
needs no extra comparison to break ties. Small timing differences can
fall within run-to-run variation.

An [earlier README](https://github.com/hanm2019/bucket-based_farthest-point-sampling_CPU/blob/ac883a37a1696c1a996e6dc1f4285a487330a9b3/README.md)
reported 42 ms for roughly 50,000 input points and 4,000 samples. It did
not specify the processor or tree height, so we timed both versions on the
same machine for the tables above.

## Reproduce the comparison

Run the following commands from the repository root on Linux. You need
a Git checkout containing `ac883a3`, CMake 3.19 or later, a C++11 compiler,
Python 3, and `taskset`. Replace CPU 3 with an available core on your machine.

### 1. Build the earlier version in a temporary directory

```sh
old=$(mktemp -d)
git archive ac883a3 | tar -x -C "$old"
cmake -S "$old" -B "$old/build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-ffp-contract=off
cmake --build "$old/build" --parallel
```

### 2. Build and test the current version

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### 3. Compare the two builds

Use the same shell so that `$old` still points to the earlier build.

```sh
taskset -c 3 python3 benchmarks/compare.py "$old/build" build --repeats 20
```

The [comparison script](compare.py) prints CSV rows for total, build, and
sampling time. It generates the synthetic inputs automatically. The separate
experiment that renumbered points is outside the scope of this script.
