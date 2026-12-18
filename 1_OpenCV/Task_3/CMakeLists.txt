cmake_minimum_required(VERSION 3.28.3)

project(example LANGUAGES CXX)

find_package(OpenCV REQUIRED)

add_executable(detec src/detector.cpp)

target_link_libraries(detec PRIVATE ${OpenCV_LIBS})