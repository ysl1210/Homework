cmake_minimum_required(VERSION 3.28.3)

project(example LANGUAGES CXX)

find_package(OpenCV REQUIRED)

add_executable(detec src/detector.cpp)

target_link_libraries(detec PRIVATE ${OpenCV_LIBS})

# 评测器使用的动态库接口：
# std::vector<std::vector<cv::Point2i>> Detect(const cv::Mat& bgr)
add_library(armor_detector_impl SHARED
    src/armor_detector_impl.cpp
)

target_include_directories(armor_detector_impl PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(armor_detector_impl PRIVATE cxx_std_17)

target_link_libraries(armor_detector_impl PRIVATE ${OpenCV_LIBS})