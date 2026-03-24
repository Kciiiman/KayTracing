# KayTracer

基于 Vulkan Ray Tracing 扩展的实时路径追踪渲染器，使用 C++20 编写。

## 功能特性

### 渲染
- **硬件加速光线追踪** — 基于 Vulkan `VK_KHR_ray_tracing_pipeline` 扩展
- **渐进式累积渲染** — 逐帧累积采样，持续收敛至无噪点画面
- **光栅化回退** — 支持切换为传统光栅化渲染模式（但是目前没有加pbr，主要还是以光追为主）
- **Next Event Estimation (NEE)** — 直接光照的显式光源采样
- **Multiple Importance Sampling (MIS)** — 结合 BSDF 采样与光源采样，降低方差

### 材质系统 (PBR)
- Lambertian 漫反射
- Metallic 金属反射（可调粗糙度）
- Dielectric 电介质（折射/透射）
- Isotropic 各向同性散射
- Diffuse Light 自发光

### 场景
| 场景 | 描述 |
|------|------|
| Cube And Spheres | 基础几何体测试场景 |
| Ray Tracing In One Weekend | 经典 RTOW 随机球体场景 |
| Planets In One Weekend | 程序化球体变体 |
| Lucy In One Weekend | Stanford Lucy 模型 + RTOW 场景 |
| Cornell Box | 经典 Cornell Box |
| Cornell Box Lucy | Cornell Box + Lucy 模型 |
| Test Scene | 开发测试场景 |

### 调试 / AOV 视图
- 法线可视化
- 反照率可视化
- 粗糙度 / 金属度 / 透射率
- IOR 可视化
- 材质模型 ID
- **Shader Clock 热力图** — 可视化每像素 GPU 耗时

### 交互
- 实时相机控制（平移、旋转、缩放）
- 可调景深（光圈大小、焦距）
- ImGui 界面实时调整渲染参数

## 可视化

### Cornell Box
![Cornell Box](./pics/CornellBox.png "Cornell Box")


## 技术架构

```
Application
  └── RayTracingRenderer (Vulkan RT Pipeline)
        └── BaseRenderer (Vulkan 基础设施)
              ├── Instance / Device / SwapChain
              ├── CommandBuffers / DescriptorSets
              ├── BLAS / TLAS 加速结构
              ├── Shader Binding Table
              └── Graphics Pipeline (光栅化回退)
```

### Shader 管线

| 文件 | 阶段 | 说明 |
|------|------|------|
| `RayTracing.rgen` | Ray Generation | 主光线生成、路径追踪循环、累积 |
| `RayTracing.rchit` | Closest Hit | 三角形几何命中处理 |
| `RayTracing.Procedural.rchit` | Closest Hit | 程序化几何命中处理 |
| `RayTracing.Procedural.rint` | Intersection | 程序化几何（球体）求交 |
| `RayTracing.rmiss` | Miss | 天空盒 / 环境光 |
| `RayTracing.Shadow.rmiss` | Miss (Shadow) | 阴影光线 miss |
| `RayTracing.Shadow.rahit` | Any Hit (Shadow) | 阴影光线 any-hit |
| `Graphics.vert` / `Graphics.frag` | Rasterization | 光栅化回退管线 |

## 依赖项

| 库 | 用途 |
|----|------|
| [Vulkan SDK](https://vulkan.lunarg.com/) | 图形 API + glslangValidator |
| [GLFW](https://www.glfw.org/) | 窗口管理与输入 |
| [GLM](https://github.com/g-truc/glm) | 数学库 |
| [Dear ImGui](https://github.com/ocornut/imgui) | 即时模式 GUI |
| [stb_image](https://github.com/nothings/stb) | 图像加载 |
| [tinyobjloader](https://github.com/tinyobjloader/tinyobjloader) | OBJ 模型加载 |
| [tinygltf](https://github.com/syoyo/tinygltf) | glTF 支持 |
| [cxxopts](https://github.com/jarro2783/cxxopts) | 命令行参数解析 |

## 构建

### 环境要求

- CMake ≥ 3.10
- C++20 编译器（MSVC 17 / GCC 10+ / Clang 12+）
- Vulkan SDK（含 glslangValidator）
- 支持 `VK_KHR_ray_tracing_pipeline` 的 GPU 与驱动

### Windows（Visual Studio 2022）

```bash
# 1. 安装 vcpkg 并拉取依赖
vcpkg_windows.bat

# 2. 生成 VS 解决方案并编译
build_windows.bat

# 3. 运行
runExe_windows.bat
```

增量编译可使用：
```bash
rebuild_windows.bat
```

## 命令行参数

| 参数 | 默认值 | 说明 |
|------|--------|------|
| `--samples` | 1 | 每帧每像素采样数 |
| `--bounces` | 16 | 光线最大弹射次数 |
| `--max-samples` | 65536 | 累积采样上限 |
| `--scene` | 1 | 初始场景索引 |
| `--width` | 1280 | 窗口宽度 |
| `--height` | 720 | 窗口高度 |
| `--present-mode` | 2 | Vulkan 呈现模式 |
| `--fullscreen` | false | 全屏模式 |
| `--visible-devices` | — | 可见 GPU 设备 ID 列表 |

## 项目结构

```
KayTracing/
├── assets/
│   ├── fonts/              # UI 字体
│   ├── models/             # OBJ 模型文件
│   ├── shaders/            # GLSL 着色器源码
│   └── textures/           # 纹理贴图
├── src/
│   ├── Core/               # 场景、模型、材质、纹理
│   ├── Utilities/          # stb_image, tinyobjloader 封装
│   ├── Vulkan/             # Vulkan API RAII 封装
│   │   └── RayTracing/     # RT 管线、加速结构、SBT
│   ├── Application.cpp/hpp # 应用主循环
│   ├── SceneList.cpp/hpp   # 场景定义
│   ├── UserInterface.cpp   # ImGui 界面
│   └── main.cpp            # 入口点
└── build/                  # 构建输出
```

