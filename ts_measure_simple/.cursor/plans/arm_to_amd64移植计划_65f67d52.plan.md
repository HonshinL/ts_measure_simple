---
name: ARM to AMD64移植计划
overview: 将代码从ARM/Orin架构移植到AMD64架构，主要修改CMakeLists.txt中的平台检测、CUDA架构设置、库路径配置和库名称。
todos:
  - id: modify-platform-detection
    content: 修改CMakeLists.txt中的平台检测逻辑，添加AMD64平台识别
    status: pending
  - id: update-cuda-arch
    content: 更新CUDA架构设置，从sm_87改为适合AMD64 GPU的架构（如native或具体sm版本）
    status: pending
  - id: fix-library-paths
    content: 修正OpenCV、CUDA、TensorRT的include和link路径配置，确保AMD64平台使用正确路径
    status: pending
    dependencies:
      - modify-platform-detection
  - id: update-pcie1840-path
    content: 更新PCIE1840库路径，从jetson-aarch64版本改为AMD64版本
    status: pending
  - id: update-tensorrt-libs
    content: 确保AMD64平台使用正确的TensorRT库名称（带版本后缀）
    status: pending
    dependencies:
      - modify-platform-detection
  - id: update-comments
    content: 更新代码中与架构相关的注释（如字节序说明）
    status: pending
---

# ARM/Orin 到 AMD64 架构移植计划

## 概述

该代码库当前针对NVIDIA Jetson Orin (ARM aarch64)平台配置，需要修改CMake构建配置和相关路径以支持AMD64 (x86_64)平台。

## 需要修改的文件

### 1. [src/ddc_driver/src/CMakeLists.txt](src/ddc_driver/src/CMakeLists.txt)

#### 1.1 平台检测逻辑 (第38-48行)

**当前代码：**

```cmake
if(OS_MARK STREQUAL "tegra" AND CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "aarch64")
    set (PLATFORM "ORIN")
else()
    set (PLATFORM "OTHER")
endif ()
```

**修改方案：**

- 添加AMD64平台检测，使用 `CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64"` 或 `CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|x86_64"`
- 将平台类型扩展为：`ORIN`、`AMD64`、`OTHER`

#### 1.2 OpenCV路径配置 (第59-65行)

**当前代码：**

- ORIN: `/usr/include/opencv4`
- OTHER: `${OPENCV_ROOT_PATH}/include` 和 `${OPENCV_ROOT_PATH}/x64/vc16/lib`

**修改方案：**

- AMD64平台应使用 `OTHER` 分支的路径配置，但需要确认库路径（可能是 `lib` 而不是 `x64/vc16/lib`）

#### 1.3 CUDA路径配置 (第78-84行)

**当前代码：**

- ORIN: `/usr/local/cuda/include` 和 `/usr/local/cuda/lib64`
- OTHER: `${CUDA_ROOT_PATH}/include` 和 `${CUDA_ROOT_PATH}/lib/x64`

**修改方案：**

- AMD64应使用 `OTHER` 分支，但链接目录可能需要改为 `${CUDA_ROOT_PATH}/lib/x64` 或 `${CUDA_ROOT_PATH}/lib`（取决于CUDA安装）

#### 1.4 TensorRT库名称 (第136-142行)

**当前代码：**

- ORIN: `nvinfer nvinfer_plugin nvonnxparser`
- OTHER: `nvinfer_10 nvinfer_plugin_10 nvonnxparser_10`

**修改方案：**

- AMD64应使用 `OTHER` 分支的TensorRT库名称（带版本后缀）

#### 1.5 PCIE1840库路径 (第122行)

**当前代码：**

```cmake
set (PCIE1840_ROOT_PATH /home/cc/work/pcie1840-jetson-aarch64/)
```

**修改方案：**

- 需要修改为AMD64版本的PCIE1840库路径，例如：`/home/cc/work/pcie1840-x86_64/` 或通过环境变量配置

#### 1.6 CUDA架构设置 (第271行)

**当前代码：**

```cmake
CUDA_ARCHITECTURES 87
```

**修改方案：**

- `sm_87` 是Orin的CUDA架构
- AMD64平台需要根据实际GPU型号设置：
  - RTX 30系列: `sm_86`
  - RTX 40系列: `sm_89`
  - A100: `sm_80`
  - 或使用 `native` 让CMake自动检测
- 建议：`CUDA_ARCHITECTURES native` 或根据目标GPU设置具体值

### 2. [src/ddc_driver/src/ts_measure.cpp](src/ddc_driver/src/ts_measure.cpp)

#### 2.1 字节序注释 (第27行)

**当前代码：**

```cpp
#define LOCAL_IS_BIG_ENDIAN 0 //因为本地是aarch64的，是小端
```

**修改方案：**

- AMD64也是小端架构，值不需要改变
- 建议更新注释为：`// AMD64和aarch64都是小端架构`

## 实施步骤

1. **修改CMakeLists.txt平台检测**

   - 添加AMD64平台识别
   - 为AMD64平台配置正确的路径和库

2. **更新CUDA架构设置**

   - 根据目标AMD64 GPU型号设置正确的CUDA架构
   - 或使用 `native` 自动检测

3. **配置PCIE1840库路径**

   - 确认AMD64版本的PCIE1840库路径
   - 更新或通过环境变量配置

4. **验证库路径**

   - 确认OpenCV、CUDA、TensorRT在AMD64系统上的安装路径
   - 调整相应的include和link路径

5. **更新注释**

   - 更新代码中与架构相关的注释

## 注意事项

1. **CUDA架构兼容性**：不同GPU需要不同的sm版本，可能需要支持多架构编译
2. **库版本兼容性**：确保AMD64系统上的TensorRT、CUDA版本与代码兼容
3. **PCIE1840库**：需要确保有AMD64版本的PCIE1840驱动库
4. **测试验证**：移植后需要在AMD64平台上进行完整测试

## 可选优化

- 使用CMake的 `find_package` 自动查找库路径，而不是硬编码
- 通过环境变量或CMake变量统一管理平台特定路径
- 添加CMake选项让用户选择目标平台