cmake_minimum_required(VERSION 3.28.3)

project(example LANGUAGES CXX)

# 默认使用 Release，保证评测器重新配置时也能获得优化后的运行速度。
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(OpenCV REQUIRED)

# 带 main 的调试程序，直接使用 src/detector1.cpp
add_executable(detec src/detector1.cpp)
target_link_libraries(detec PRIVATE ${OpenCV_LIBS})

# 评测器使用的动态库接口：
# std::vector<std::vector<cv::Point2i>> Detect(const cv::Mat& bgr)
#
# 唯一动态库算法来源：
#   src/armor_detector_impl.cpp 内部 #include "detector1.cpp"
# 因此本库不会使用旧的 src/detector.cpp。
add_library(armor_detector_impl SHARED
    src/armor_detector_impl.cpp
)

target_include_directories(armor_detector_impl PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OpenCV_INCLUDE_DIRS}
)

target_compile_features(armor_detector_impl PRIVATE cxx_std_17)

target_link_libraries(armor_detector_impl PUBLIC ${OpenCV_LIBS})

# 本工程只构建：
#   1. detec：使用 src/detector1.cpp 的调试可执行文件
#   2. armor_detector_impl：使用 src/detector1.cpp 的唯一动态库
