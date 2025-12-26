# Physically Based Ray Tracer

A physically-based ray tracer implemented in C++ that supports advanced rendering techniques including path tracing, next event estimation (NEE), glossy materials, and texture mapping.

##  Project Overview

This project implements a complete physically-based renderer from scratch, building upon a basic ray tracing framework. The renderer supports multiple advanced techniques for realistic image synthesis and is optimized for performance and visual quality.

##  Key Features

### Core Rendering Techniques
- **Path Tracing**: Monte Carlo integration for global illumination
- **Next Event Estimation (NEE)**: Direct lighting optimization to reduce variance
- **Russian Roulette**: Adaptive path termination for efficiency
- **Multiple Importance Sampling**: Balanced sampling strategies

### Material System
- **Diffuse Materials**: Lambertian reflection with cosine-weighted sampling
- **Specular Materials**: Perfect mirror reflection
- **Glossy Materials**: Microfacet-based reflection with custom roughness control
- **Dielectric Materials**: Glass-like refraction with Fresnel effects
- **Texture Mapping**: Support for diffuse and normal mapping

### Advanced Features
- **Anti-aliasing**: 4x supersampling per pixel
- **Area Light Sources**: Realistic lighting with soft shadows
- **Texture Support**: BMP/TGA/PPM image formats
- **Multithreading**: OpenMP parallel rendering
- **Spectral Rendering**: Wavelength-based color representation (prepared for dispersion)

##  Technical Architecture

```
├── Core Components
│   ├── Ray Tracing Pipeline
│   ├── Material System
│   ├── Lighting Model
│   └── Scene Management
├── Advanced Features
│   ├── Path Tracing Integration
│   ├── Direct Lighting (NEE)
│   ├── Glossy Reflection
│   └── Texture Mapping
└── Optimization
    ├── Russian Roulette
    ├── Importance Sampling
    └── Parallel Processing
```

##  Technical Implementation

### Path Tracing Algorithm
- Recursive ray tracing with depth control
- Physically-based BRDF evaluation
- Monte Carlo integration for indirect lighting

### Next Event Estimation (NEE)
- Direct lighting contribution calculation
- Shadow ray testing for visibility
- PDF-based importance sampling

### Glossy Material Rendering
- Custom microfacet distribution
- Adaptive sampling cone based on roughness
- Energy conservation principles

##  Performance & Quality

- **Rendering Quality**: Physically accurate lighting and materials
- **Performance**: Multi-threaded rendering with OpenMP
- **Memory Efficient**: Optimized data structures and algorithms
- **Extensible**: Modular design for adding new features

##  Build & Usage

### Prerequisites
- C++11 compatible compiler
- CMake 2.8+
- OpenMP support

### Building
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

##  Results & Screenshots

### Rendering Examples
- **Depth of Field**: Realistic camera effects
- **Global Illumination**: Indirect lighting and color bleeding
- **Material Variety**: Multiple BRDF types in single scene
- **Texture Mapping**: Detailed surface appearance

### Performance Metrics
- Average render time: ~2-5 minutes per frame (depending on complexity)
- Quality: 200 samples per pixel with 4x anti-aliasing
- Memory usage: Efficient scene representation


##  References & Resources

- Physically Based Rendering by Matt Pharr and Greg Humphreys
- SmallPT by Kevin Beason (inspiration for path tracing core)
- Computer Graphics: Principles and Practice by Foley et al.


