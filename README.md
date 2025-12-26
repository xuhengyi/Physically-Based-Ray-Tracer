# Physically Based Ray Tracer

A physically-based ray tracer implemented in **C++**, supporting advanced rendering techniques such as **path tracing**, **next event estimation (NEE)**, **glossy materials**, and **texture mapping**.

## Project Overview
This project implements a complete physically-based renderer with a modular architecture, focusing on realistic light transport simulation and efficient Monte Carlo integration. The system is designed for extensibility, performance, and visual accuracy.

## Key Features

### Core Rendering
- **Path Tracing**: Monte Carlo global illumination
- **Next Event Estimation (NEE)**: Variance reduction for direct lighting
- **Russian Roulette**: Adaptive path termination
- **Multiple Importance Sampling**: Balanced sampling strategies

### Material System
- **Diffuse**: Lambertian reflection
- **Specular**: Perfect mirror reflection
- **Glossy**: Microfacet-based reflection with roughness control
- **Dielectric**: Refraction with Fresnel effects
- **Texture Mapping**: Diffuse and normal maps

### Advanced Capabilities
- **Anti-aliasing**: 4× supersampling
- **Area Lights**: Soft shadows and realistic illumination
- **Multithreading**: OpenMP-based parallel rendering
- **Spectral Rendering (Extensible)**: Wavelength-based color representation

## System Architecture
- Ray tracing pipeline with recursive path evaluation  
- Physically-based BRDF and PDF computation  
- Modular scene, material, and lighting components  
- Performance-oriented sampling and parallel execution  

## Performance & Quality
- Physically accurate lighting and material appearance  
- Multi-threaded rendering for improved performance  
- Efficient memory usage and clean data structures  

## Build & Usage

### Prerequisites
- C++11 compatible compiler  
- CMake 2.8+  
- OpenMP support  

### Build
```bash
mkdir build
cd build
cmake ..
make
```
### Running Examples
```bash
# Basic scene with depth-of-field
./PA1 testcases/depth.txt output/depth.bmp 200 1

# Complex scene with NEE optimization
./PA1 testcases/final.txt output/final.bmp 200 1

# Bump mapping demonstration
./PA1 testcases/scene_bumpMap.txt output/bumpMap.bmp 200 1

# Normal mapping showcase
./PA1 testcases/normalMap.txt output/normalMap.bmp 200 1
```
##  References & Resources

- SmallPT by Kevin Beason (inspiration for path tracing core)

##  References & Resources

- This project is based on a course framework and has been significantly extended and redesigned.


