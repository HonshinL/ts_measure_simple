cmake_minimum_required(VERSION 3.8)
project(common_lib)

# 启用CUDA支持
enable_language(CUDA)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(OpenCV REQUIRED)
find_package(CUDAToolkit REQUIRED)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

# 添加所有源文件
add_library(common_lib SHARED
  src/cuda_processor.cu
  src/measure_functions.cpp
  src/monitor.cpp
  src/plot.cpp
  src/utils.cpp
)

# 设置CUDA架构（可选，根据目标GPU调整）
set_target_properties(common_lib PROPERTIES
  CUDA_ARCHITECTURES 61 70 75 80 86
)

# 设置头文件目录
target_include_directories(common_lib
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/common_lib>
    $<INSTALL_INTERFACE:include/common_lib>
    ${CUDAToolkit_INCLUDE_DIRS}
    ${OpenCV_INCLUDE_DIRS}
)

# 链接库
target_link_libraries(common_lib
  ${CUDAToolkit_LIBRARIES}
  ${OpenCV_LIBRARIES}
)

# 安装目标
install(
  TARGETS common_lib
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

# 安装头文件
install(
  DIRECTORY include/
  DESTINATION include
)

ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET)
ament_export_dependencies(CUDAToolkit OpenCV)

ament_package()