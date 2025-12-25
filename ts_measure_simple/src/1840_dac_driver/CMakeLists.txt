# CMakeList.txt: CppDeploy 的 CMake 项目，在此处包括源代码并定义
# 项目特定的逻辑。
#
cmake_minimum_required (VERSION 3.8)

project (1840_dac_driver LANGUAGES CXX CUDA)

# 引入 ROS2 构建系统
find_package(ament_cmake REQUIRED)
# 引入 ROS2 C++ API
find_package(rclcpp REQUIRED)

# 设置全局 C++ 标准
set(CMAKE_CXX_STANDARD 11)  # 使用 C++11
set(CMAKE_CXX_STANDARD_REQUIRED ON)  # 强制使用 C++11
set(CMAKE_CXX_EXTENSIONS OFF)  # 禁用编译器特定扩展

# 如果支持，请为 MSVC 编译器启用热重载。
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

# 优化选项
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")

# 定义工程开关
set(ENABLE_TS_GRAB_INFER OFF)
set(ENABLE_TS_MEASURE ON)
set(ENABLE_RUN_TS_MODEL OFF)
set(ENABLE_TS_GRAB OFF)
set(ENABLE_TS_INFERENCE OFF)
set(ENABLE_IM_GRAB_INFER OFF)
set(ENABLE_BIN2BMP OFF)
set(ENABLE_IM_GRAB_LATENCY OFF)
set(ENABLE_CUDA_PROCESSOR OFF)
set(ENABLE_TEST OFF)
set(ENABLE_OTHERS OFF)

# 定义开关
option(ENABLE_DO_EXHIBITION "开启展示模式" OFF)

# 判断平台是否是ORIN
string(REGEX MATCH "[a-zA-Z]+$" OS_MARK "${CMAKE_SYSTEM_VERSION}")
message(STATUS "操作系统标记: ${OS_MARK}")
message(STATUS "CPU架构: ${CMAKE_HOST_SYSTEM_PROCESSOR}")

if(OS_MARK STREQUAL "tegra" AND CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "aarch64")
    set (PLATFORM "ORIN")
else()
    set (PLATFORM "OTHER")
endif ()
message(STATUS "PLATFORM = ${PLATFORM}")

# 指定Opencv路径
set(OPENCV_ROOT_PATH $ENV{OPENCV_HOME})
if (NOT OPENCV_ROOT_PATH)
    set(OPENCV_ROOT_PATH $ENV{OPENCV_PATH})
endif()
if (NOT OPENCV_ROOT_PATH)
    set(OPENCV_ROOT_PATH "D:/Program Files/opencv-4.10.0/build")  # 默认路径
endif()

if (PLATFORM STREQUAL "ORIN")
    include_directories("/usr/include/opencv4")
else ()
    #set(OPENCV_ROOT "D:/Program Files/opencv-4.10.0/build")
    include_directories(${OPENCV_ROOT_PATH}/include)
    link_directories(${OPENCV_ROOT_PATH}/x64/vc16/lib)
endif ()

# 指定Cuda/路径
#set(CUDA_ROOT_PATH "D:/Program Files/NVIDIA GPU Computing Toolkit/CUDA/v12.6")
# 查找环境变量 CUDA_HOME 或 CUDA_PATH
set(CUDA_ROOT_PATH $ENV{CUDA_HOME})
if (NOT CUDA_ROOT_PATH)
    set(CUDA_ROOT_PATH $ENV{CUDA_PATH})
endif()
if (NOT CUDA_ROOT_PATH)
    set(CUDA_ROOT_PATH "D:/Program Files/NVIDIA GPU Computing Toolkit/CUDA/v12.6")  # 默认路径
endif()
message(STATUS "   CUDA_ROOT_PATH = ${CUDA_ROOT_PATH}")
if (PLATFORM STREQUAL "ORIN")
    include_directories(/usr/local/cuda/include)
    link_directories(/usr/local/cuda/lib64)
else ()
    include_directories(${CUDA_ROOT_PATH}/include)
    link_directories(${CUDA_ROOT_PATH}/lib/x64)
endif ()

# 指定Cudnn路径
#set(CUDNN_ROOT "D:/Program Files/NVIDIA GPU Computing Toolkit/CUDA/v12.6")
set(CUDNN_ROOT_PATH $ENV{CUDNN_HOME})
if (NOT CUDNN_ROOT_PATH)
    set(CUDNN_ROOT_PATH $ENV{CUDNN_PATH})
endif()
if (NOT CUDNN_ROOT_PATH)
    set(CUDNN_ROOT_PATH "D:/Program Files/NVIDIA GPU Computing Toolkit/CUDA/v12.6")  # 默认路径
endif()
message(STATUS "   CUDNN_ROOT_PATH = ${CUDNN_ROOT_PATH}")
if (PLATFORM STREQUAL "OTHER")
    include_directories(${CUDNN_ROOT_PATH}/include)
    link_directories(${CUDNN_ROOT_PATH}/lib/x64)
endif ()

# 指定 TensorRT 路径
#set(TENSORRT_ROOT "D:/Program Files/NVIDIA GPU Computing Toolkit/TensorRT-10.4.0.26")
set(TENSORRT_ROOT_PATH $ENV{TENSORRT_HOME})
if (NOT TENSORRT_ROOT_PATH)
    set(TENSORRT_ROOT_PATH $ENV{TENSORRT_PATH})
endif()
if (NOT TENSORRT_ROOT_PATH)
    set(TENSORRT_ROOT_PATH "D:/Program Files/NVIDIA GPU Computing Toolkit/TensorRT-10.4.0.26")  # 默认路径
endif()
message(STATUS "   TENSORRT_ROOT_PATH = ${TENSORRT_ROOT_PATH}")
if (PLATFORM STREQUAL "OTHER")
    include_directories(${TENSORRT_ROOT_PATH}/include)
    link_directories(${TENSORRT_ROOT_PATH}/lib)
endif ()


# CppDeploy
# set(CPPDEPLOY_ROOT_PATH /home/cc/work/deploy/CppDeploy/)


# pcie1840 
set (PCIE1840_ROOT_PATH /home/cc/work/pcie1840-jetson-aarch64/)
include_directories(
    "${PCIE1840_ROOT_PATH}/inc"
    "${PCIE1840_ROOT_PATH}/examples/C++_Console/inc"
)
# link_directories(${PCIE1840_ROOT_PATH}/lib)

# 指定库
set(CUDA_LIB cuda)
set(CUDART_LIB cudart)
set(CUDNN_LIB cudnn)
set(CUBLAS_LIB cublas)


if (PLATFORM STREQUAL "ORIN")
    set(OpenCV_LIB opencv_core opencv_imgcodecs opencv_imgproc)
    set(TENSORRT_LIB nvinfer nvinfer_plugin nvonnxparser)
else ()
    set(OpenCV_LIB opencv_world4100)
    set(TENSORRT_LIB nvinfer_10 nvinfer_plugin_10 nvonnxparser_10) 
endif ()
set(BIODAQ_LIB biodaq)
set(BFCI_LIB BFciLib)


# BITFLOW
# set(BITFLOW_ROOT_PATH $ENV{BITFLOW_HOME})
set(BITFLOW_ROOT_PATH /home/cc/work/bitflow)
include_directories(${BITFLOW_ROOT_PATH}/inc)
include_directories(${BITFLOW_ROOT_PATH}/src)
link_directories(${BITFLOW_ROOT_PATH}/64b/lib)

# 添加自定义头文件路径
include_directories(
    "src/CppDeploy"
    "src/CppDeploy/common"
    "src/pcie1840"
    "src/bitflow"
    "src/cmn"
    "src/gpio"
    "src/terminal"
    "${DEPLOY_ROOT_PATH}/WeldSeg"
)

# libraries
set(YAML_CPP_LIB yaml-cpp)
set(MATPLOT_LIB matplot)
set(M_LIB m)
set(Z_LIB z)
set(TIFF_LIB tiff)
set(JPEG_LIB jpeg)
set(PNG_LIB png)
set(NODESOUP_LIB nodesoup)

#==============================CUDA_PROCESSOR==============================#
# if(ENABLE_CUDA_PROCESSOR)
#     # find_package(CUDA REQUIRED)
#     # set(CUDA_NVCC_FLAGS ${CUDA_NVCC_FLAGS} -arch=sm_87)
#     # set(CMAKE_CUDA_COMPILER "/usr/local/cuda/bin/nvcc" CACHE FILEPATH "CUDA compiler path")
#     add_executable(test_cuda_processor
#         # "fft.cu"
#         # "fft_batch_2.cu"
#         # "fft_batch.cu"
#         "test_cuda_processor.cpp"
#         "cmn/cuda_processor.h"
#         "cmn/cuda_processor.cu"
#         "cmn/measure_functions.cpp"
#         "cmn/measure_functions.h"
#     )
    
#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#         set_property(TARGET test_cuda_processor PROPERTY CXX_STANDARD 20)
#     endif()
#     set_target_properties(test_cuda_processor PROPERTIES
#         CUDA_STANDARD 17
#         CUDA_ARCHITECTURES 87
#         # LINKER_LANGUAGE CUDA
#     )
    
#     target_link_libraries (test_cuda_processor
#         ${OpenCV_LIB}
#         ${CUDA_LIB}
#         ${CUDART_LIB}
#         ${CUDNN_LIB}
#         ${CUBLAS_LIB}
#         ${TENSORRT_LIB}
#         cufft
#     )

#     # 可选：打印调试信息，确认CUDA配置
#     message(STATUS "CUDA编译器: ${CMAKE_CUDA_COMPILER}")
#     message(STATUS "CUDA链接器命令: ${CMAKE_CUDA_LINK_EXECUTABLE}")

# endif()

#==============================ts measure==============================#
if(ENABLE_TS_MEASURE)
    # 将源代码添加到此项目的可执行文件。
    add_executable (ts_measure 
    "src/ts_measure.cpp" 
    "src/cmn/cuda_processor.h"
    "src/cmn/cuda_processor.cu"
    "src/cmn/measure_functions.cpp"
    "src/cmn/measure_functions.h"
    "src/config/config_manager.h"
    "src/config/config_manager.cpp"
    "src/cmn/LockFreeCircularQueue.hpp"
    "src/queue/LockFreeQueue.hpp"
    "src/udp/udp_sender_engine.h"
    "src/udp/udp_sender_engine.cpp"
    "src/cmn/monitor.h" 
    "src/cmn/monitor.cpp" 
    "src/cmn/plot.cpp" 
    "src/cmn/plot.h" 
    "src/cmn/utils.cpp"
    "src/cmn/utils.h"
    # "pcie1840/ts_grab.cpp"
    # "pcie1840/ts_grab.h"
    "src/pcie1840/CChannel_file.h"
    "src/pcie1840/CChannel_file.cpp"
    "src/pcie1840/advancetech_device.h"
    "src/pcie1840/advancetech_device.cpp"
    "src/pcie1840/streamingAI.h"
    "src/pcie1840/streamingAI.cpp"
    "src/pcie1840/streamingAI_callbacks.cpp"
    "src/pcie1840/CPreprocessing.h"
    "src/pcie1840/CPreprocessing_simple.h"
    "src/pcie1840/CPreprocessing_simple.cpp"
    "src/pcie1840/CPreprocessing_dual.h"
    "src/pcie1840/CPreprocessing_dual.cpp"
    "src/pcie1840/CPreprocessing_parted.h"
    "src/pcie1840/CPreprocessing_parted.cpp"
    "src/CppDeploy/common/logger.cpp" 
    "src/CppDeploy/common/logger.h" 
    "src/CppDeploy/common/logging.h" 
    "src/CppDeploy/common/util.cpp" 
    "src/CppDeploy/common/util.h" 
    "src/CppDeploy/InferServer/excution_context.h"
    "src/CppDeploy/InferServer/excution_context.cpp"
    "src/CppDeploy/InferServer/multi_context_engine.h"
    "src/CppDeploy/InferServer/multi_context_engine.cpp"
    "src/CppDeploy/InferServer/dummy_kernel.cpp"
    )

    if (CMAKE_VERSION VERSION_GREATER 3.12)
        set_property(TARGET ts_measure PROPERTY CXX_STANDARD 20)
    endif()
    set_target_properties(ts_measure PROPERTIES
        CUDA_STANDARD 17
        CUDA_ARCHITECTURES 87
        # LINKER_LANGUAGE CUDA
    )


    # 链接库
    target_link_libraries(ts_measure
        ${OpenCV_LIB}
        ${CUDA_LIB}
        ${CUDART_LIB}
        ${CUDNN_LIB}
        ${CUBLAS_LIB}
        ${TENSORRT_LIB}
        ${BIODAQ_LIB}
        ${MATPLOT_LIB}
        ${M_LIB}
        ${Z_LIB}
        ${TIFF_LIB}
        ${JPEG_LIB}
        ${PNG_LIB}
        ${NODESOUP_LIB}
        ${YAML_CPP_LIB}
        cufft
    )

    # if (CMAKE_VERSION VERSION_GREATER 3.12)
    # set_property(TARGET ts_measure PROPERTY CXX_STANDARD 20)
    # endif()

endif()

install(TARGETS ts_measure
    DESTINATION lib/${PROJECT_NAME}) 
ament_package()


# #==============================run ts model==============================#
# if(ENABLE_RUN_TS_MODEL)
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (run_ts_model 
#     "run_ts_model.cpp" 
#     "cmn/utils.cpp"
#     "cmn/utils.h"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     "CppDeploy/common/util.cpp" 
#     "CppDeploy/common/util.h" 
#     "CppDeploy/InferServer/excution_context.h"
#     "CppDeploy/InferServer/excution_context.cpp"
#     "CppDeploy/InferServer/multi_context_engine.h"
#     "CppDeploy/InferServer/multi_context_engine.cpp"
#     "CppDeploy/InferServer/dummy_kernel.cpp"
#     )

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#         set_property(TARGET run_ts_model PROPERTY CXX_STANDARD 20)
#     endif()
#     set_target_properties(run_ts_model PROPERTIES
#         CUDA_STANDARD 17
#         CUDA_ARCHITECTURES 87
#         # LINKER_LANGUAGE CUDA
#     )


#     # 链接库
#     target_link_libraries(run_ts_model
#         ${OpenCV_LIB}
#         ${CUDA_LIB}
#         ${CUDART_LIB}
#         ${CUDNN_LIB}
#         ${CUBLAS_LIB}
#         ${TENSORRT_LIB}
#         ${BIODAQ_LIB}
#         ${MATPLOT_LIB}
#         ${M_LIB}
#         ${Z_LIB}
#         ${TIFF_LIB}
#         ${JPEG_LIB}
#         ${PNG_LIB}
#         ${NODESOUP_LIB}
#         ${YAML_CPP_LIB}
#         cufft
#     )

# endif()
# #==============================ts grab and infer==============================#
# if(ENABLE_TS_GRAB_INFER)
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (ts_grab_infer 
#     "ts_grab_infer.cpp" 
#     "ts_grab_infer_config_manager.hpp"
#     "cmn/plot.cpp" 
#     "cmn/plot.h" 
#     "cmn/utils.cpp"
#     "cmn/utils.h"
#     # "pcie1840/ts_grab.cpp"
#     # "pcie1840/ts_grab.h"
#     "pcie1840/streamingAI.h"
#     "pcie1840/streamingAI.cpp"
#     "pcie1840/streamingAI_callbacks.cpp"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     "CppDeploy/common/util.cpp" 
#     "CppDeploy/common/util.h" 
#     "CppDeploy/InferServer/excution_context.h"
#     "CppDeploy/InferServer/excution_context.cpp"
#     "CppDeploy/InferServer/multi_context_engine.h"
#     "CppDeploy/InferServer/multi_context_engine.cpp"
#     "CppDeploy/InferServer/dummy_kernel.cpp"
#     )


#     # 链接库
#     target_link_libraries(ts_grab_infer
#         ${OpenCV_LIB}
#         ${CUDA_LIB}
#         ${CUDART_LIB}
#         ${CUDNN_LIB}
#         ${CUBLAS_LIB}
#         ${TENSORRT_LIB}
#         ${BIODAQ_LIB}
#         ${MATPLOT_LIB}
#         ${M_LIB}
#         ${Z_LIB}
#         ${TIFF_LIB}
#         ${JPEG_LIB}
#         ${PNG_LIB}
#         ${NODESOUP_LIB}
#         ${YAML_CPP_LIB}
#     )

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET ts_grab_infer PROPERTY CXX_STANDARD 20)
#     endif()

# endif()

# #==============================ts inference==============================#
# if(ENABLE_TS_INFERENCE)
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (ts_inference
#     "ts_inference.cpp"
#     "cmn/utils.cpp"
#     "cmn/utils.h"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     "CppDeploy/common/util.cpp" 
#     "CppDeploy/common/util.h" 
#     "CppDeploy/InferServer/excution_context.h"
#     "CppDeploy/InferServer/excution_context.cpp"
#     "CppDeploy/InferServer/multi_context_engine.h"
#     "CppDeploy/InferServer/multi_context_engine.cpp"
#     "CppDeploy/InferServer/dummy_kernel.cpp"
#     )

#     # 链接库
#     target_link_libraries(ts_inference
#         ${OpenCV_LIB}
#         ${CUDA_LIB}
#         ${CUDART_LIB}
#         ${CUDNN_LIB}
#         ${CUBLAS_LIB}
#         ${TENSORRT_LIB}
#         ${M_LIB}
#         ${Z_LIB}
#         ${TIFF_LIB}
#         ${JPEG_LIB}
#         ${PNG_LIB}
#         ${NODESOUP_LIB}
#         ${YAML_CPP_LIB}
#     )

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET ts_inference PROPERTY CXX_STANDARD 20)
#     endif()
# endif()

# #==============================image grab==============================#
# if(ENABLE_TS_GRAB)
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (im_grab
#     "im_grab_main.cpp" 
#     "bitflow/image_grab.cpp"
#     "bitflow/image_grab.h"
#     "bitflow/DMABuffer.cpp"
#     "bitflow/DMABuffer.h"
#     "cmn/utils.h"
#     "cmn/utils.cpp"
#     "cmn/LockFreeCircularQueue.hpp"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     )

#     # 链接库
#     target_link_libraries(im_grab
#         ${BFCI_LIB}
#         ${OpenCV_LIB}
#         ${CUDA_LIB}
#         ${CUDART_LIB}
#         ${CUDNN_LIB}
#         ${CUBLAS_LIB}
#     )

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET im_grab PROPERTY CXX_STANDARD 20)
#     endif()
# endif()

# #==============================image grab test latency==============================#
# if (ENABLE_IM_GRAB_LATENCY)
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (im_grab_latency
#     "im_grab_latency.cpp"
#     "gpio/gpio_trigger.cpp"
#     "gpio/gpio_trigger.h"
#     "bitflow/image_grab.cpp"
#     "bitflow/image_grab.h"
#     "bitflow/DMABuffer.cpp"
#     "bitflow/DMABuffer.h"
#     "cmn/utils.h"
#     "cmn/utils.cpp"
#     "cmn/LockFreeCircularQueue.hpp"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     )


#     set(JETGPIO_LIB jetgpio)


#     # 链接库
#     target_link_libraries(im_grab_latency
#         ${BFCI_LIB}
#         ${OpenCV_LIB}
#         ${JETGPIO_LIB}
#         ${CUDA_LIB}
#         ${CUDART_LIB}
#         ${CUDNN_LIB}
#         ${CUBLAS_LIB}
#     )

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET im_grab_latency PROPERTY CXX_STANDARD 20)
#     endif()

# endif() # BUILD_TS_GRAB 


# #==============================image grab infer==============================#f
# if(ENABLE_IM_GRAB_INFER)
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (im_grab_infer
#     "im_grab_infer.cpp" 
#     "config_manager.hpp"
#     "bitflow/image_grab.cpp"
#     "bitflow/image_grab.h"
#     "bitflow/DMABuffer.cpp"
#     "bitflow/DMABuffer.h"
#     "cmn/utils.h"
#     "cmn/utils.cpp"
#     "cmn/LockFreeCircularQueue.hpp"
#     "cmn/udpclient.hpp"
#     "cmn/monitor.hpp"
#     "CppDeploy/WeldSeg/weld_seg.cpp" 
#     "CppDeploy/WeldSeg/weld_seg.h" 
#     "CppDeploy/InferServer/model_engine.cpp"
#     "CppDeploy/InferServer/model_engine.h"
#     "CppDeploy/InferServer/dummy_kernel.cpp"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     "CppDeploy/common/util.h" 
#     "CppDeploy/common/util.cpp" 
#     )

#     set(ENABLE_DO_EXHIBITION 0 CACHE STRING "是否展示模式")
#     target_compile_definitions(im_grab_infer
#         PRIVATE
#         DO_EXHIBITION=${ENABLE_DO_EXHIBITION}
#     )

#     # if(ENABLE_DO_EXHIBITION)
#     #     target_compile_definitions(im_grab_infer
#     #         PRIVATE
#     #         DO_EXHIBITION
#     #     )
#     # else()
#     #     target_compile_definitions(im_grab_infer
#     #         PRIVATE
#     #         DO_EXHIBITION
#     #     )
#     # endif()

#     # 链接库
#     target_link_libraries(im_grab_infer
#         ${BFCI_LIB}
#         ${OpenCV_LIB}
#         ${CUDA_LIB}
#         ${CUDART_LIB}
#         ${CUDNN_LIB}
#         ${CUBLAS_LIB}
#         ${TENSORRT_LIB}
#         ${YAML_CPP_LIB}
#     )

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET im_grab_infer PROPERTY CXX_STANDARD 20)
#     endif()
# endif()


# #==============================bin2bmp==============================#
# if(ENABLE_BIN2BMP)
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (bin2bmp
#     "bin2bmp.cpp" 
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     )


#     # 链接库
#     target_link_libraries(bin2bmp
#         ${OpenCV_LIB}
#     )

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET bin2bmp PROPERTY CXX_STANDARD 20)
#     endif()

# endif()

# if (ENABLE_OTHER)

#     #==============================gpio main==============================#
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (gpio
#     "gpio_main.cpp"
#     "gpio/gpio_trigger.cpp"
#     "gpio/gpio_trigger.h"
#     "cmn/utils.h"
#     "cmn/utils.cpp"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     )


#     # 链接库
#     target_link_libraries(gpio
#         ${OpenCV_LIB}
#         ${JETGPIO_LIB}
#     )

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET gpio PROPERTY CXX_STANDARD 20)
#     endif()

#     #==============================echo udp==============================#
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (client_udp
#     "echo_client_udp.cpp"
#     "cmn/utils.h"
#     "cmn/utils.cpp"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     )

#     # 链接库
#     target_link_libraries(client_udp)

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET client_udp PROPERTY CXX_STANDARD 20)
#     endif()

#     # 将源代码添加到此项目的可执行文件。
#     add_executable (server_udp
#     "echo_server_udp.cpp"
#     "cmn/utils.h"
#     "cmn/utils.cpp"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     )

#     # 链接库
#     target_link_libraries(server_udp)

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET server_udp PROPERTY CXX_STANDARD 20)
#     endif()


#     #==============================echo tcp==============================#
#     # 将源代码添加到此项目的可执行文件。
#     add_executable (client_tcp
#     "echo_client_tcp.cpp"
#     "cmn/utils.h"
#     "cmn/utils.cpp"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     )

#     # 链接库
#     target_link_libraries(client_tcp)

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET client_tcp PROPERTY CXX_STANDARD 20)
#     endif()

#     # 将源代码添加到此项目的可执行文件。
#     add_executable (server_tcp
#     "echo_server_tcp.cpp"
#     "cmn/utils.h"
#     "cmn/utils.cpp"
#     "CppDeploy/common/logger.cpp" 
#     "CppDeploy/common/logger.h" 
#     "CppDeploy/common/logging.h" 
#     )

#     # 链接库
#     target_link_libraries(server_tcp)

#     if (CMAKE_VERSION VERSION_GREATER 3.12)
#     set_property(TARGET server_tcp PROPERTY CXX_STANDARD 20)
#     endif()


# endif()