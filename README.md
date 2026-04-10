# 路径追踪渲染器

一个基于 C++ 实现的离线路径追踪渲染器。项目支持 Monte Carlo Path Tracing、面光源的 Next Event Estimation、景深、运动模糊、纹理贴图，以及针对 TriangleMesh 的 BVH 加速。

## 功能特性

- Monte Carlo 路径追踪
- 面光源直接光采样（NEE）
- Russian Roulette 路径终止
- 景深相机
- 基于 per-ray shutter time 的运动模糊
- 漫反射、镜面反射、介质折射与近似 glossy 材质
- 平面纹理贴图、凹凸贴图、法线贴图
- OBJ 三角网格加载
- TriangleMesh 的三角形级 AABB + BVH 加速
- 基于 OpenMP 的并行渲染

## 基准测试

仓库内置了一个网格加速基准场景 [`testcases/bvh_benchmark.txt`](testcases/bvh_benchmark.txt)。

本地测试参数：

- 分辨率：`320 x 240`
- 采样数：`1 spp`
- NEE：开启

测试结果：

| 模式 | 渲染时间 |
|------|----------|
| BVH 开启 | `1.549s` |
| BVH 关闭 | `150.708s` |

加速比：**97.29x**

运行基准测试：

```bash
bash benchmark_bvh.sh
```

## 渲染结果

仓库中的结果图和基准日志统一放在 [`result/`](result/) 目录下，可直接查看：

- [`result/showcase.bmp`](result/showcase.bmp)：当前展示图
- [`result/final.bmp`](result/final.bmp)：综合材质与运动模糊场景
- [`result/depth.bmp`](result/depth.bmp)：景深效果
- [`result/bumpMap.bmp`](result/bumpMap.bmp)：凹凸贴图结果
- [`result/normalMap.bmp`](result/normalMap.bmp)：法线贴图结果
- [`result/NEE_compare/`](result/NEE_compare/)：NEE 开关与采样数对比图
- [`result/benchmarks/summary.txt`](result/benchmarks/summary.txt)：BVH 基准摘要
- [`result/benchmarks/bvh_on.log`](result/benchmarks/bvh_on.log)：BVH 开启日志
- [`result/benchmarks/bvh_off.log`](result/benchmarks/bvh_off.log)：BVH 关闭日志

## 构建

环境要求：

- CMake 3.10+
- 支持 C++11 的编译器
- 支持 OpenMP 的工具链

构建方式：

```bash
cmake -B build
cmake --build build -j
```

## 使用方法

渲染单个场景：

```bash
./build/PA1 <scene.txt> <output.bmp> <samples> <use_nee: 0|1>
```

示例：

```bash
./build/PA1 testcases/final.txt output/final.bmp 200 1
./build/PA1 testcases/showcase.txt output/showcase.bmp 32 1
```

运行默认示例场景：

```bash
bash run_all.sh
```

渲染展示场景：

```bash
bash render_showcase.sh
```

## 场景说明

- [`testcases/depth.txt`](testcases/depth.txt)：景深效果
- [`testcases/final.txt`](testcases/final.txt)：综合材质、运动模糊与贴图场景
- [`testcases/scene_bumpMap.txt`](testcases/scene_bumpMap.txt)：凹凸贴图场景
- [`testcases/normalMap.txt`](testcases/normalMap.txt)：法线贴图场景
- [`testcases/bvh_benchmark.txt`](testcases/bvh_benchmark.txt)：TriangleMesh 加速基准场景
- [`testcases/showcase.txt`](testcases/showcase.txt)：展示场景

## 仓库结构

```text
.
├── CMakeLists.txt
├── benchmark_bvh.sh
├── render_showcase.sh
├── run_all.sh
├── include/
├── src/
├── mesh/
├── result/
├── testcases/
└── deps/
```

## 许可证

本仓库按 **GPL-2.0-or-later** 分发。

- 许可证正文见 [`LICENSE`](LICENSE)
- 第三方说明见 [`NOTICE`](NOTICE)
