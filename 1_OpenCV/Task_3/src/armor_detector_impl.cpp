#include <opencv2/core.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

#include "../include/armor_detector_impl.hpp"

// detector1.cpp 中带有调试用 main。编进动态库时把 main 改名，
// 避免和目标程序或评测器的 main 冲突。
#define main detector_demo_main
#include "detector1.cpp"
#undef main

std::vector<std::vector<cv::Point2i>> Detect(const cv::Mat& bgr)
{
    std::vector<std::vector<cv::Point2i>> result;

    if (bgr.empty() || bgr.type() != CV_8UC3) {
        return result;
    }

    static thread_local cv::Mat gray;
    static thread_local cv::Mat mask;

    cv::Mat frame = bgr;

    // 沿用 detector1.cpp 的预处理参数，复用中间结果。
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::inRange(gray, cv::Scalar(200), cv::Scalar(255), mask);

    cv::Mat dummy;
    std::vector<std::vector<cv::Point>> contours =
        Findlightcou(mask, dummy);
    std::vector<Lights> lights = Findlight(frame, contours);

    const color targets[2] = {RED, BLUE};

    for (color target : targets) {
        std::vector<LightsPair> pairs = MatchLights(lights, target);

        for (LightsPair& p : pairs) {
            if (p.one < 0 || p.two < 0 ||
                p.one >= static_cast<int>(lights.size()) ||
                p.two >= static_cast<int>(lights.size()) ||
                p.one == p.two) {
                continue;
            }

            Armor armor = IsArmor(lights, p);
            if (!armor.isArmor) {
                continue;
            }

            const Lights& a = lights[p.one];
            const Lights& b = lights[p.two];

            const Lights* left = &a;
            const Lights* right = &b;
            if (left->mid.x > right->mid.x) {
                std::swap(left, right);
            }

            // 评测接口要求：左上、左下、右下、右上。
            result.push_back({
                cv::Point2i(cvRound(left->top.x), cvRound(left->top.y)),
                cv::Point2i(cvRound(left->bottom.x), cvRound(left->bottom.y)),
                cv::Point2i(cvRound(right->bottom.x), cvRound(right->bottom.y)),
                cv::Point2i(cvRound(right->top.x), cvRound(right->top.y))
            });
        }
    }

    return result;
}
