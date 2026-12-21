#include <algorithm>
#include <array>
#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/core/cvdef.h>
#include <opencv2/core/mat.hpp>
#include <opencv2/core/matx.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/videoio.hpp>
#include <vector>

// 定义灯条的属性
typedef struct {
  int color;
  cv::Point2f top;
  cv::Point2f bottom;
  cv::Point2f mid;
  float length;
  float width;
  double angle;
  bool islight;
} Lights;

// 用于颜色判断
enum color {
  WRONG, // 0
  RED,   // 1
  BLUE   // 2
};

// 灯条配对
typedef struct {
  int one;
  int two;
} LightsPair;

// 颜色判断
color Color_check(const cv::Mat &img, const std::vector<cv::Point> &contour) {
  cv::Rect roi = cv::boundingRect(contour);
  roi &= cv::Rect(0, 0, img.cols, img.rows);

  if (roi.empty()) {
    return color::WRONG;
  }

  static thread_local std::vector<std::vector<cv::Point>> shifted(1);
  auto &poly = shifted[0];
  poly.clear();
  poly.reserve(contour.size());

  for (const auto &p : contour) {
    poly.push_back(p - roi.tl());
  }

  static thread_local std::vector<uchar> mask_buf;
  const size_t needed = static_cast<size_t>(roi.width) * roi.height;
  if (mask_buf.size() < needed) {
    mask_buf.resize(needed);
  }
  cv::Mat mask(roi.size(), CV_8UC1, mask_buf.data());
  mask.setTo(0);
  cv::drawContours(mask, shifted, 0, cv::Scalar(255), cv::FILLED);

  const cv::Scalar mean = cv::mean(img(roi), mask);

  const double b = mean[0];
  const double r = mean[2];
  const double total = b + r;

  if (total <= 1.0) {
    return color::WRONG;
  }

  const double difference = (b - r) / total;

  if (difference > 0.1) {
    return color::BLUE;
  }
  if (difference < -0.1) {
    return color::RED;
  }
  return color::WRONG;
}

// 预处理
/*cv::Mat Preexcuss(cv::Mat &img) {
  cv::Mat img_gray, binnary, mask;
  cv::cvtColor(img, img_gray, cv::COLOR_BGR2GRAY);
  cv::inRange(img_gray, cv::Scalar(200), cv::Scalar(255), mask);
  return mask;
}*/

// 确定灯条轮廓
std::vector<std::vector<cv::Point>> Findlightcou(cv::Mat &img, cv::Mat &img_) {
  std::vector<std::vector<cv::Point>> contours;
  contours.reserve(128);
  cv::findContours(img, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
  //    for (int i = 0; i < contours.size(); i++) {
  //        int area = cv::contourArea(contours[i]);
  //        std::cout << area << std::endl;
  //    }
  return contours;
}

// 角点排序
std::array<cv::Point2f, 4> order(cv::RotatedRect &r);

// 确定灯条属性
std::vector<Lights> Findlight(cv::Mat &img,
                              std::vector<std::vector<cv::Point>> &contours) {
  std::vector<Lights> lights;
  lights.reserve(4);

  for (const auto &i : contours) {
    if (cv::contourArea(i) <= 50) {
      continue;
    }

    Lights light{};
    light.color = Color_check(img, i);
    if (light.color == WRONG) {
      continue;
    }

    cv::RotatedRect re = cv::minAreaRect(i);
    std::array<cv::Point2f, 4> ordered_conner = order(re);
    light.top = (ordered_conner[0] + ordered_conner[1]) * 0.5f;
    light.bottom = (ordered_conner[2] + ordered_conner[3]) * 0.5f;
    light.mid = re.center;
    light.length = (float)cv::norm(light.bottom - light.top);
    light.width = (float)cv::norm(ordered_conner[0] - ordered_conner[1]);
    light.angle = std::atan2(std::fabs(light.top.x - light.bottom.x),
                             std::fabs(light.top.y - light.bottom.y)) *
                  180.0 / CV_PI;
    float l_w = light.length / light.width;
    if (l_w > 0.5f && l_w <= 25.0f && light.angle < 55.0) {
      light.islight = true;
    } else {
      light.islight = false;
    }
    if (light.islight == false) {
      continue;
    }
    lights.push_back(light);
  }
  // for (int m = 0; m < ordered_conners.size(); m++) {//检验角点个数是否正确
  //             for(int n = 0;n < 4;n++){
  //                 std::cout << ordered_conners[m][n] << std::endl;
  //             }
  //         }
  return lights;
}

typedef struct {
  std::array<cv::Point2f, 4> conners;
  cv::Point2f center;
  bool isArmor;
} Armor;

// 判断两灯条间是否有第三根灯条
bool Check_containlight(std::vector<Lights> &lights, int i, int j) {
  std::vector<cv::Point2f> conners = {lights[i].top, lights[j].top,
                                      lights[i].bottom, lights[j].bottom};
  for (int h = 0; h < lights.size(); h++) {
    if (h == i || h == j) {
      continue;
    }
    if (lights[h].islight == false) {
      continue;
    }
    if (cv::pointPolygonTest(conners, lights[h].mid, false) > 0) {
      return true;
    }
  }
  return false;
}

std::vector<LightsPair> MatchLights(std::vector<Lights> &lights, color target) {
  std::vector<LightsPair> pairs;
  pairs.reserve(4);
  for (int i = 0; i < lights.size(); i++) {
    if (lights[i].islight == false) {
      continue;
    }
    if (lights[i].color != target) {
      continue;
    }
    for (int j = i + 1; j < lights.size(); j++) {
      if (lights[j].islight == false) {
        continue;
      }
      if (lights[j].color != target) {
        continue;
      }
      if (Check_containlight(lights, i, j) == true) {
        continue;
      }
      LightsPair pair;
      pair.one = i;
      pair.two = j;
      pairs.push_back(pair);
    }
  }
  return pairs;
}

Armor IsArmor(std::vector<Lights> &lights, LightsPair &pair) {
  Armor armor{};
  const Lights &a = lights[pair.one];
  const Lights &b = lights[pair.two];

  const float max_len = MAX(a.length, b.length);
  const float min_len = MIN(a.length, b.length);
  if (max_len <= 0.0f || min_len / max_len <= 0.6f) {
    return armor;
  }

  if (a.angle > 55.0f || b.angle > 55.0f) {
    return armor;
  }

  const float avg_len = (a.length + b.length) * 0.5f;
  if (avg_len <= 0.0f) {
    return armor;
  }

  const float dist = (float)cv::norm(a.mid - b.mid);
  const float normalized_dist = dist / avg_len;
  const bool small_armor = normalized_dist >= 0.8f && normalized_dist < 3.2f;
  const bool large_armor = normalized_dist >= 3.2f && normalized_dist < 5.5f;
  if (!small_armor && !large_armor) {
    return armor;
  }

  const float line_angle =
      std::atan2(std::fabs(a.mid.y - b.mid.y), std::fabs(a.mid.x - b.mid.x)) *
      180.0f / (float)CV_PI;
  if (line_angle > 55.0f) {
    return armor;
  }

  armor.isArmor = true;
  armor.center = (a.mid + b.mid) / 2.0f;
  armor.conners[0] = a.top;
  armor.conners[1] = a.bottom;
  armor.conners[2] = b.top;
  armor.conners[3] = b.bottom;

  cv::RotatedRect r = cv::minAreaRect(armor.conners);
  std::array<cv::Point2f, 4> po = order(r);
  armor.conners[0] = po[2];
  armor.conners[1] = po[0];
  armor.conners[2] = po[1];
  armor.conners[3] = po[3];

  return armor;
}

int main() {
  color target = BLUE;
  std::vector<Lights> lights;
  cv::VideoCapture cap("videos/armor1.avi");
  cv::Mat frame;
  cv::Mat gray, mask, dummy;
  cv::Mat preview, mask_preview;
  constexpr int kPreviewWidth = 480;
  constexpr int kMaskDisplayInterval = 4;
  int frame_index = 0;

  while (cap.read(frame)) {
    if (frame.empty()) {
      break;
    }
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::inRange(gray, cv::Scalar(200), cv::Scalar(255), mask);
    std::vector<std::vector<cv::Point>> contours = Findlightcou(mask, dummy);
    lights = Findlight(frame, contours);
    std::vector<LightsPair> pairs = MatchLights(lights, target);

    for (int i = 0; i < pairs.size(); i++) { // 把构成一对灯条的顶点和底点传
      if (pairs.size() == 0) {
        continue;
      }
      Armor armor = IsArmor(lights, pairs[i]);
      if (armor.isArmor == false) {
        continue;
      }
      cv::circle(frame, lights[pairs[i].one].top, 3, cv::Scalar(255, 0, 255),
                 cv::FILLED);
      cv::circle(frame, lights[pairs[i].one].mid, 3, cv::Scalar(255, 0, 255),
                 cv::FILLED);
      cv::circle(frame, lights[pairs[i].one].bottom, 3, cv::Scalar(255, 0, 255),
                 cv::FILLED);
      cv::circle(frame, lights[pairs[i].two].top, 3, cv::Scalar(255, 0, 255),
                 cv::FILLED);
      cv::circle(frame, lights[pairs[i].two].mid, 3, cv::Scalar(255, 0, 255),
                 cv::FILLED);
      cv::circle(frame, lights[pairs[i].two].bottom, 3, cv::Scalar(255, 0, 255),
                 cv::FILLED);
      cv::circle(frame, armor.center, 3, cv::Scalar(255, 0, 255), cv::FILLED);
      cv::line(frame, lights[pairs[i].one].top, lights[pairs[i].two].top,
               cv::Scalar(0, 0, 255));
      cv::line(frame, lights[pairs[i].one].bottom, lights[pairs[i].two].bottom,
               cv::Scalar(0, 0, 255));
      cv::line(frame, lights[pairs[i].one].top, lights[pairs[i].one].bottom,
               cv::Scalar(0, 0, 255));
      cv::line(frame, lights[pairs[i].two].top, lights[pairs[i].two].bottom,
               cv::Scalar(0, 0, 255));
    } // 为当前一帧的画面中配对的灯条确定的装甲板画线
    const double scale =
        std::min(1.0, double(kPreviewWidth) / double(frame.cols));
    if (scale < 1.0) {
      cv::resize(frame, preview, cv::Size(), scale, scale, cv::INTER_AREA);
    } else {
      preview = frame;
    }

    if (frame_index % kMaskDisplayInterval == 0) {
      if (scale < 1.0) {
        cv::resize(mask, mask_preview, cv::Size(), scale, scale,
                   cv::INTER_AREA);
      } else {
        mask_preview = mask;
      }
      cv::imshow("thre", mask_preview);
    }

    cv::imshow("jiao", preview);
    ++frame_index;
    if (cv::waitKey(1) == 27) {
      break;
    }
  }
  return 0;
}
// 实现
std::array<cv::Point2f, 4> order(cv::RotatedRect &r) {
  std::array<cv::Point2f, 4> pte;
  r.points(pte.data());
  cv::Point2f v1 = pte[1] - pte[0];
  cv::Point2f v2 = pte[2] - pte[1]; // 求相邻向量

  float l1 = cv::norm(v1);
  float l2 = cv::norm(v2);
  cv::Point2f longside;
  cv::Point2f shortside;
  if (l1 > l2) {
    longside = v1;
    shortside = v2;
  } else {
    longside = v2;
    shortside = v1;
  }
  // 规定长轴向下，短轴向右
  if (longside.y < 0)
    longside = -longside;
  if (shortside.x < 0)
    shortside = -shortside;

  std::array<cv::Point2f, 4> ordered; // 左上，右上，左下，右下

  for (auto i : pte) {
    cv::Point2f d = i - r.center;

    float l = d.dot(longside);
    float w = d.dot(shortside);

    if (l < 0 && w < 0) {
      ordered[0] = i;
    } else if (l < 0 && w > 0) {
      ordered[1] = i;
    } else if (l > 0 && w < 0) {
      ordered[2] = i;
    } else {
      ordered[3] = i;
    }
  }
  return ordered;
}

/*Armor armor;
if (lights[pairs[i].one].length/lights[pairs[i].two].length < 0.94) {
    armor.isArmor = false;
}
if (armor.isArmor == false) {
    continue;
}
armor.center = (lights[pairs[i].one].mid + lights[pairs[i].two].mid)/2.0f;
armor.conners[0] = lights[pairs[i].one].top;
armor.conners[1] = lights[pairs[i].one].bottom;
armor.conners[2] = lights[pairs[i].two].top;
armor.conners[3] = lights[pairs[i].two].bottom;*/