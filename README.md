# Bucket-based Farthest point sampling for largest-scaled point clouds 

![](https://komarev.com/ghpvc/?username=hanm2019bfpsCPU)

we use an approximate KD-Tree to divide the point clouds into multi-buckets and use two geometry inequality to reduce the distance computation times and the data which need to load from memory

we achieve  `42ms` on CPU for 50k points (generate 4K sample points )

we present the CPU implementation and [GPU implementation](https://github.com/hanm2019/FPS_GPU) of bucket-based farthest point sampling.

# Importance
There is a [better repo](https://github.com/leonardodalinky/fpsample) for implementing bucket-based_farthest point sampling on the single-thread CPU. 

# BUILD

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

```

 then, three executable files are generated:

* baseline: the conventional implementation of  FPS, used for performance baseline.

* kdline: bucket-based farthest point sampling, each bucket contains multiple points.  **high performance** 

*  kdtree: bucket-based farthest point sampling, each bucket contains one point. 

  

# USAGE

```
./baseline  num_sample_point filename
./kdtree num_sample_point filename
./kdline tree_high num_sample_point filename
```

# CPU sampling order

In [`ac883a3`](https://github.com/hanm2019/bucket-based_farthest-point-sampling_CPU/commit/ac883a37a1696c1a996e6dc1f4285a487330a9b3),
bucket traversal order could decide ties, and the CPU programs used different
finite distance limits. Since `ef6ddbd`, all three programs initialize distances
to positive infinity and break ties by the smallest original input index.
Point distances and bounding-box lower bounds use the same FP32 evaluation
order. These changes let `kdline` and `kdtree` reproduce the full index sequence
of the CPU `baseline` while retaining bucket pruning and deferred updates.

On the bundled 49,497-point cloud, these changes added **less than 2% overhead**
across all tested `kdline` and `kdtree` configurations at 4,096 and 16,384 samples.
The largest increase in median total CPU time over `ac883a3` was 0.85%.
Inputs with frequent ties can incur higher overhead, as shown in the
[CPU benchmarks](benchmarks/README.md).

All three programs start at input index 0. If every distance is zero, the
tie rule selects index 0 again. Use finite coordinates with representable
squared distances and keep floating-point reassociation disabled.

The printed `Check` is an index sum and cannot detect swaps. Run
`ctest --test-dir build --output-on-failure` to compare full ordered outputs
against a dense scan on the example cloud, ties, duplicates and large coordinates.

## Acknowledgments

We thank Mingfan Zhao, Jisheng Zhang, Wendong Mao, and Zhongfeng Wang for
[ResidentFPS](https://arxiv.org/abs/2612.32550), and Mingfan Zhao, Wendong Mao,
and Zhongfeng Wang for [CertSkip-FPS](https://arxiv.org/abs/2612.26257).
Their work on ordered FPS prompted us to revisit how this CPU implementation
handles ties and to test the full sequence of sampled indices.

# Cite

Please kindly consider citing this repo in your publications if it helps your research.

```
@article{han2023quickfps,
  title={QuickFPS: Architecture and Algorithm Co-Design for Farthest Point Sampling in Large-Scale Point Clouds},
  author={Han, Meng and Wang, Liang and Xiao, Limin and Zhang, Hao and Zhang, Chenhao and Xu, Xiangrong and Zhu, Jianfeng},
  journal={IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems},
  year={2023},
  publisher={IEEE}
}

@inproceedings{han2023fusefps,
  title={FuseFPS: Accelerating Farthest Point Sampling with Fusing KD-tree Construction for Point Clouds},
  author={Han, Meng and Wang, Liang and Xiao, Limin and Zhang, Hao and Zhang, Chenhao and Xie, Xilong and Zheng, Shuai and Dong, Jin},
  booktitle={2024 29th Asia and South Pacific Design Automation Conference (ASP-DAC)},
  year={2024},
  organization={IEEE}
}
```

# Resources
1. [the GPU implementation of FPS](https://github.com/hanm2019/FPS_GPU)
2. the reference paper: [QuickFPS: Architecture and Algorithm Co-Design for Farthest Point Sampling in Large-Scale Point Clouds](https://ieeexplore.ieee.org/abstract/document/10122654)
