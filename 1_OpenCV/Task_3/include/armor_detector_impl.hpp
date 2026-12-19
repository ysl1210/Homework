#pragma once

#include <opencv2/core.hpp>

#include <vector>

// Task.md 规定接口：
// 返回值为“装甲板数量 × 4”，每个装甲板四个顶点顺序为
// 左上、左下、右下、右上；无检测时返回空 vector。
std::vector<std::vector<cv::Point2i>> Detect(const cv::Mat& bgr);
