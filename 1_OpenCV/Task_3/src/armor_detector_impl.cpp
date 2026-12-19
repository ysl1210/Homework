#include <opencv2/core.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

#define main detector_demo_main
#include "detector.cpp"
#undef main

namespace {

bool IsValidArmorPair(const Lights& a, const Lights& b)
{
    if (!a.islight || !b.islight) {
        return false;
    }

    const float max_len = std::max(a.length, b.length);
    if (max_len <= 0.0f) {
        return false;
    }

    const float min_len = std::min(a.length, b.length);
    if (min_len / max_len <= 0.7f) {
        return false;
    }

    const float avg_len = (a.length + b.length) * 0.5f;
    if (avg_len <= 0.0f) {
        return false;
    }

    const float dist = (float)cv::norm(a.mid - b.mid);
    const float normalized_dist = dist / avg_len;

    const bool small_armor =
        normalized_dist >= 0.8f && normalized_dist < 3.2f;
    const bool large_armor =
        normalized_dist >= 3.2f && normalized_dist < 5.5f;

    if (!small_armor && !large_armor) {
        return false;
    }

    const float line_angle =
        std::atan2(std::fabs(a.mid.y - b.mid.y),
                   std::fabs(a.mid.x - b.mid.x))
        * 180.0f / (float)CV_PI;

    if (line_angle > 35.0f) {
        return false;
    }

    return true;
}

} // namespace

std::vector<std::vector<cv::Point2i>> Detect(const cv::Mat& bgr)
{
    std::vector<std::vector<cv::Point2i>> result;

    if (bgr.empty() || bgr.type() != CV_8UC3) {
        return result;
    }

    cv::Mat frame = bgr.clone();
    cv::Mat vis = frame.clone();

    cv::Mat mask = Preexcuss(frame);
    std::vector<std::vector<cv::Point>> contours =
        Findlightcou(mask, vis);
    std::vector<Lights> lights = Findlight(frame, contours);

    const color targets[2] = {RED, BLUE};

    for (color target : targets) {
        std::vector<LightsPair> pairs = MatchLights(lights, target);

        for (const LightsPair& p : pairs) {
            if (p.one < 0 || p.two < 0 ||
                p.one >= (int)lights.size() ||
                p.two >= (int)lights.size() ||
                p.one == p.two) {
                continue;
            }

            const Lights& a = lights[p.one];
            const Lights& b = lights[p.two];

            if (!IsValidArmorPair(a, b)) {
                continue;
            }

            const Lights* left = &a;
            const Lights* right = &b;

            if (left->mid.x > right->mid.x) {
                std::swap(left, right);
            }

            // 顺序：左上、左下、右下、右上
            cv::Point2i TL(cvRound(left->top.x),
                           cvRound(left->top.y));
            cv::Point2i BL(cvRound(left->bottom.x),
                           cvRound(left->bottom.y));
            cv::Point2i BR(cvRound(right->bottom.x),
                           cvRound(right->bottom.y));
            cv::Point2i TR(cvRound(right->top.x),
                           cvRound(right->top.y));

            result.push_back({TL, BL, BR, TR});
        }
    }

    return result;
}
