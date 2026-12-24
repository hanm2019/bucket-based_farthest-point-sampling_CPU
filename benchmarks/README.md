# CPU sampling order and timing

On the bundled cloud, choosing the smallest original ID on ties kept the
median total time of `kdline` within 1% of commit `ac883a3` at 4,096 samples
for heights 5 through 9. The integer grid was sensitive to the tie rule.
At height 7, 4,083 of its 4,096 output positions changed and total time
increased by 17.69%.

## Measurements

Linux x86-64, virtual Intel Xeon Ice Lake, GCC 13.3, Release builds with
`-O3 -ffp-contract=off`, one pinned CPU. Each version ran twice for warmup
and 20 times for measurement, alternating which version ran first in each
pair. Times are medians in milliseconds. The change is the ratio of medians
minus one. Small changes can fall within run-to-run variation.

The programs use process CPU time. Total includes tree construction,
initialization and sampling, excluding file input and output. Sampling
subtracts the build time on each run. These are net changes across the
implementation, including storage and loop changes. The dense baseline
already scans in ID order and needs no additional tie comparison.

| Input | Command | Samples | Old total | New total | Change | Old sampling | New sampling |
|---|---|---:|---:|---:|---:|---:|---:|
| Cloud | kdline 5 | 4096 | 21.483 | 21.358 | -0.58% | 20.030 | 19.908 |
| Cloud | kdline 6 | 4096 | 17.593 | 17.430 | -0.92% | 15.828 | 15.693 |
| Cloud | kdline 7 | 4096 | 19.099 | 19.030 | -0.36% | 17.017 | 16.948 |
| Cloud | kdline 8 | 4096 | 28.183 | 28.123 | -0.21% | 25.719 | 25.661 |
| Cloud | kdline 9 | 4096 | 50.199 | 50.312 | +0.23% | 47.328 | 47.438 |
| Cloud | kdtree | 4096 | 60.658 | 61.172 | +0.85% | 43.255 | 43.844 |
| Cloud | baseline | 4096 | 476.310 | 422.497 | -11.30% | 476.310 | 422.497 |
| Cloud | kdline 6 | 16384 | 63.699 | 62.949 | -1.18% | 61.945 | 61.194 |
| Cloud | kdline 7 | 16384 | 67.088 | 66.770 | -0.47% | 64.981 | 64.654 |
| Cloud | kdtree | 16384 | 99.926 | 99.228 | -0.70% | 83.047 | 82.683 |
| Cloud | baseline | 16384 | 1900.735 | 1676.780 | -11.78% | 1900.735 | 1676.780 |
| Uniform | kdline 7 | 4096 | 34.193 | 33.239 | -2.79% | 29.989 | 29.053 |
| Grid | kdline 7 | 4096 | 22.401 | 26.363 | +17.69% | 20.378 | 24.404 |

Cloud is `data/000000.txt` with 49,497 points. Uniform uses the same size,
independent coordinates in [0, 1) and Python seed 42. Grid enumerates
64 × 64 × 12 integer coordinates with x varying fastest.

For a separate diagnostic at height 7, we temporarily assigned IDs in
partition order after building the tree. Mapping results back to original
IDs confirmed the same 4,096 selections as the old version. With this
fixed sequence, median sampling time changed by -0.17% on Cloud and
+14.36% on Grid. This control changes the distribution of ID comparisons
as well as the selected sequence, so it only estimates the cost of ties.

## Reproduce the table

Run from the repository root on Linux. Replace CPU 3 with an available core.

```sh
old=$(mktemp -d)
git archive ac883a3 | tar -x -C "$old"
cmake -S "$old" -B "$old/build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-ffp-contract=off
cmake --build "$old/build" --parallel
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
taskset -c 3 python3 benchmarks/compare.py "$old/build" build --repeats 20
```
