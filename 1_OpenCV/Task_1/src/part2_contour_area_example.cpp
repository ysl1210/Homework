#include <opencv2/imgcodecs.hpp>
#include <opencv2/opencv.hpp>
#include <ostream>
#include <string>
#include <vector>

void Getcontors(cv::Mat imgblur,cv::Mat img,float shapes_area_min,float shapes_area_max){
    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hire;
    double area;

    cv::findContours(imgblur, contours,hire,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);
    
    for (int i = 0; i < contours.size();i++) {
        area = cv::contourArea(contours[i]);
        if (area < shapes_area_min || area > shapes_area_max) {
            continue;
        }
        cv::drawContours(img, contours, i, cv::Scalar(0,0,255));
        cv::Rect box = cv::boundingRect(contours[i]);
        int x = box.x;
        int y = box.y;
        std::string text = cv::format("%.0f",area);
        cv::putText(img, text, cv::Point(x,y), cv::FONT_HERSHEY_SIMPLEX,0.6,cv::Scalar(0, 0, 0),3,cv::LINE_AA);
    }
    
}
int main(){
    int min,max;
    cv::Mat imggray,imgblur,imgthre;
    cv::Mat img = cv::imread("input/shapes.png");
    cv::cvtColor(img, imggray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(imggray, imgblur, cv::Size(9,9), 2);
    cv::threshold(imgblur, imgthre, 235, 230, cv::THRESH_BINARY_INV);
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(11, 11));
    cv::Mat kernal = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
    cv::erode(imgthre, imgthre, kernel);
    cv::dilate(imgthre, imgthre, kernal);

    double maxarea = img.rows * img.cols;

    cv::String win = "area";
    cv::namedWindow(win);
    cv::createTrackbar("areamin", win, nullptr, 100000);
    cv::createTrackbar("areamax", win, nullptr, maxarea);

    cv::setTrackbarPos("areamin", win, 0);
    cv::setTrackbarPos("areamax", win, maxarea);


    while (true) {
    float max_area = cv::getTrackbarPos("areamax", win);
    float min_area = cv::getTrackbarPos("areamin", win);
    cv::Mat canvas = img.clone();
    Getcontors(imgthre, canvas, min_area, max_area);
    cv::imshow("img", canvas);
    cv::imwrite("output/part2_contour_area_example.png", canvas);
    int key = cv::waitKey(30);
    if (key == 'q') {
        break;
    }
}
    return 0;
}