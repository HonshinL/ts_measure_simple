# CMakeLists for ts_measure_new
cmake_minimum_required(VERSION 3.16)

project(ts_measure LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CUDA_STANDARD 17)

# Platform detection (ORIN vs OTHER)
string(REGEX MATCH "[a-zA-Z]+$" OS_MARK "${CMAKE_SYSTEM_VERSION}")
if(OS_MARK STREQUAL "tegra" AND CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "aarch64")
    set(PLATFORM "ORIN")
else()
    set(PLATFORM "OTHER")
endif()

# External dependency roots (override via env)
set(OPENCV_ROOT_PATH $ENV{OPENCV_HOME})
if (NOT OPENCV_ROOT_PATH)
    set(OPENCV_ROOT_PATH $ENV{OPENCV_PATH})
endif()
if (PLATFORM STREQUAL "ORIN")
    set(OPENCV_INCLUDE_DIR "/usr/include/opencv4")
else()
    set(OPENCV_INCLUDE_DIR "${OPENCV_ROOT_PATH}/include")
    link_directories(${OPENCV_ROOT_PATH}/x64/vc16/lib)
endif()

set(CUDA_ROOT_PATH $ENV{CUDA_HOME})
if (NOT CUDA_ROOT_PATH)
    set(CUDA_ROOT_PATH $ENV{CUDA_PATH})
endif()
if (PLATFORM STREQUAL "ORIN")
    set(CUDA_INCLUDE_DIR "/usr/local/cuda/include")
    link_directories(/usr/local/cuda/lib64)
else()
    set(CUDA_INCLUDE_DIR "${CUDA_ROOT_PATH}/include")
    link_directories(${CUDA_ROOT_PATH}/lib/x64)
endif()

set(CUDNN_ROOT_PATH $ENV{CUDNN_HOME})
if (NOT CUDNN_ROOT_PATH)
    set(CUDNN_ROOT_PATH $ENV{CUDNN_PATH})
endif()
if (CUDNN_ROOT_PATH)
    link_directories(${CUDNN_ROOT_PATH}/lib/x64)
endif()

set(TENSORRT_ROOT_PATH $ENV{TENSORRT_HOME})
if (NOT TENSORRT_ROOT_PATH)
    set(TENSORRT_ROOT_PATH $ENV{TENSORRT_PATH})
endif()
if (TENSORRT_ROOT_PATH)
    include_directories(${TENSORRT_ROOT_PATH}/include)
    link_directories(${TENSORRT_ROOT_PATH}/lib)
endif()

# PCIe1840 SDK
set(PCIE1840_ROOT_PATH /home/cc/work/pcie1840-jetson-aarch64/)
include_directories(
    "${PCIE1840_ROOT_PATH}/inc"
    "${PCIE1840_ROOT_PATH}/examples/C++_Console/inc"
)

include_directories(
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/include/CppDeploy/common
    ${PROJECT_SOURCE_DIR}/include/CppDeploy/InferServer
    ${OPENCV_INCLUDE_DIR}
    ${CUDA_INCLUDE_DIR}
)

set(SRC_FILES
    src/main.cpp
    src/ts_measure.cpp
    src/udp_sender_engine.cpp
    src/config/config_manager.cpp
    src/cmn/utils.cpp
    src/cmn/plot.cpp
    src/cmn/monitor.cpp
    src/cmn/measure_functions.cpp
    src/cmn/cuda_processor.cu
    src/pcie1840/advancetech_device.cpp
    src/pcie1840/CChannel_file.cpp
    src/pcie1840/CPreprocessing_simple.cpp
    src/pcie1840/CPreprocessing_dual.cpp
    src/pcie1840/CPreprocessing_parted.cpp
    src/pcie1840/streamingAI.cpp
    src/pcie1840/streamingAI_callbacks.cpp
    src/CppDeploy/common/logger.cpp
    src/CppDeploy/common/util.cpp
    src/CppDeploy/InferServer/excution_context.cpp
    src/CppDeploy/InferServer/multi_context_engine.cpp
    src/CppDeploy/InferServer/dummy_kernel.cpp
)

add_executable(ts_measure ${SRC_FILES})

set_target_properties(ts_measure PROPERTIES
    CUDA_ARCHITECTURES 87
)

target_include_directories(ts_measure PRIVATE ${PROJECT_SOURCE_DIR}/include)

set(OpenCV_LIB opencv_world4100)
if (PLATFORM STREQUAL "ORIN")
    set(OpenCV_LIB opencv_core opencv_imgcodecs opencv_imgproc)
endif()

set(TENSORRT_LIB nvinfer_10 nvinfer_plugin_10 nvonnxparser_10)
if (PLATFORM STREQUAL "ORIN")
    set(TENSORRT_LIB nvinfer nvinfer_plugin nvonnxparser)
endif()

target_link_libraries(ts_measure
    ${OpenCV_LIB}
    cuda
    cudart
    cudnn
    cublas
    ${TENSORRT_LIB}
    biodaq
    matplot
    m
    z
    tiff
    jpeg
    png
    nodesoup
    yaml-cpp
    cufft
)

