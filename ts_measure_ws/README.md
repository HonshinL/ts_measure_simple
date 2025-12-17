# ts_measure_new

精简后的独立测量项目，将源文件按 `src/` 与 `include/` 分离，保留必要依赖以便独立构建与运行。

## 目录
```
ts_measure_new/
├── CMakeLists.txt
├── configs/                  # 运行配置
├── include/                  # 头文件
│   ├── cmn/                  # 公共工具/网络/序列化
│   ├── config/               # 配置管理
│   ├── pcie1840/             # 采集与预处理接口
│   ├── CppDeploy/common      # 日志与工具
│   └── CppDeploy/InferServer # 推理上下文（占位）
├── src/                      # 源代码
│   ├── cmn/
│   ├── config/
│   ├── pcie1840/
│   ├── CppDeploy/common
│   ├── CppDeploy/InferServer
│   └── ts_measure.cpp
└── configs/config_ts_measure.yaml
```

## 构建
```bash
cd ts_measure_new
mkdir -p build && cd build
cmake ..
make -j
```

## 运行
```bash
cp ../configs/config_ts_measure.yaml .
sudo ./ts_measure
```

> 需要预先安装：OpenCV、CUDA、cuDNN、TensorRT、yaml-cpp、matplot++、PCIe1840 SDK，并根据实际路径调整环境变量或 `CMakeLists.txt`。

