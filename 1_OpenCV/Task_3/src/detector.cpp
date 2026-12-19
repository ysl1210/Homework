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

//定义灯条的属性
typedef struct{
    int color;
    cv::Point2f top;
    cv::Point2f bottom;
    cv::Point2f mid;
    float length;
    float width;
    double angle;
    bool islight;
} Lights;


//用于颜色判断
enum color{
    WRONG,//0
    RED,//1
    BLUE//2
};

//灯条配对
typedef struct{
    int one;
    int two;
} LightsPair;

//颜色判断
color Color_check(const cv::Mat& img,
                  const std::vector<cv::Point>& contour)
{
    cv::Rect roi = cv::boundingRect(contour);
    roi &= cv::Rect(0, 0, img.cols, img.rows);

    if (roi.empty()) {
        return color::WRONG;
    }

    std::vector<std::vector<cv::Point>> shifted(1);
    shifted[0].reserve(contour.size());

    for (const auto& p : contour) {
        shifted[0].push_back(p - roi.tl());
    }

    cv::Mat mask = cv::Mat::zeros(roi.size(), CV_8UC1);
    cv::drawContours(mask, shifted, 0,
                     cv::Scalar(255), cv::FILLED);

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



//预处理
    cv::Mat Preexcuss(cv::Mat &img){
    cv::Mat img_gray,binnary,mask;   
    cv::cvtColor(img, img_gray, cv::COLOR_BGR2GRAY);
    cv::inRange(img_gray, cv::Scalar(100), cv::Scalar(255),mask);
    return mask;
    }

//确定灯条轮廓
    std::vector<std::vector<cv::Point>> Findlightcou(cv::Mat &img,cv::Mat &img_){
        std::vector<std::vector<cv::Point>> contours;
        std::vector<cv::Vec4i> hierarchy;
        cv::findContours(img,contours,hierarchy,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);
    //    for (int i = 0; i < contours.size(); i++) {
    //        int area = cv::contourArea(contours[i]);
    //        std::cout << area << std::endl;
    //    }
        return contours;
    }

//角点排序
    std::vector<cv::Point2f> order(cv::RotatedRect &r);

//确定灯条属性
    std::vector<Lights> Findlight(cv::Mat &img,std::vector<std::vector<cv::Point>>& contours){
        std::vector<cv::RotatedRect> rects;
        std::vector<std::vector<cv::Point2f>> ordered_conners;
        std::vector<Lights> lights;

        for (auto i:contours) {
            if (cv::contourArea(i) <= 400) {
                continue;
            }

            Lights light{};
            light.color = Color_check(img, i);
            if (light.color == WRONG) {
                continue;
            }
        
            cv::RotatedRect re = cv::minAreaRect(i);
            std::vector<cv::Point2f> conner(4);
            std::vector<cv::Point2f> ordered_conner = order(re);
            light.top = (ordered_conner[0] + ordered_conner[1]) * 0.5f;
            light.bottom = (ordered_conner[2] + ordered_conner[3]) * 0.5f;
            light.mid =re.center;
            light.length = (float)cv::norm(light.bottom - light.top);
            light.width  = (float)cv::norm(ordered_conner[0] - ordered_conner[1]);
            light.angle =std::atan2(std::fabs(light.top.x - light.bottom.x),std::fabs(light.top.y - light.bottom.y)) * 180.0 / CV_PI;
            float l_w = light.length/light.width;
            if (l_w > 2.0f && l_w <= 10.0f && light.angle < 30.0) {
                light.islight = true;
            }
            else {
                light.islight = false;
            }
            if (light.islight == false) {
                continue;
            }
            re.points(conner.data());
            rects.push_back(re);
            lights.push_back(light);         
        
    }
    //for (int m = 0; m < ordered_conners.size(); m++) {//检验角点个数是否正确
    //            for(int n = 0;n < 4;n++){
    //                std::cout << ordered_conners[m][n] << std::endl;
    //            }
    //        }
        return lights;
    }

typedef struct{
    std::array<cv::Point2f, 4> conners;
    cv::Point2f center;
    bool isArmor;
} Armor;

//判断两灯条间是否有第三根灯条
bool Check_containlight(std::vector<Lights> &lights,int i,int j){
    std::vector<cv::Point2f> conners = {lights[i].top,lights[j].top,lights[i].bottom,lights[j].bottom};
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

std::vector<LightsPair> MatchLights(std::vector<Lights> &lights,color target){
    std::vector<LightsPair> pairs;
    for (int i = 0; i < lights.size(); i++) {
        if (lights[i].islight == false) {
            continue;
        }
        if (lights[i].color != target) {
            continue;
        }
        for (int j = i+1; j < lights.size(); j++) {
            if (lights[j].islight ==false) {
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


Armor IsArmor(std::vector<Lights> &lights,LightsPair &pair){
    Armor armor;
        if (MIN(lights[pair.one].length,lights[pair.two].length)/MAX(lights[pair.one].length, lights[pair.two].length) > 0.7) {
            armor.isArmor = false;
        }
        if (lights[pair.one].angle > 35.0f || lights[pair.two].angle > 35.0f) {
            armor.isArmor = false;
        }
        armor.center = (lights[pair.one].mid + lights[pair.two].mid)/2.0f;
        armor.conners[0] = lights[pair.one].top;
        armor.conners[1] = lights[pair.one].bottom;
        armor.conners[2] = lights[pair.two].top;
        armor.conners[3] = lights[pair.two].bottom;

        cv::RotatedRect r = cv::minAreaRect(armor.conners);
        std::vector<cv::Point2f> po = order(r);
        armor.conners[0] = po[2];
        armor.conners[1] = po[0];
        armor.conners[2] = po[1];
        armor.conners[3] = po[3];
    
        return armor;
}

int main(){
    cv::Mat img = cv::imread("imgs/red_tilted_left.png");
    std::vector<Armor> armors;
    cv::Mat mask_ = img.clone();
    color target = BLUE;
    std::vector<Lights> lights;
    cv::VideoCapture cap("videos/armor.avi");
    cv::Mat frame;

    while (cap.read(frame)) {
        if (frame.empty()) {
            break;
        }
        cv::Mat mask = Preexcuss(frame);
        std::vector<std::vector<cv::Point>> contours = Findlightcou(mask,mask_);
        std::vector<LightsPair> pairs = MatchLights(lights, target);
        lights = Findlight(frame,contours);
        for (int i = 0; i < pairs.size(); i++) {//把构成一对灯条的顶点和底点传
            if (pairs.size() == 0) {
                continue;
            }
                Armor armor = IsArmor(lights, pairs[i]);
                if (armor.isArmor  == false) {
                    continue;
                }
                armors.push_back(armor);
                cv::circle(frame, lights[pairs[i].one].top, 3, cv::Scalar(255,0,255),cv::FILLED);
                cv::circle(frame, lights[pairs[i].one].mid, 3, cv::Scalar(255,0,255),cv::FILLED);
                cv::circle(frame, lights[pairs[i].one].bottom, 3, cv::Scalar(255,0,255),cv::FILLED);
                cv::circle(frame, lights[pairs[i].two].top, 3, cv::Scalar(255,0,255),cv::FILLED);
                cv::circle(frame, lights[pairs[i].two].mid, 3, cv::Scalar(255,0,255),cv::FILLED);
                cv::circle(frame, lights[pairs[i].two].bottom, 3, cv::Scalar(255,0,255),cv::FILLED);
                cv::circle(frame, armor.center, 3, cv::Scalar(255,0,255),cv::FILLED);
                cv::line(frame, lights[pairs[i].one].top, lights[pairs[i].two].top, cv::Scalar(0,0,255));
                cv::line(frame, lights[pairs[i].one].bottom, lights[pairs[i].two].bottom, cv::Scalar(0,0,255));
                cv::line(frame, lights[pairs[i].one].top, lights[pairs[i].one].bottom, cv::Scalar(0,0,255));
                cv::line(frame, lights[pairs[i].two].top, lights[pairs[i].two].bottom, cv::Scalar(0,0,255));
        }//为当前一帧的画面中配对的灯条确定的装甲板画线
        pairs.clear();
    cv::imshow("thre",mask);
    cv::imshow("jiao",frame);
    if (cv::waitKey(10) == 27) {
        break;
    }
    
    }
}
//实现
std::vector<cv::Point2f> order(cv::RotatedRect &r){
    std::vector<cv::Point2f> pte(4);
    r.points(pte.data());
    cv::Point2f v1 = pte[1] - pte[0];
    cv::Point2f v2 = pte[2] - pte[1];//求相邻向量

    float l1 = cv::norm(v1);
    float l2 = cv::norm(v2);
    cv::Point2f longside;
    cv::Point2f shortside;
    if (l1 > l2) {
        longside = v1;
        shortside = v2;
    }
    else {
        longside = v2;
        shortside = v1;
    }
     //规定长轴向下，短轴向右
    if (longside.y < 0)  longside = -longside;
    if (shortside.x < 0) shortside = -shortside;

    std::vector<cv::Point2f> ordered(4);//左上，右上，左下，右下

    for (auto i : pte) {
        cv::Point2f d = i - r.center;

        float l = d.dot(longside);
        float w = d.dot(shortside);

        if (l < 0 && w < 0) {
            ordered[0] = i;
        }
        else if (l < 0 && w > 0) {
            ordered[1] = i;
        }
        else if (l > 0 && w < 0) {
            ordered[2] = i;
        }
        else {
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