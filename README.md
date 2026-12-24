# QuickFPS on CPU

![Repository visits](https://komarev.com/ghpvc/?username=hanm2019bfpsCPU)

QuickFPS accelerates farthest point sampling (FPS) on large 3D point clouds.
It groups points into spatial buckets so it can skip or defer distance updates
while selecting the same points, in the same order, as a full CPU scan.

On the [bundled point cloud](data/000000.txt), `kdline` selected 4,096 of
49,497 points in **17.43 ms** on one CPU core, including tree construction.
See the [benchmark results](benchmarks/README.md) for the hardware, settings,
and comparison with earlier code.

## Quick start

Use CMake 3.19 or later and a C++11 compiler. From the repository root, build
the programs and run `kdline` with a tree height of 6 and a sample count of 4,096.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
./build/kdline 6 4096 data/000000.txt
```

Look for `65363420` in the `Check` field. Timings vary by machine.

## Choose a sampler

| Program | How it works | Example |
| --- | --- | --- |
| `kdline` | Groups points into buckets at a configurable tree height. | `./build/kdline 6 4096 data/000000.txt` |
| `kdtree` | Splits the tree until each leaf holds one point. | `./build/kdtree 4096 data/000000.txt` |
| `baseline` | Scans every point each round. This is the CPU reference. | `./build/baseline 4096 data/000000.txt` |

All three programs take a positive sample count followed by the input path.
For `kdline`, pass the tree height first. Increasing the height splits the
cloud into smaller buckets. This can reduce point updates at the cost of
checking more buckets per round. Height 6 was the fastest setting we tested
on the bundled cloud.

### Input and output

Use a nonempty text file with three whitespace-separated coordinates per
point and no header. The first three rows of the bundled cloud look like this.

```text
52.898 0.023 1.998
53.751 0.193 2.027
53.803 0.362 2.029
```

The command-line programs print a performance report. They keep the sampled
points in memory and do not write a point cloud to disk.

- **`RunTime`** measures CPU time for initialization and sampling, including tree construction where applicable. It excludes file input.
- **`Build`** is the portion of `RunTime` spent constructing the tree.
- **`Check`** sums the selected input indices. Swapping two indices leaves the sum unchanged. Use the [regression test](#verify-the-sampling-order) to check the full sequence.

## How bucket pruning works

FPS starts at input index 0. For each point, it tracks the squared distance
to the nearest sample. The point with the largest distance becomes the next
sample. As the sample set grows, these distances can only stay the same or
decrease.

QuickFPS uses a k-d tree to partition the cloud. For each bucket, it tracks a
bounding box and the point with the largest nearest squared distance. Two
observations reduce the work needed after each selection.

- **Skip an update.** If the squared distance from the new sample to the
  bounding box is at least the bucket's maximum, every distance in the
  bucket stays the same.
- **Defer an update.** If the bucket's farthest point keeps its distance,
  no other point can overtake it. The sampler can queue the update until
  it needs to find a new farthest point in that bucket.

## CPU sampling order

In [`ac883a3`](https://github.com/hanm2019/bucket-based_farthest-point-sampling_CPU/commit/ac883a37a1696c1a996e6dc1f4285a487330a9b3),
bucket traversal order could decide ties, and the programs used different
finite limits for the initial distance. Since `ef6ddbd`, both tree samplers
match the full sequence of original indices selected by the CPU `baseline`.

- All three programs initialize squared distances to positive infinity.
- Equal distances favor the smallest original input index, even after
  partitioning. If every distance is zero, the sampler selects index 0 again.
- Point distances and bounding-box lower bounds use the same FP32 evaluation
  order. Use finite coordinates whose squared distances fit in FP32 and keep
  floating-point reassociation disabled.

On the bundled cloud, these changes added **less than 2% overhead** across
all tested `kdline` and `kdtree` configurations at 4,096 and 16,384 samples.
The largest increase in median total CPU time was 0.85%. Frequent ties can
cost more, as the [integer grid experiment](benchmarks/README.md#frequent-ties)
shows.

### Verify the sampling order

```sh
ctest --test-dir build -C Release --output-on-failure
```

The [regression test](tests/ordered_exact.cpp) compares each selected index
and its coordinates with an independent full scan. It covers the bundled
cloud, equal distances, duplicate points, and large coordinates.

## Acknowledgments

We thank the authors of the following papers for highlighting how
initialization and tie handling affect the order of FPS selections.

- [ResidentFPS](https://arxiv.org/abs/2612.32550) by Mingfan Zhao, Jisheng Zhang, Wendong Mao, and Zhongfeng Wang
- [CertSkip-FPS](https://arxiv.org/abs/2612.26257) by Mingfan Zhao, Wendong Mao, and Zhongfeng Wang

Their work prompted us to revisit tie handling in this implementation and
test the entire sequence of sampled indices.

## Citation

If you use this implementation in your research, please cite the relevant
papers.

```bibtex
@article{han2023quickfps,
  title     = {{QuickFPS}: Architecture and Algorithm Co-Design for Farthest Point Sampling in Large-Scale Point Clouds},
  author    = {Han, Meng and Wang, Liang and Xiao, Limin and Zhang, Hao and Zhang, Chenhao and Xu, Xiangrong and Zhu, Jianfeng},
  journal   = {IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems},
  year      = {2023},
  publisher = {IEEE}
}

@inproceedings{han2023fusefps,
  title        = {{FuseFPS}: Accelerating Farthest Point Sampling with Fusing {KD}-tree Construction for Point Clouds},
  author       = {Han, Meng and Wang, Liang and Xiao, Limin and Zhang, Hao and Zhang, Chenhao and Xie, Xilong and Zheng, Shuai and Dong, Jin},
  booktitle    = {2024 29th Asia and South Pacific Design Automation Conference (ASP-DAC)},
  year         = {2024},
  organization = {IEEE}
}
```

## Related work

- [QuickFPS paper](https://ieeexplore.ieee.org/abstract/document/10122654) on the algorithm and accelerator architecture
- [QuickFPS on GPU](https://github.com/hanm2019/bucket-based_farthest-point-sampling_GPU) for the CUDA implementation
- [fpsample](https://github.com/leonardodalinky/fpsample) for another single-threaded CPU implementation

## License

This project uses the [Apache License 2.0](LICENSE).
