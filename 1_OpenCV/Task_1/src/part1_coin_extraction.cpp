#include <cstddef>
#include <iomanip>
#include <iostream>
#include <opencv2/core/mat.hpp>
#include <opencv2/core/matx.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/opencv.hpp>
#include <sstream>
#include <vector>
int param1,param2,minradium,maxradium;
int main(){
    cv::Mat imggray,imgblur,coins;
    std::vector<cv::Vec3f> circles;
    cv::Mat img = cv::imread("input/coins.png");
    coins = img.clone();
    cv::cvtColor(img, imggray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(imggray, imgblur, cv::Size(9,9), 2);
    cv::HoughCircles(imgblur, circles, cv::HOUGH_GRADIENT, 1, 50,100,25,18,55);

/*    cv::namedWindow("debug");
    cv::createTrackbar("p1", "debug", nullptr, 200);
    cv::createTrackbar("p2", "debug", nullptr, 50);
    cv::createTrackbar("r_min", "debug", nullptr, 50);
    cv::createTrackbar("r_max", "debug", nullptr, 100);
*/

    for (size_t i = 0; i < circles.size(); i++) {
        cv::Point yuanxin(circles[i][0],circles[i][1]);
        int radium = circles[i][2];
        cv::circle(coins, yuanxin, radium, cv::Scalar(255,0,255),4);

        cv::Rect roi(yuanxin.x - radium,yuanxin.y - radium,2*radium,2*radium);
        cv::Mat coin = img(roi).clone();
        std::ostringstream str;
        str << "output/part1_coin_" << std::setw(2) << (i+1) << ".png";
        cv::imwrite(str.str(), coin);
        cv::imshow("co",coin);
        cv::waitKey(30);
    }

/*    param1 = cv::getTrackbarPos("p1", "debug");
    param2 = cv::getTrackbarPos("p2", "debug");
    minradium = cv::getTrackbarPos("r_min", "debug");
    maxradium = cv::getTrackbarPos("r_max", "debug");
*/

    std::cout << circles.size() << std::endl;
    cv::imshow("coins",coins);
    cv::imwrite("output/coins_result.png", coins);
    cv::waitKey(0);
    return 0;
}