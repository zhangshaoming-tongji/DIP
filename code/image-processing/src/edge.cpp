#include "edge.h"

#include <iostream>
#include <vector>
#include <string>

#include "opencv.hpp"

#include "utilities.h"
#include "drawing.h"

#include "convolution.h"

#define __SHOW_WEAK_EDGE_CONN_PROCEDURE 0

namespace cvrsg
{
    namespace kongzi
    {
        namespace edge
        {
            enum GRAD_DIRECTION
            {
                EAST = 0,
                NORTH,
                EAST_NORTH,
                WEST_NORTH
            };

            enum EDGE_TYPE
            {
                NOT_EDGE = 0,
                WEAK_EDGE,
                STRONG_EDGE
            };

            void angleToDirection(const cv::Mat &grad_rad, cv::Mat &grad_direction)
            {
                grad_direction = cv::Mat::zeros(grad_rad.size(), CV_8UC1);
                
                float unit_rad = CV_PI/8;

                for (int row = 0; row < grad_rad.rows; row++)
                {
                    for (int col = 0; col < grad_rad.cols; col++)
                    {
                        //angle_rad in [0, 2*pi)
                        float angle_rad = grad_rad.at<float>(row, col);
                        
                        int direction;

                        if ( angle_rad > 15 * unit_rad || angle_rad <= unit_rad)
                            direction = EAST;
                        if (angle_rad > unit_rad && angle_rad <= 3 * unit_rad)
                            direction = EAST_NORTH;
                        if (angle_rad > 3 * unit_rad && angle_rad <= 5 * unit_rad)
                            direction = NORTH;
                        if (angle_rad > 5 * unit_rad && angle_rad <= 7 * unit_rad)
                            direction = WEST_NORTH;

                        if (angle_rad > 7 * unit_rad && angle_rad <= 9 * unit_rad)
                            direction = EAST;
                        if (angle_rad > 9 * unit_rad && angle_rad <= 11 * unit_rad)
                            direction = EAST_NORTH;
                        if (angle_rad > 11 * unit_rad && angle_rad <= 13 * unit_rad)
                            direction = NORTH;
                        if (angle_rad > 13 * unit_rad && angle_rad <= 15 * unit_rad)
                            direction = WEST_NORTH;

                        grad_direction.at<uchar>(row, col) = direction;
                    }
                }
            }

            void nonLocalMaxSuppresson(
                const cv::Mat &grad_direction,
                const cv::Mat &grad_mag,
                cv::Mat &grad_mag_nms)
            {

                grad_mag_nms = grad_mag.clone();

                for (int row = 1; row < grad_mag.rows-1; row++)
                {
                    for(int col= 1; col < grad_mag.cols-1; col++)
                    {
                        //row col 
                        float mag_curr = grad_mag.at<float>(row, col);
                        float mag_prev, mag_next;

                        int direction = grad_direction.at<uchar>(row, col);

                        switch (direction)
                        {
                        case EAST:
                            mag_prev = grad_mag.at<float>(row, col - 1);
                            mag_next = grad_mag.at<float>(row, col + 1);
                            break;
                        case WEST_NORTH:
                            mag_prev = grad_mag.at<float>(row - 1, col + 1);
                            mag_next = grad_mag.at<float>(row + 1, col - 1);
                            break;
                        case NORTH:
                            mag_prev = grad_mag.at<float>(row - 1, col);
                            mag_next = grad_mag.at<float>(row + 1, col);
                            break;
                        case EAST_NORTH:
                            mag_prev = grad_mag.at<float>(row - 1, col - 1);
                            mag_next = grad_mag.at<float>(row + 1, col + 1);
                            break;
                        }

                        if(mag_curr <= mag_prev || mag_curr <= mag_next)
                            grad_mag_nms.at<float>(row, col) = 0;


                    }
                }
            }

            // void classifyLocalMax(const cv::Mat &grad_mag_nms, cv::Mat &edges, int th_high, int th_low)
            // {
            //     for (int row = 0; row < grad_mag_nms.rows; row++)
            //     {
            //         for (int col = 0; col < grad_mag_nms.cols; col++)
            //         {
            //             float mag = grad_mag_nms.at<float>(row, col);

            //             int edge_type = EDGE_TYPE::NOTEDGE;
            //             if(mag >= th_high)
            //                 edge_type = EDGE_TYPE::STRONG;
            //             else if( mag >= th_low)
            //                 edge_type = EDGE_TYPE::WEAK;
                        
            //              edges.at<uchar>(row, col) = edge_type;

            //         }
            //     }
            // }

            // typedef std::vector<cv::Point> Edge;

            // void searchConnectedEdge(const cv::Mat& edges, const cv::Point seed, cv::Mat& scan_flag, Edge& curr_edge)
            // {
            //     curr_edge.push_back(seed);
            //     scan_flag.at<uchar>(seed) = 1;

            //     int pixel_index = 0;
            //     while (pixel_index < curr_edge.size())
            //     {
            //         cv::Point curr_seed = curr_edge[pixel_index];

            //         // greedy
            //         for (int row = -1; row <= 1; row++)
            //         {
            //             for (int col = -1; col <= 1; col++)
            //             {
            //                 if(row ==0 && col ==0)
            //                     continue;

            //                 cv::Point curr_pos = curr_seed + cv::Point(col, row);
                            
            //                 if( scan_flag.at<uchar>(curr_pos) > 0)
            //                     continue; 

                            
            //                 int edge_type = edges.at<uchar>(curr_pos);
            //                 if (edge_type == EDGE_TYPE::WEAK )
            //                 {
            //                     curr_edge.push_back(curr_pos);
            //                     scan_flag.at<uchar>(curr_pos) = 1;
            //                 }
            //             }
            //         }

            //         pixel_index++;
            //     }
            // }

            // void findWeakEdges(const cv::Mat& edges, std::vector<Edge>& weak_edges)
            // {
            //     cv::Mat scan_flag = cv::Mat::zeros(edges.size(), CV_8UC1);

            //     for (int row = 0; row < edges.rows; row++)
            //     {
            //         for (int col = 0; col < edges.cols; col++)
            //         {

            //             if(edges.at<uchar>(row, col) != EDGE_TYPE::WEAK)
            //                 continue;

            //             if (scan_flag.at<uchar>(row, col) > 0)
            //                 continue;

            //             Edge weak_edge;
            //             searchConnectedEdge(edges, cv::Point(col, row),  scan_flag, weak_edge);
            //             weak_edges.push_back(weak_edge);

            //         }
            //     }
            // }

            // void selectGoodWeekEdge(const cv::Mat& edges, const std::vector<Edge>& weak_edges, cv::Mat& canny_edge, int th_len=20)
            // {
            //     canny_edge = edges.clone();

            //     cv::Mat image_toshow;
                
            //     for (int i = 0; i < weak_edges.size(); i++)
            //     {
            //         bool need_keep = false;
                    
            //         //long weak-edge
            //         if (weak_edges[i].size() > th_len)
            //         {
            //             need_keep = true;
            //         }
            //         else //short weak-edge
            //         {
            //             //if connected to strong edge?
            //             for (int pix_id = 0; pix_id < weak_edges[i].size(); pix_id++)
            //             {
            //                 int conn_strong = false;
            //                 for (int row = -1; row <= 1; row++)
            //                 {
            //                     for (int col = -1; col <= 1; col++)
            //                     {
            //                         cv::Point curr_id = weak_edges[i][pix_id] + cv::Point(col, row);
            //                         int edge_type = edges.at<uchar>(curr_id);
            //                         if (edge_type == EDGE_TYPE::STRONG)
            //                         {
            //                             conn_strong = true;
            //                             break;
            //                         }
            //                     }
            //                     if (conn_strong)
            //                         break;
            //                 }
            //                 if (conn_strong)
            //                 {
            //                     need_keep = true;
            //                     break;
            //                 }
            //             }
            //         }

            //         if(need_keep)
            //         {
            //             for (int pix_id = 0; pix_id < weak_edges[i].size(); pix_id++)
            //             {
            //                 cv::Point pos = weak_edges[i][pix_id];
            //                 canny_edge.at<uchar>( pos) = EDGE_TYPE::STRONG;
            //             }

            //             // cv::normalize(canny_edge, image_toshow, 0, 255, cv::NORM_MINMAX, CV_8UC1);
            //             // cv::applyColorMap(image_toshow, image_toshow, cv::COLORMAP_JET);
            //             // cv::imshow("canny", image_toshow);
            //             // cv::waitKey(0);
            //         }
            //     }

               
            // }

            // void showWeakEdges(const std::vector<Edge>& weak_edges, cv::Mat& image_toshow)
            // {
            //     for (int i = 0; i < weak_edges.size(); i++)
            //     {
            //         for (int pix_id = 0; pix_id < weak_edges[i].size(); pix_id++)
            //         {
            //             cv::Point pos = weak_edges[i][pix_id];
            //             image_toshow.at<uchar>(pos) = i+1;

            //         }
            //     }
            //     cv::applyColorMap(image_toshow, image_toshow, cv::COLORMAP_JET);
            //     cv::imshow("weak-edges", image_toshow);
            //     cv::waitKey(0);
            // }
            
            void classifyEdges(const cv::Mat& grad_mag_nms, cv::Mat& edges, int th_high, int th_low)
            {
                for(int row = 0; row < edges.rows; row++)
                {
                    for(int col=0; col < edges.cols; col++)
                    {
                        int mag = grad_mag_nms.at<float>(row, col);
                        uchar edge_type = EDGE_TYPE::NOT_EDGE;

                        if(mag > th_high)
                            edge_type = EDGE_TYPE::STRONG_EDGE;
                        else if( mag > th_low)
                            edge_type = EDGE_TYPE::WEAK_EDGE;

                        edges.at<uchar>(row, col) = edge_type;

                    }
                }
            }

            typedef std::vector<cv::Point> Edge;
            void searchWeakEdge(const cv::Mat &edges, cv::Point seed,
                                cv::Mat &scan_flags, Edge &edge)
            {
                edge.push_back(seed);
                scan_flags.at<uchar>(seed) = 1;

                int cursor = 0;
                while (cursor < edge.size())
                {
                    cv::Point cursor_pos = edge[cursor];

                    for (int row = -1; row <= 1; row++)
                    {
                        for (int col = -1; col <= 1; col++)
                        {
                            if (row == 0 && col == 0)
                                continue;

                            cv::Point search_pos = cursor_pos + cv::Point(col, row);

                            int edge_type = edges.at<uchar>(search_pos);
                            if (edge_type != EDGE_TYPE::WEAK_EDGE)
                                continue;

                            if (scan_flags.at<uchar>(search_pos) > 0)
                                continue;

                            edge.push_back(search_pos);
                            scan_flags.at<uchar>(search_pos) = 1;
                        }
                    }

                    cursor++;
                }
            
            
            }

            void findWeakEdges(const cv::Mat& edges, std::vector<Edge>& weak_edges)
            {
                cv::Mat scan_flags = cv::Mat::zeros(edges.size(), CV_8UC1);

                for (int row = 0; row < edges.rows; row++)
                {
                    for (int col = 0; col < edges.cols; col++)
                    {
                        if(scan_flags.at<uchar>(row, col) > 0)
                            continue;

                        int edge_type = edges.at<uchar>(row, col);
                        if(edge_type != EDGE_TYPE::WEAK_EDGE)
                            continue;

                        Edge edge;
                        searchWeakEdge(edges, cv::Point(col, row), scan_flags, edge);
                        weak_edges.push_back(edge);
                    }
                }
            }

            void selectGoodWeakEdges(const cv::Mat &edges, const std::vector<Edge> &weak_edges,
                                     cv::Mat &canny_edges, int th_length)
            {
                canny_edges = edges.clone();

                for (int edge_id = 0; edge_id < weak_edges.size(); edge_id++)
                {
                    bool need_to_keep = false;

                    if(weak_edges[edge_id].size() > th_length )
                        need_to_keep = true;
                    else
                    {
                        for (int pix_id = 0; pix_id < weak_edges[edge_id].size(); pix_id++)
                        {
                            for (int row = -1; row <= 1; row++)
                            {
                                for (int col = -1; col <= 1; col++)
                                {
                                    if (col == 0 && row == 0)
                                        continue;
                                    cv::Point center_pos = weak_edges[edge_id][pix_id];
                                    cv::Point search_pos = center_pos + cv::Point(col, row);

                                    int edge_type = edges.at<uchar>(search_pos);
                                    if (edge_type == EDGE_TYPE::STRONG_EDGE)
                                    {
                                        need_to_keep = true;
                                        break;
                                    }
                                }

                                if (need_to_keep)
                                    break;
                            }

                            if (need_to_keep)
                                break;
                        }
                    }

                    if(need_to_keep)
                    {
                        for (int pix_id = 0; pix_id < weak_edges[edge_id].size(); pix_id++)
                        {
                            cv::Point curr_pos = weak_edges.at(edge_id).at(pix_id);

                            canny_edges.at<uchar>(curr_pos) = EDGE_TYPE::STRONG_EDGE;

                        }
                    }
                
                }
            }

            int canny2023Autumn(std::string path, float th_high, float th_low)
            {
                cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);
                if (image.empty())
                {
                    std::cout << "Canny2023Autumn: reading file error!" << std::endl;
                    return -1;
                }

                cv::imshow("image", image);
                

                //convolution using gaussian kernel
                cv::Mat image_blur;
                cv::GaussianBlur(image, image_blur, cv::Size(11, 11), 0);
                cv::imshow("blured_image", image_blur);
                cv::waitKey(0);


                //calculat gradient
                cv::Mat grad_x, grad_y;
                cv::Sobel(image_blur, grad_x, CV_32F, 1, 0);
                cv::Sobel(image_blur, grad_y, CV_32F, 0, 1);

                cv::Mat image_toshow;
                cv::normalize(grad_x, image_toshow, 0,255, cv::NORM_MINMAX);
                image_toshow.convertTo(image_toshow, CV_8UC1);
                cv::imshow("grad_x", image_toshow);
                
                cv::normalize(grad_y, image_toshow, 0,255, cv::NORM_MINMAX);
                image_toshow.convertTo(image_toshow, CV_8UC1);
                cv::imshow("grad_y", image_toshow);
                cv::waitKey(0);

                //convert gx,gy -> magnitude and angle
                cv::Mat grad_mag = cv::Mat::zeros(image.size(), CV_32FC1);
                cv::Mat grad_rad = cv::Mat::zeros(image.size(), CV_32FC1);

                cv::cartToPolar(grad_x, grad_y, grad_mag, grad_rad);

                cv::normalize(grad_mag, image_toshow, 0,255, cv::NORM_MINMAX);
                image_toshow.convertTo(image_toshow, CV_8UC1);
                cv::imshow("mag", image_toshow);

                cv::normalize(grad_rad, image_toshow, 0, 255, cv::NORM_MINMAX, CV_8UC1);
                cv::applyColorMap(image_toshow, image_toshow, cv::COLORMAP_JET);
                cv::imshow("angle", image_toshow);
                cv::waitKey(0);

                cv::Mat grad_direction;

                //convert angle to direction
                angleToDirection(grad_rad, grad_direction);
                cv::normalize(grad_direction, image_toshow, 0, 255, cv::NORM_MINMAX, CV_8UC1);
                // cv::applyColorMap(image_toshow, image_toshow, cv::COLORMAP_JET);
                cv::imshow("direction", image_toshow);
                cv::waitKey(0);

                //find local maxima using direction and mag matrix
                cv::Mat grad_mag_nms;
                nonLocalMaxSuppresson(grad_direction, grad_mag, grad_mag_nms);

                cv::normalize(grad_mag_nms, image_toshow, 0,255, cv::NORM_MINMAX, CV_8UC1);
                cv::imshow("nms", image_toshow);
                cv::waitKey(0);

                // classify the edge to three types: Strong, Weak, Not-Edge
                cv::Mat edges = cv::Mat(grad_mag_nms.size(), CV_8UC1);
                if(th_low > th_high)
                {
                    int temp = th_high;
                    th_high = th_low;
                    th_low = temp;
                }
                classifyEdges(grad_mag_nms, edges, th_high, th_low);

                cv::normalize(edges, image_toshow, 0,255, cv::NORM_MINMAX, CV_8UC1);
                cv::applyColorMap(image_toshow, image_toshow, cv::COLORMAP_JET);
                cv::imshow("edges", image_toshow);
                cv::waitKey(0);

                //find all weak edges
                std::vector<Edge> weak_edges;
                findWeakEdges(edges, weak_edges);

                //Select weak-edges that are connected to strong ones.
                cv::Mat canny_edges;
                selectGoodWeakEdges(edges, weak_edges, canny_edges,20);

                cv::normalize(canny_edges, image_toshow, 0,255, cv::NORM_MINMAX, CV_8UC1);
                cv::applyColorMap(image_toshow, image_toshow, cv::COLORMAP_JET);
                cv::imshow("canny", image_toshow);
                cv::waitKey(0);

                canny_edges = canny_edges == EDGE_TYPE::STRONG_EDGE;
                std::cout << canny_edges << std::endl;
                cv::normalize(canny_edges, image_toshow, 0, 255, cv::NORM_MINMAX, CV_8UC1);
                cv::imshow("canny", image_toshow);
                cv::waitKey(0);
            }






            //     // Strong-Edge, Weak-Edge and Non-Edge
            //     if(th_high < th_low)
            //     {
            //         int temp = th_high;
            //         th_high = th_low;
            //         th_low = temp;
            //     }
            //     cv::Mat edges = cv::Mat(image.size(), CV_8UC1);
            //     classifyLocalMax(grad_mag_nms, edges, th_high, th_low);

            //     cv::normalize(edges, image_toshow, 0, 255, cv::NORM_MINMAX, CV_8UC1);
            //     cv::applyColorMap(image_toshow, image_toshow, cv::COLORMAP_JET);
            //     cv::imshow("edges", image_toshow);
            //     cv::waitKey(0);

            //     // find all connected weak-edge pixels
            //     std::vector<Edge> weak_edges;
            //     findWeakEdges(edges, weak_edges);
            //     std::cout << " Num of weak-edge: " << weak_edges.size() << std::endl;

            //     // Select high-quality weak-edge
            //     cv::Mat canny_edge = edges.clone();
            //     selectGoodWeekEdge(edges, weak_edges, canny_edge);

            //     cv::normalize(canny_edge, image_toshow, 0, 255, cv::NORM_MINMAX, CV_8UC1);
            //     cv::applyColorMap(image_toshow, image_toshow, cv::COLORMAP_JET);
            //     cv::imshow("canny", image_toshow);
            //     cv::waitKey(0);

            //     canny_edge = canny_edge == EDGE_TYPE::STRONG;
            //     cv::normalize(canny_edge, image_toshow, 0, 255, cv::NORM_MINMAX, CV_8UC1);
            //     cv::imshow("canny", image_toshow);
            //     cv::waitKey(0);
            // }

            //end of 2023 autumn


           

            int getDirection(float angle /* 0 - 2Pi */)
            {
                double pi = CV_PI;
                if (angle <= pi / 8 || angle > pi / 8 * 15)
                    return EAST;
                else if (angle > pi / 8 && angle <= pi / 8 * 3)
                    return EAST_NORTH;
                else if (angle > pi / 8 * 3 && angle <= pi / 8 * 5)
                    return NORTH;
                else if (angle > pi / 8 * 5 && angle <= pi / 8 * 7)
                    return WEST_NORTH;
                else if (angle > pi / 8 * 7 && angle <= pi / 8 * 9)
                    return EAST;
                else if (angle > pi / 8 * 9 && angle <= pi / 8 * 11)
                    return EAST_NORTH;
                else if (angle > pi / 8 * 11 && angle <= pi / 8 * 13)
                    return NORTH;
                else if (angle > pi / 8 * 13 && angle <= pi / 8 * 15)
                    return WEST_NORTH;
                else 
                    return -1;
            }
            bool isPosSafe(cv::Point pt, cv::Size imageSize)
            {
                if (pt.x < 0)
                    return false;
                if (pt.x > imageSize.width - 1)
                    return false;
                if (pt.y < 0)
                    return false;
                if (pt.y > imageSize.height - 1)
                    return false;
                return true;
            }

            // Mat mask(image.size(), CV_8UC1, Scalar(0));
            // Definite the 8-neighborhood
            const int NgbCount = 8;
            const cv::Point NgbOffset[NgbCount] = {
                cv::Point(-1, -1), cv::Point(0, -1), cv::Point(1, -1),
                cv::Point(-1, 0), cv::Point(1, 0),
                cv::Point(-1, 1), cv::Point(0, 1), cv::Point(1, 1)};

            enum PIXEL_STATE{NOT_SELECTED = 0, SELECTED = 255 };

            std::vector<cv::Point> regionGrow(const cv::Mat &image, cv::Mat &output_image, cv::Point seed, float max_diff)
            {
                // Termination condition, 最大灰度差
                // uchar max_diff = 1;

                // create container of all connected pixels
                std::vector<cv::Point> conn_pixels;
                conn_pixels.push_back(seed);
                output_image.at<uchar>(seed) = SELECTED; // has been scanned

                // search all seeds
                int curr_index = 0;
                while (curr_index < conn_pixels.size())
                {
                    cv::Point cur_pos = conn_pixels[curr_index];

                    uchar curr_gray = image.at<uchar>(cur_pos);

                    for (int k = 0; k < NgbCount; k++)
                    {
                        cv::Point ngb_pos = cur_pos + NgbOffset[k];

                        if (!isPosSafe(ngb_pos, image.size()))
                            continue;

                        uchar ngb_gray = image.at<uchar>(ngb_pos);

                        if (abs(curr_gray - ngb_gray) < max_diff &&
                            output_image.at<uchar>(ngb_pos) == NOT_SELECTED)
                        {
                            conn_pixels.push_back(ngb_pos);
                            output_image.at<uchar>(ngb_pos) = SELECTED;
                        }
                    }
                    curr_index++;
                }
                return conn_pixels;
            }
            
            void nonMaxSuppression(cv::Mat &magnitude, const cv::Mat &angle)
            {
                cv::Mat mag_clone = magnitude.clone();

                for (int row = 1; row < magnitude.rows - 1; row++)
                {
                    for (int col = 1; col < magnitude.cols - 1; col++)
                    {
                        float angle_curr = angle.at<float>(row, col);

                        //
                        int direction = getDirection(angle_curr);
                        cv::Point prev_id, next_id;

                        switch (direction)
                        {
                        case EAST:
                            prev_id = cv::Point(col - 1, row);
                            next_id = cv::Point(col + 1, row);
                            break;
                        case NORTH:
                            prev_id = cv::Point(col, row - 1);
                            next_id = cv::Point(col, row + 1);
                            break;
                        case WEST_NORTH:
                            prev_id = cv::Point(col + 1, row - 1);
                            next_id = cv::Point(col - 1, row + 1);
                            break;
                        case EAST_NORTH:
                            prev_id = cv::Point(col - 1, row - 1);
                            next_id = cv::Point(col + 1, row + 1);
                            break;
                        }

                        float mag_curr = mag_clone.at<float>(row, col);
                        float mag_prev = mag_clone.at<float>(prev_id);
                        float mag_next = mag_clone.at<float>(next_id);
                        
                        if (mag_curr <= mag_prev || mag_curr <= mag_next)
                            magnitude.at<float>(row, col) = 0;
                    }
                }
            }

            void nonMaxSuppression1(cv::Mat &magnitude, const cv::Mat &angle)
            {
                cv::Mat mag_clone = magnitude.clone();

                for (int i = 1; i < magnitude.rows - 1; i++)
                {
                    for (int j = 1; j < magnitude.cols - 1; j++)
                    {
                        float M = magnitude.at<float>(i, j);
                        float A = angle.at<float>(i, j);

                        //
                        int direction = getDirection(A);
                        switch (direction)
                        {
                        case EAST:

                            if (mag_clone.at<float>(i, j) <= mag_clone.at<float>(i, j + 1))
                            {
                                magnitude.at<float>(i, j) = 0;
                                break;
                            }
                            if (mag_clone.at<float>(i, j) <= mag_clone.at<float>(i, j - 1))
                            {
                                magnitude.at<float>(i, j) = 0;
                                break;
                            } //*/
                            break;
                        case NORTH:

                            if (mag_clone.at<float>(i, j) <= mag_clone.at<float>(i + 1, j))
                            {
                                magnitude.at<float>(i, j) = 0;
                                break;
                            }
                            if (mag_clone.at<float>(i, j) <= mag_clone.at<float>(i - 1, j))
                            {
                                magnitude.at<float>(i, j) = 0;
                                break;
                            } //*/
                            break;
                        case EAST_NORTH:

                            if (mag_clone.at<float>(i, j) <= mag_clone.at<float>(i - 1, j + 1))
                            {
                                magnitude.at<float>(i, j) = 0;
                                break;
                            }
                            if (mag_clone.at<float>(i, j) <= mag_clone.at<float>(i + 1, j - 1))
                            {
                                magnitude.at<float>(i, j) = 0;
                                break;
                            } //*/
                            break;
                        case WEST_NORTH:

                            if (mag_clone.at<float>(i, j) <= mag_clone.at<float>(i - 1, j - 1))
                            {
                                magnitude.at<float>(i, j) = 0;
                                break;
                            }
                            if (mag_clone.at<float>(i, j) <= mag_clone.at<float>(i + 1, j + 1))
                            {
                                magnitude.at<float>(i, j) = 0;
                                break;
                            } //*/
                            break;
                        }
                    }
                }
            }

            void edgeThresholdHighLow(cv::Mat &magnitude, cv::Mat &all_edges, float th_higher, float th_lower)
            {
                for (int i = 0; i < magnitude.rows; i++)
                    for (int j = 0; j < magnitude.cols; j++)
                    {
                        if (magnitude.at<float>(i, j) > th_higher)
                        {
                            magnitude.at<float>(i, j) = 255;
                            // find a pixel of strong edge
                            all_edges.at<uchar>(i, j) = STRONG_EDGE;
                        }
                        else if (magnitude.at<float>(i, j) > th_lower)
                        {
                            magnitude.at<float>(i, j) = 0;
                            // find a pixel of weak edge
                            all_edges.at<uchar>(i, j) = WEAK_EDGE;
                        }
                        else
                        {
                            //// find a pixel of non-edge
                            magnitude.at<float>(i, j) = 0;
                            all_edges.at<uchar>(i, j) = NOT_EDGE;
                        }
                    }
            }

            void connectWeakToStrong(cv::Mat &magnitude, cv::Mat &all_edges)
            {
                magnitude.convertTo(magnitude, CV_8UC1);

                // create a image to show the result
                cv::Mat weak_conn_to_strong = magnitude.clone();
                cv::cvtColor(weak_conn_to_strong, weak_conn_to_strong, cv::COLOR_GRAY2RGB);

                // create a Mat to mark the state of pixels, has been scanned or not
                cv::Mat weak_edge_scanned = cv::Mat::zeros(magnitude.size(), CV_8U);

                for (int row = 0; row < magnitude.rows; row++)
                    for (int col = 0; col < magnitude.cols; col++)
                    {
                        cv::Point pt(col, row);
                        
                        if (all_edges.at<uchar>(pt) == WEAK_EDGE &&
                            weak_edge_scanned.at<uchar>(pt) == NOT_SELECTED)
                        {
                            // set the initial state to false (DO NOT Connect)
                            bool connected = false;

                            // find all pixels connected to current pixel, i.e. a piece of weak edge
                            std::vector<cv::Point> weak_edge =
                                regionGrow(all_edges, weak_edge_scanned, pt, 1.0);

                            // check all pixels of the weak edge
                            for (int k = 0; k < weak_edge.size(); k++)
                            {
                                cv::Point weak_edge_pos = weak_edge.at(k);
                                for (int m = -1; m <= 1; m++)
                                {
                                    for (int n = -1; n <= 1; n++)
                                    {
                                        cv::Point curr_pos(weak_edge_pos.x + m, weak_edge_pos.y + n);
                                        if (!isPosSafe(curr_pos, all_edges.size()))
                                            continue;

                                        if (all_edges.at<uchar>(curr_pos) == STRONG_EDGE)
                                        {
                                            connected = true;
                                            break;
                                        }
                                    }
                                    if (connected)
                                        break;
                                }
                                
                                if (connected)
                                    break;
                            }

                            // find a strong-edge pixel nearby, connect curr weakedge to strong edge
                            cv::Vec3b color(255, 255, 0);
                            if (connected)
                            {
                                for (int k = 0; k < weak_edge.size(); k++)
                                {
                                    magnitude.at<uchar>(weak_edge.at(k)) = 255;
                                    weak_conn_to_strong.at<cv::Vec3b>(weak_edge.at(k)) = color;
                                }
                            }

                            cv::imshow("Weak Edge", weak_edge_scanned);
                            cv::imshow("Weak Connected", weak_conn_to_strong);
#if __SHOW_WEAK_EDGE_CONN_PROCEDURE
                            cv::waitKey(0);
#endif
                        }
                    }
            }

            namespace lesson
            {
                enum DIRECTION{HORIZONTAL = 0, VERTICAL, DIAGNOL, ANTI_DIAGNAL};

                


                
                int angleToDirection(float angle_rad)
                {
                    //TO BE DONE

                    return -1;
                }

                void findLocalMixima(const cv::Mat& mag_mat, const cv::Mat& angle_rad_mat, cv::Mat& mag_maxima)
                {
                    mag_maxima = cv::Mat::zeros(mag_mat.size(), CV_32FC1);

                    int ksize = 3;
                    for (int row=0; row < mag_mat.rows; row++)
                    {
                        for (int col=0; col < mag_mat.cols; col++)
                        {

                            cv::Point pt(col, row);

                            float angle_rad = angle_rad_mat.at<float>(pt);
                            int direction = angleToDirection(angle_rad);
                           
                            float pixel_prev, pixel_curr, pixel_next;
                            pixel_curr = mag_mat.at<float>(pt);

                            bool is_maxima = true;
                            switch (direction)
                            {
                            case HORIZONTAL:
                                pixel_prev = mag_mat.at<float>(row, col - 1);
                                pixel_next = mag_mat.at<float>(row, col + 1);
                                if(pixel_curr < pixel_prev)
                                {
                                    is_maxima = false;
                                    break;
                                }
                                if(pixel_curr < pixel_next)
                                {
                                    is_maxima = false;
                                    break;
                                }
                                break;
                            case VERTICAL:
                                break;
                            case DIAGNOL:
                                break;
                            case ANTI_DIAGNAL:
                                break;
                            default:
                                break;
                            }

                            if(is_maxima)
                            {
                                mag_maxima.at<float>(row, col) = pixel_curr;
                            }
                        }//end of loop in rows

                    }
                }

                void classifyEdge(const cv::Mat& mag_maxima, int th_high, int th_low, cv::Mat& edge_state )
                {

                }

                void connectWeakEdge2Strong(const cv::Mat& edge_state, cv::Mat& canny_result)
                {

                }

                int canny_2022spring(std::string path, float th_high, float th_low)
                {
                    cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);

                    cv::imshow("image", image);
                    cv::waitKey(0);

                    // gaussian blur
                    cv::GaussianBlur(image, image, cv::Size(3, 3), 0);

                    // compute gradients
                    cv::Mat gx, gy;
                    cv::Sobel(image, gx, CV_32F, 1, 0);
                    cv::Sobel(image, gy, CV_32F, 0, 1);

                    cv::Mat mag_mat, angle_rad_mat; // angle matrix is radian
                    cv::cartToPolar(gx, gy, mag_mat, angle_rad_mat);

                    // find local mixima in the direction of angle
                    cv::Mat mag_maxima;
                    findLocalMixima(mag_mat, angle_rad_mat,mag_maxima);

                    //find strong-, weak- and non-edge using the higher- and lower-threshold
                    cv::Mat edge_state;
                    classifyEdge(mag_maxima, th_high, th_low,edge_state );

                    //connect weak edge to strong ones
                    cv::Mat canny_result;
                    connectWeakEdge2Strong(edge_state, canny_result);

                    //show result
                    cv::imshow("canny", canny_result);
                    cv::waitKey(0);


                    return 0;

                }
            }







            int canny(std::string path, float th_higher, float th_lower)
            {
                cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);
                if (image.empty())
                {
                    std::cout << "Reading file failed!" << std::endl;
                    return -1;
                }
                cv::imshow("Image", image);
                cv::waitKey(0);

                // Gauss blur
                cv::GaussianBlur(image, image, cv::Size(3, 3), 0);

                // compute gradients
                cv::Mat gradX, gradY;
                cv::Sobel(image, gradX, CV_32F, 1, 0);
                cv::Sobel(image, gradY, CV_32F, 0, 1);

                // compute mode and angle of gradients
                cv::Mat magnitude = cv::Mat::zeros(image.size(), CV_32F);  
                cv::Mat angle = magnitude.clone();

                cv::cartToPolar(gradX, gradY, magnitude, angle);

                // show result
                cv::Mat imageMag, imageAngle;
                cv::normalize(magnitude, imageMag, 0, 255, cv::NORM_MINMAX, CV_8UC1);
                cv::normalize(angle, imageAngle, 0, 255, cv::NORM_MINMAX, CV_8UC1);
                cv::applyColorMap(imageAngle, imageAngle, cv::COLORMAP_JET);
                cv::imshow("magnitude", imageMag);
                cv::imshow("angle", imageAngle);
                cv::waitKey(0);

                // remove non-local-maxima from the magnitude image
                nonMaxSuppression(magnitude, angle);
                cv::normalize(magnitude, imageMag, 0, 255, cv::NORM_MINMAX, CV_8UC1);
                cv::imshow("NMS", imageMag);
                cv::waitKey(0);

                // angle.release();

                // compute strong- and weak-edges
                if (th_higher < th_lower)
                    std::swap(th_higher, th_lower);

                cv::Mat all_edges = cv::Mat::zeros(image.size(), CV_8U);
                edgeThresholdHighLow(magnitude, all_edges, th_higher, th_lower);

                // connect a part of the weak-edges to the strong ones nearby
                connectWeakToStrong(magnitude, all_edges);
                cv::imshow("canny", magnitude);
                cv::waitKey(0);

                return 0;
            }

            float getDefaultSigma(int ksize)
			{
				return 0.3 * ((ksize - 1) * 0.5 - 1) + 0.8;
			}
            
            cv::Mat getGaussianKernel2D(int size, double sigma)
			{
				using namespace cv;
				using namespace std;

				Mat kernelX = cv::getGaussianKernel(size, sigma);
				// cvrsg::common::Utilities::PrintMatrix<double>(kernelX);
				cout << kernelX << endl
					 << endl
					 << endl;

				Mat kernelY = cv::getGaussianKernel(size, sigma);
				// Mat kernelY = kernelX.clone();
				// cvrsg::common::Utilities::PrintMatrix<double>(kernelY.t());
				cout << kernelY.t() << endl
					 << endl
					 << endl;

				Mat kernelG = kernelX * kernelY.t();

				// cvrsg::common::Utilities::PrintMatrix<double>(kernelG);
				cout << kernelG << endl
					 << endl
					 << endl;
				return kernelG;
			}

            int DoG(const std::string path, int ksize)
            {
                using namespace cv;
                using namespace std;

                cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);
                if (image.empty())
                {
                    std::cout << "Reading file failed!" << std::endl;
                    return -1;
                }
                resize(image, image, image.size() * 1);
                cv::imshow("Image", image);
                cv::waitKey(0);

                // construct and show kernel DOG
                //  int ksize = 15; //sigma = 0.3*((ksize-1)*0.5 - 1) + 0.8

                float sigma1 = getDefaultSigma(ksize) * 1.5;
                Mat kernelG1 = getGaussianKernel2D(ksize, sigma1);//2.1);

                cvrsg::common::Drawing::VisualizeMatrix(kernelG1, "Gaussian1", 128.0 / ksize);

                float sigma2 = getDefaultSigma(ksize)  ;
                Mat kernelG2 = getGaussianKernel2D(ksize, sigma2);//2.0);
                cvrsg::common::Drawing::VisualizeMatrix(kernelG2, "Gaussian2", 128.0 / ksize);


                Mat kernelDOG = kernelG1 - kernelG2;

                std::cout << "DOG: " << std::endl;
                std::cout << kernelDOG << std::endl;
                cvrsg::common::Drawing::VisualizeMatrix(kernelDOG, "DOG-kernel", 128.0 / ksize);

                // filter image using DOG kernel
                Mat gImage1, gImage2;
                cv::filter2D(image, gImage1, CV_32F, kernelG1);
                cv::filter2D(image, gImage2, CV_32F, kernelG2);

                Mat dogImage = gImage1 - gImage2;

                Mat dogImage8U = dogImage.clone();

                cv::normalize(dogImage8U, dogImage8U, 0, 255, cv::NORM_MINMAX);
                dogImage8U.convertTo(dogImage8U, CV_8U);

                imshow("DOG", dogImage8U);
                waitKey(0);

                // detect the edge
                Mat edgeImage;

                zeroCrossing(image, dogImage, edgeImage);

                imshow("DOG Zero-crossing", edgeImage);
                waitKey(0);

                return 0;
            }

            void zeroCrossing(const cv::Mat &src, const cv::Mat &log_image, cv::Mat &edge)
            {
                cv::Mat gradient;
                cv::Sobel(src, gradient, CV_32F, 1, 1);
                // convertScaleAbs(gradient, gradient);

                double minv, maxv;
                cv::minMaxLoc(gradient, &minv, &maxv);
                std::cout << "min g: " << minv << std::endl;
                std::cout << "max g: " << maxv << std::endl;

                if (edge.empty())
                    edge = cv::Mat::zeros(log_image.size(), CV_8UC1);

                float th = 10;
                for (int row = 0; row < edge.rows - 1; row++)
                {
                    for (int col = 0; col < edge.cols - 1; col++)
                    {
                        // make sure the 1 order diff is strong enough
                        if (fabs(gradient.at<float>(row, col)) < th)
                            continue;

                        // then check the zero crossing point
                        float pixel_lt = log_image.at<float>(row, col); //left top
                        float pixel_rt = log_image.at<float>(row, col + 1); // right top
                        float pixel_lb = log_image.at<float>(row + 1, col); //left bottom
                        float pixel_rb = log_image.at<float>(row + 1, col + 1); //right bottom

                        if (pixel_lt * pixel_rt < 0 ||
                            pixel_rt * pixel_lb < 0 ||
                            pixel_lb * pixel_rb < 0 ||
                            pixel_rb * pixel_lt < 0)
                        {
                            edge.at<uchar>(row, col) = 255;
                        }
                    }
                }
            }

            int LoG(std::string path)
            {
                using namespace cv;
                using namespace std;

                Mat image = imread(path, cv::IMREAD_GRAYSCALE);
                if (image.empty())
                {
                    cout << "Reading image error!" << endl;
                    return -1;
                }

                resize(image, image, image.size() * 1);
                imshow("image", image);
                waitKey(0);

                Mat gauss_image;
                cv::GaussianBlur(image, gauss_image, cv::Size(3, 3), 1, 1);

                Mat log_image;
                cv::Laplacian(gauss_image, log_image, CV_32F);

                Mat image_toshow = log_image.clone();

                // convertScaleAbs(logImage8U,logImage8U);

                cv::normalize(image_toshow, image_toshow, 0, 255, cv::NORM_MINMAX);
                image_toshow.convertTo(image_toshow, CV_8UC1);

                imshow("LOG Image", image_toshow);
                waitKey(0);

                Mat edge_image;

                zeroCrossing(image, log_image, edge_image);

                imshow("LOG Zero-crossing", edge_image);
                waitKey(0);

                return 0;
            }

        }

    }
}
