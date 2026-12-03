#ifndef _CVRSG_KONGZI_EDGE_H
#define _CVRSG_KONGZI_EDGE_H

#include "opencv.hpp"

namespace cvrsg
{
    namespace kongzi
    {
        namespace edge
        {
            int getDirection(float angle /* 0 - 2Pi */);
            int canny2023Autumn(std::string path, float th_high, float th_low);










            

            namespace lesson
            {
                int canny_2022spring(std::string path, float tHigh, float tLow);
                int canny_2023spring(std::string path, float th_high, float th_low);

                
            }

            // std::vector<cv::Point> regionGrow(const cv::Mat &image, cv::Mat &mask, cv::Point seed);
            // void nonMaxSuppression(cv::Mat &magnitude, const cv::Mat &angle);

            // void edgeThresholdHighLow(cv::Mat &magnitude, cv::Mat &edgeWeakStrong, float tHigh, float tLow);

            // void connectWeakToStrong(cv::Mat &magnitude, cv::Mat &edgeWeakStrong);

            int canny(std::string path, float tHigh, float tLow);

            int DoG(const std::string path, int ksize = 15);
            int LoG(std::string path);

            void zeroCrossing(const cv::Mat &src, const cv::Mat &LOGImage, cv::Mat &edgeImage);
            void ZeroCrossingDetection(const cv::Mat& src, const cv::Mat& grident2order, cv::Mat& dst, uchar th = 60);

        }
    }
}

#endif //_CVRSG_KONGZI_EDGE_H