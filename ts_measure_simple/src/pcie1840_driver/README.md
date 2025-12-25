# PCIe 1840/1840L 数据采集卡驱动程序
提供基于ROS2的接口，用于控制PCIe 1840/1840L数据采集卡，支持实时数据流处理、预处理和数据存储功能。

## 功能特性

- **PCIe 1840设备控制**：实现对PCIe 1840数据采集卡的完整控制
- **多模式预处理**：支持Simple、Parted和Dual三种预处理模式
- **实时数据流处理**：基于无锁循环队列的高效数据流处理
- **触发模式支持**：支持外部触发和软件触发
- **CUDA加速**：可选的CUDA加速数据处理
- **UDP数据上报**：支持测量结果的UDP实时上报
- **配置管理**：基于YAML的灵活配置系统
- **数据可视化**：支持结果绘图和保存

## 项目结构

```
1840_dac_driver/
├── CMakeLists.txt        # CMake构建配置
├── package.xml           # ROS2包依赖信息
└── src/
    └── ts_measure.cpp    # 主程序入口
```

## 配置

配置文件位于`configs/`目录下，主要配置文件为`config_ts_measure.yaml`，包含以下主要配置项：

- **系统配置**：日志级别等
- **采集配置**：通道数、采样率、触发设置等
- **预处理配置**：预处理类型、缓冲区大小等
- **持久化配置**：数据存储路径、缓存设置等
- **推理配置**：模型路径、推理参数等

## 安装和编译

### 前提条件

- ROS2 (Humble版本)
- OpenCV 4.x
- CUDA Toolkit 11.x或更高版本
- CMake 3.8或更高版本
- C++11兼容编译器

### 编译步骤

```bash
# 构建包
colcon build --packages-select 1840_dac_driver

# 激活环境
source install/setup.bash
```
### 运行驱动程序

```bash
ros2 run 1840_dac_driver ts_measure
```

## 主要组件说明

### CStreamingAI

流处理的核心类，负责：
- 设备初始化和控制
- 数据采集和缓存管理
- 回调函数注册
- 触发设置

### CPreprocessing

数据预处理基类，有三种实现：
- **CPreprocessing_simple**：简单预处理
- **CPreprocessing_parted**：分块预处理
- **CPreprocessing_dual**：双缓冲预处理

### CConfigManager

配置管理类，负责：
- 加载和解析YAML配置文件
- 提供全局配置访问接口
- 配置参数验证

### LockFreeCircularQueue

无锁循环队列实现，用于高效的线程间数据传递，避免锁竞争。

        