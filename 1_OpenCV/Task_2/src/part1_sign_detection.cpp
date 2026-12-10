#include <array>
#include <iomanip>
#include <opencv2/core.hpp>
#include <opencv2/core/mat.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/opencv.hpp>
#include <sstream>
#include <string>

void Getcontors(cv::Mat imgblur,cv::Mat img,cv::Mat &roi,cv::Mat ori){
    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hire;
    cv::Mat matrix;
    cv::findContours(imgblur, contours,hire,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);
    for (size_t i = 0; i < contours.size(); ++i) {
    double area = cv::contourArea(contours[i]);
    if (area <= 1000.0) {
        continue;
    }

    std::vector<cv::Point> approx;
    const double peri = cv::arcLength(contours[i], true);

    cv::approxPolyDP(contours[i],approx,0.03 * peri,true);

    std::vector<cv::Point2f> src;

    if (approx.size() == 4) {
        src.resize(4);
        for (int k = 0; k < 4; ++k) {
            src[k] = approx[k];
        }
    } else {
        cv::RotatedRect rect = cv::minAreaRect(contours[i]);
        cv::Point2f pts[4];
        rect.points(pts);
        src.assign(pts, pts + 4);
    }


    std::vector<float> sum;
    std::vector<float> diff;

    for (const auto& p : src) {
        sum.push_back(p.x + p.y);
        diff.push_back(p.x - p.y);
    }

    std::vector<cv::Point2f> ordered(4);

    ordered[0] = src[std::distance(sum.begin(), std::min_element(sum.begin(), sum.end()))];
    ordered[2] = src[std::distance(sum.begin(), std::max_element(sum.begin(), sum.end()))];
    ordered[1] = src[std::distance(diff.begin(), std::max_element(diff.begin(), diff.end()))];
    ordered[3] = src[std::distance(diff.begin(), std::min_element(diff.begin(), diff.end()))];

    const int W = 1080;
    const int H = 480;

    const std::vector<cv::Point2f> dst = {{0.0f,      0.0f},{W - 1.0f,  0.0f},{W - 1.0f,  H - 1.0f},{0.0f,      H - 1.0f}
    };

    const cv::Mat matrix =
        cv::getPerspectiveTransform(ordered, dst);

    if (matrix.empty()) {
        continue;
    }

    cv::warpPerspective(ori,roi,matrix,cv::Size(W, H));
    if (!roi.empty()) {
        cv::drawContours(img,contours,static_cast<int>(i),cv::Scalar(0, 0, 255),2);
        break;
    }
}
    
}
//int hmin,smin,vmin;
//int hmax,smax,vmax;
int main(){
    cv::Mat img_1 = cv::imread("images/test1.png");
    cv::Mat img_2 = cv::imread("images/test2.png");
    cv::Mat img_3 = cv::imread("images/test3.png");

    cv::Mat hsv_1,hsv_2,hsv_3;
    cv::Mat bin_1,bin_2,bin_3;
    cv::Mat roi_green,roi_blue;

    cv::cvtColor(img_1, hsv_1, cv::COLOR_BGR2HSV);
    cv::cvtColor(img_2, hsv_2, cv::COLOR_BGR2HSV);
    cv::cvtColor(img_3, hsv_3, cv::COLOR_BGR2HSV);

    std::array<cv::Mat, 3> img__ = {img_1,img_2,img_3};
    std::array<cv::Mat, 3> hsv_ = {hsv_1,hsv_2,hsv_3};
    std::array<cv::Mat, 3> bin_ = {bin_1,bin_2,bin_3};

for (int i = 0; i < 3; i++) {

        cv::Scalar low_green(57,229,0);
        cv::Scalar up_green(159,255,255);
        cv::inRange(hsv_[i], low_green, up_green, bin_[i]);

        cv::Mat canvas = img__[i].clone();
        Getcontors(bin_[i], canvas,roi_green,img__[i]);
        std::ostringstream gname;
        gname << "green/part_" << std::setw(i+1) << (i+1) << "green.png";
        cv::imwrite(gname.str(),roi_green);

        cv::Scalar low_blue(108,120,118);
        cv::Scalar up_blue(145,255,255);
        cv::inRange(hsv_[i], low_blue, up_blue, bin_[i]);

        canvas = img_1.clone();
        Getcontors(bin_[i], canvas, roi_blue, img__[i]);
        std::ostringstream bname;
        bname << "blue/part_" << std::setw(i+1) << (i+1) << "blue.png";
        cv::imwrite(bname.str(), roi_blue);

        roi_blue.release();
        roi_green.release();
        
        cv::waitKey(30);
}        
    return 0;
}



/*    std::string win = "debug";
    cv::namedWindow(win);
    cv::createTrackbar("hmin", win, nullptr, 179);
    cv::createTrackbar("hmax", win, nullptr, 179);
    cv::createTrackbar("smin", win, nullptr, 255);
    cv::createTrackbar("smax", win, nullptr, 255);
    cv::createTrackbar("vmin", win, nullptr, 255);
    cv::createTrackbar("vmax", win, nullptr, 255);

        hmin = cv::getTrackbarPos("hmin", win);
        hmax = cv::getTrackbarPos("hmax", win);
        smin = cv::getTrackbarPos("smin", win);
        smax = cv::getTrackbarPos("smax", win);
        vmin = cv::getTrackbarPos("vmin", win);
        vmax = cv::getTrackbarPos("vmax", win);

*/