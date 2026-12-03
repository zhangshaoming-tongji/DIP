// corners.cpp
//

#include <iostream>
#include <vector>

#include "utilities.h"
#include "Drawing.h"

#include "edge.h"
#include "basicTrans.h"
#include "convolution.h"

#include "corners.h"

namespace cvrsg
{
	namespace kongzi
	{
		namespace corners
		{

			void refineRawMatches(
				const std::vector<cv::DMatch> &raw_matches,
				std::vector<cv::DMatch> &refined_matches,
				float scalar = 3.0)
			{
				float min_dist;
				for(int i=0; i<raw_matches.size(); i++)
				{
					float dist = raw_matches.at(i).distance;
					
					if(i==0)
						min_dist = dist;
					else
					{
						if(dist < min_dist)
							min_dist = dist;
					}
				}

				float max_min_dist = min_dist * scalar;
				for(int i=0; i<raw_matches.size(); i++)
				{
					float dist = raw_matches.at(i).distance;
					if(dist < max_min_dist)
						refined_matches.push_back(raw_matches.at(i));
				}
			}


			int extractSIFTAndMatch(const std::string& path1, const std::string& path2)
			{
				cv::Mat image1_rgb, image2_rgb;

				/*
				// read and create data
				*/
				image1_rgb = cv::imread(path1, cv::IMREAD_COLOR);
				image2_rgb = cv::imread(path2, cv::IMREAD_COLOR);

				// cv::resize(image1_rgb, image1_rgb, image1_rgb.size() * 2);
				// cv::resize(image2_rgb, image2_rgb, image2_rgb.size() * 2);

				if (image1_rgb.empty() || image2_rgb.empty())
				{
					std::cout << "Loading image1 failed!";
					return -1;
				}

				// create gray-level image data for the computation
				cv::Mat image1, image2;

				cv::cvtColor(image1_rgb, image1, cv::COLOR_RGB2GRAY);
				cv::cvtColor(image2_rgb, image2, cv::COLOR_RGB2GRAY);
				cv::imshow("image1", image1_rgb);
				cv::imshow("image2", image2_rgb);

				cv::waitKey(0);

				/*
				//  extract key points and compute features (HOG)
				*/
				cv::Ptr<cv::Feature2D> f2d_detector = cv::SIFT::create(0, 3, 0.04, 10);
				// cv::Ptr<cv::Feature2D> f2d_detector1 = cv::FastFeatureDetector::create();

				std::vector<cv::KeyPoint> kpts1, kpts2;
				cv::Mat hogs1, hogs2;

				f2d_detector->detectAndCompute(image1, cv::Mat(), kpts1, hogs1);
				f2d_detector->detectAndCompute(image2, cv::Mat(), kpts2, hogs2);

				cv::Mat imagetoshow = image1_rgb.clone();
				cv::drawKeypoints(imagetoshow, kpts1, imagetoshow,
								  cv::Scalar(255, 255, 0), cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

				cv::imshow("sift1", imagetoshow);

				imagetoshow = image2_rgb.clone();
				cv::drawKeypoints(imagetoshow, kpts2, imagetoshow,
								  cv::Scalar(255, 255, 0), cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

				cv::imshow("sift2", imagetoshow);

				cv::waitKey(0);


				/*
				//  Matching two images and compute affine model
				*/
				cv::BFMatcher matcher;
				std::vector<cv::DMatch> raw_matches;

				matcher.match(hogs1,hogs2, raw_matches);

			
				cv::drawMatches(image1_rgb, kpts1, image2_rgb,kpts2, raw_matches, imagetoshow );
				cv::imshow("RawMatches", imagetoshow);
				cv::waitKey(0);

				std::vector<cv::DMatch> refined_matches;// = raw_matches;
				refineRawMatches(raw_matches, refined_matches, 2.0);

				cv::drawMatches(image1_rgb, kpts1, image2_rgb,kpts2, refined_matches, imagetoshow );
				cv::imshow("FefinedMatches", imagetoshow);
				cv::waitKey(0);

				/*
				// Compute Affine model using RANSAC
				*/

				std::vector<cv::Point2f> refined_kpts1;
				std::vector<cv::Point2f> refined_kpts2;

				for(int i=0; i<refined_matches.size(); i++)
				{
					cv::DMatch match = refined_matches.at(i);

					int left_pt_id = match.queryIdx;
					int right_pt_id = match.trainIdx;

					cv::Point2f left_pt = kpts1.at(left_pt_id).pt;
					cv::Point2f right_pt = kpts2.at(right_pt_id).pt;

					refined_kpts1.push_back(left_pt);
					refined_kpts2.push_back(right_pt);

				}

				cv::Mat model = cv::findHomography(refined_kpts1, refined_kpts2, cv::RANSAC);

				std::vector<cv::Point2f> corners_left;
				corners_left.push_back(cv::Point2f(0, 0));
				corners_left.push_back(cv::Point2f(image1.cols - 1, 0));
				corners_left.push_back(cv::Point2f(image1.cols - 1, image1.rows - 1));
				corners_left.push_back(cv::Point2f(0, image1.rows - 1));

				std::vector<cv::Point2f> corners_right;
				
				cv::perspectiveTransform(corners_left, corners_right, model);

				cv::Mat modeltoshow = imagetoshow.clone();
				
				std::vector<cv::Point2f> corners_right_toshow;
				for (int i = 0; i < corners_right.size(); i++)
				{	
					cv::Point2d pt1 = corners_right.at(i) + cv::Point2f(image1.cols, 0);
					cv::Point2d pt2;
					if(i<3)
						pt2 = corners_right.at(i+1) + cv::Point2f(image1.cols, 0);
					else
						pt2 = corners_right.at(0) + cv::Point2f(image1.cols, 0);

					cv::line(modeltoshow, pt1, pt2, cv::Scalar(0,255,0), 2);
				}

				cv::imshow("Model", modeltoshow);
				cv::waitKey(0);

				return 0;

			}

			int extractSIFTAndMatch1(const std::string &path1, const std::string &path2)
			{
				cv::Mat image1_rgb, image2_rgb;

				// read and create data
				image1_rgb = cv::imread(path1, cv::IMREAD_COLOR);
				image2_rgb = cv::imread(path2, cv::IMREAD_COLOR);

				cv::resize(image1_rgb, image1_rgb, image1_rgb.size() * 2);
				cv::resize(image2_rgb, image2_rgb, image2_rgb.size() * 2);

				if (image1_rgb.empty() || image2_rgb.empty())
				{
					std::cout << "Loading image1 failed!";
					return -1;
				}

				// create gray-level image data for the computation
				cv::Mat image1, image2;

				cv::cvtColor(image1_rgb, image1, cv::COLOR_RGB2GRAY);
				cv::cvtColor(image2_rgb, image2, cv::COLOR_RGB2GRAY);
				cv::imshow("image1", image1_rgb);
				cv::imshow("image2", image2_rgb);

				cv::waitKey(0);

				// extract key points
				cv::Ptr<cv::Feature2D> f2d_detector = cv::SIFT::create(0, 3, 0.04, 10);
				// cv::Ptr<cv::Feature2D> f2d_detector1 = cv::FastFeatureDetector::create();

				std::vector<cv::KeyPoint> kpts1, kpts2;
				cv::Mat hogs1, hogs2;

				f2d_detector->detectAndCompute(image1, cv::Mat(), kpts1, hogs1);
				f2d_detector->detectAndCompute(image2, cv::Mat(), kpts2, hogs2);

				cv::Mat imagetoshow = image1_rgb.clone();
				cv::drawKeypoints(imagetoshow, kpts1, imagetoshow,
								  cv::Scalar(255, 255, 0), cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

				cv::imshow("sift1", imagetoshow);

				imagetoshow = image2_rgb.clone();
				cv::drawKeypoints(imagetoshow, kpts2, imagetoshow,
								  cv::Scalar(255, 255, 0), cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

				cv::imshow("sift2", imagetoshow);

				cv::waitKey(0);

				// Match the two images
				cv::BFMatcher matcher;
				std::vector<cv::DMatch> raw_matches;

				matcher.match(hogs1, hogs2, raw_matches);

				cv::drawMatches(image1_rgb, kpts1, image2_rgb, kpts2, raw_matches, imagetoshow);

				cv::imshow("Raw_Matches", imagetoshow);

				cv::waitKey(0);

				double min_dist;

				for (int i = 0; i < raw_matches.size(); i++)
				{
					double curr_dist = raw_matches[i].distance; //= 0.5

					if (i == 0)
						min_dist = curr_dist;
					else
					{
						if (curr_dist < min_dist)
							min_dist = curr_dist;
					}
				}

				std::vector<cv::DMatch> refined_matches;
				for (int i = 0; i < raw_matches.size(); i++)
				{
					double curr_dist = raw_matches[i].distance; //= 0.5

					if (curr_dist < min_dist * 3)
						refined_matches.push_back(raw_matches[i]);
				}

				cv::drawMatches(image1_rgb, kpts1, image2_rgb, kpts2, refined_matches, imagetoshow);

				cv::imshow("Refined_Matches", imagetoshow);

				cv::waitKey(0);

				// extract the 2d points from keypoints
				std::vector<cv::Point2f> points1, points2;

				for (int i = 0; i < refined_matches.size(); i++)
				{
					cv::DMatch match = refined_matches[i];

					int index1 = match.queryIdx;
					int index2 = match.trainIdx;

					cv::KeyPoint kpt1 = kpts1[index1];
					cv::KeyPoint kpt2 = kpts2[index2];

					points1.push_back(kpt1.pt);
					points2.push_back(kpt2.pt);
				}

				// calculate transform matrix using maximum likelihood or adjustment
				cv::Mat model = cv::findHomography(points1, points2, cv::RANSAC);

				std::cout << "homo:" << model << std::endl;

				// calculate corresponding pts in image2 for pts in image1

				std::vector<cv::Point2f> left_corners(
					{cv::Point2f(0, 0),
					 cv::Point2f(image1.cols - 1, 0),
					 cv::Point2f(image1.cols - 1, image1.rows - 1),
					 cv::Point2f(0, image1.rows - 1)});

				std::vector<cv::Point2f> lcir(4);
				cv::perspectiveTransform(left_corners, lcir, model);

				for (int i = 0; i < lcir.size(); i++)
					lcir[i] += cv::Point2f(image1.cols, 0);

				cv::Scalar color(0, 255, 0);
				cv::line(imagetoshow, lcir[0], lcir[1], color, 2);
				cv::line(imagetoshow, lcir[1], lcir[2], color, 2);
				cv::line(imagetoshow, lcir[2], lcir[3], color, 2);
				cv::line(imagetoshow, lcir[3], lcir[0], color, 2);

				cv::imshow("ROI", imagetoshow);

				cv::waitKey(0);

				return 0;
			}

			int siftCorners(const std::string &path)
			{
				cv::Mat image_rgb = cv::imread(path, cv::IMREAD_COLOR);
				if(image_rgb.empty())
				{
					std::cout<<"read image error"<<std::endl;
					return -1;
				}
				cv::resize(image_rgb,image_rgb, image_rgb.size()*2);
				cv::imshow("image", image_rgb);

				cv::Mat image;
				cv::cvtColor(image_rgb, image, cv::COLOR_RGB2GRAY);

				float th_dog_response = 0.04;
				float th_edge_likelihood = 10;
				
				cv::Ptr<cv::Feature2D> f2d_sift =
					cv::SIFT::create(0, 3, th_dog_response, th_edge_likelihood, 1.6);


				std::vector<cv::KeyPoint> kpts; 
				f2d_sift->detect(image, kpts);

				cv::Mat imagetoshow;
				cv::drawKeypoints(image_rgb, kpts, imagetoshow,
								  cv::Scalar(255, 255, 0), 
								  cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);
				

				cv::Mat kpt_hogs;
				f2d_sift->compute(image,kpts,kpt_hogs);

				std::cout<<"second row:"<<std::endl;
				std::cout<<kpt_hogs.row(1)<<std::endl;

				cv::imshow("sift", imagetoshow);
				cv::waitKey(0);

				return 0;
			}

			int siftCorners1(const std::string &path)
			{
				// define the image and data
				cv::Mat imageToShow1, imageData1;

				// read and create data
				imageToShow1 = cv::imread(path, cv::IMREAD_COLOR);
				if (imageToShow1.empty())
				{
					std::cout << "Loading image1 failed!";
					return -1;
				}

				cv::cvtColor(imageToShow1, imageData1, cv::COLOR_RGB2GRAY);

				cv::imshow("image1", imageData1);

				// detect the keypoints
				float thContrast = 0.04;
				float thEdge = 10;
				cv::Ptr<cv::Feature2D> f2d = cv::SIFT::create(0, 3, thContrast, thEdge);

				std::vector<cv::KeyPoint> keyPoints1;

				f2d->detect(imageData1, keyPoints1);

				// draw key points
				cv::drawKeypoints(imageToShow1, keyPoints1, imageToShow1,
								  cv::Scalar(255, 255, 0), cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

				cv::imshow("Corners1", imageToShow1);

				cv::waitKey(0);
				return 0;
			}

			int siftMatch(const std::string &path1, const std::string &path2)
			{
				// define the image and data
				cv::Mat image1, image1_toshow;
				cv::Mat image2, image2_toshow;

				// read and create data
				image1_toshow = cv::imread(path1, cv::IMREAD_COLOR);
				if (image1_toshow.empty())
				{
					std::cout << "siftMatch ERROR: Loading image1 failed!";
					return -1;
				}

				image2_toshow = cv::imread(path2, cv::IMREAD_COLOR);
				if (image2_toshow.empty())
				{
					std::cout << "siftMatch ERROR: Loading image2 failed!";
					return -1;
				}

				cv::cvtColor(image1_toshow, image1, cv::COLOR_RGB2GRAY);
				cv::cvtColor(image2_toshow, image2, cv::COLOR_RGB2GRAY);

				cv::imshow("image1", image1_toshow);
				cv::imshow("image2", image2_toshow);

				cv::waitKey(0);

				// detect the keypoints
				float thContrast = 0.04;
				float thEdge = 5;
				cv::Ptr<cv::Feature2D> f2d = cv::SIFT::create(0, 3, thContrast, thEdge);

				std::vector<cv::KeyPoint> keyPoints1, keyPoints2;

				f2d->detect(image1, keyPoints1);
				f2d->detect(image2, keyPoints2);

				// draw key points
				cv::drawKeypoints(image1, keyPoints1, image1_toshow,
								  cv::Scalar(255, 255, 0), cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);
				cv::drawKeypoints(image2, keyPoints2, image2_toshow,
								  cv::Scalar(255, 255, 0), cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

				cv::imshow("Corners1", image1_toshow);
				cv::imshow("Corners2", image2_toshow);

				cv::waitKey(0);

				// compute the descriptor i.e. HOG to compare two keypoints using e-distance
				cv::Mat hogMat1, hogMat2;
				f2d->compute(image1, keyPoints1, hogMat1);
				f2d->compute(image2, keyPoints2, hogMat2);

				//======================Image Matching===================
				// cv::FlannBasedMatcher matcher;
				cv::BFMatcher matcher;
				std::vector<cv::DMatch> raw_matches;

				matcher.match(hogMat1, hogMat2, raw_matches);

				// check the raw matching result
				cv::Mat raw_match_toshow;
				cv::drawMatches(image1, keyPoints1, image2, keyPoints2, raw_matches, raw_match_toshow);

				cv::imshow("raw match", raw_match_toshow);
				cv::waitKey(0);

				// remove the worst match result using distance
				double maxDist, minDist;
				for (int i = 0; i < raw_matches.size(); i++)
				{
					double dist = raw_matches.at(i).distance;
					if (i == 0)
					{
						maxDist = dist;
						minDist = dist;
					}
					else
					{
						if (dist > maxDist)
							maxDist = dist;
						if (dist < minDist)
							minDist = dist;
					}
				}
				std::cout << std::endl;
				std::cout << "---The worst match distance:" << maxDist << std::endl;
				std::cout << "---The best match distance:" << minDist << std::endl;

				double best_dist = minDist;
				float dist_scale = 5.0;

				std::vector<cv::DMatch> good_matches;

				for (int i = 0; i < raw_matches.size(); i++)
				{
					if (raw_matches.at(i).distance < best_dist * dist_scale)
						good_matches.push_back(raw_matches.at(i));
				}

				cv::Mat good_match_toshow;
				cv::drawMatches(image1, keyPoints1, image2, keyPoints2, good_matches, good_match_toshow);

				cv::imshow("Good Matches", good_match_toshow);
				cv::waitKey(0);

				// model estimation using RANSAC: RANdom SAmple Consensus
				std::vector<cv::Point2f> points1, points2;
				for (int i = 0; i < good_matches.size(); i++)
				{
					cv::DMatch m = good_matches[i];

					cv::Point2f pt1 = keyPoints1[m.queryIdx].pt;
					points1.push_back(pt1);

					cv::Point2f pt2 = keyPoints2[m.trainIdx].pt;
					points2.push_back(pt2);
				}

				//====================
				cv::Mat Homo = cv::findHomography(points1, points2, cv::RANSAC);
				// cv::Mat Homo1 = cv::getPerspectiveTransform(points1, points2, cv::RANSAC);

				std::cout << "Homography: " << Homo << std::endl;

				std::vector<cv::Point2f> corners1(4);

				corners1[0] = cv::Point2f(0, 0);					 // 0,0
				corners1[1] = cv::Point2f(image1.cols, 0);			 // w,0
				corners1[2] = cv::Point2f(image1.cols, image1.rows); // w,h
				corners1[3] = cv::Point2f(0, image1.rows);			 // 0,h

				std::vector<cv::Point2f> corners1In2(4);

				cv::perspectiveTransform(corners1, corners1In2, Homo);

				cv::line(good_match_toshow,
						 corners1In2[0] + cv::Point2f(image1.cols, 0),
						 corners1In2[1] + cv::Point2f(image1.cols, 0),
						 cv::Scalar(0, 255, 0), 2);

				cv::line(good_match_toshow,
						 corners1In2[1] + cv::Point2f(image1.cols, 0),
						 corners1In2[2] + cv::Point2f(image1.cols, 0),
						 cv::Scalar(0, 255, 0), 2);

				cv::line(good_match_toshow,
						 corners1In2[2] + cv::Point2f(image1.cols, 0),
						 corners1In2[3] + cv::Point2f(image1.cols, 0),
						 cv::Scalar(0, 255, 0), 2);

				cv::line(good_match_toshow,
						 corners1In2[3] + cv::Point2f(image1.cols, 0),
						 corners1In2[0] + cv::Point2f(image1.cols, 0),
						 cv::Scalar(0, 255, 0), 2);

				cv::imshow("Affine Model", good_match_toshow);
				cv::waitKey(0);

				return 0;
			}

			inline int getKsizeFromSigma(float sigma)
			{
				// sigma = 0.3 *( (ksize-1) * 0.5 - 1) + 0.8
				//( (sigma - 0.8)/0.3 + 1) *2 + 1 =  ksize

				int ksize = ((sigma - 0.8) / 0.3 + 1) * 2 + 1;
				ksize = ksize / 2 * 2 + 1;

				return ksize;
			}

			void showF32C1Image(const cv::Mat &input, std::string window_name)
			{
				cv::Mat image_to_show;
				cv::normalize(input, image_to_show, 0, 255, cv::NORM_MINMAX);
				image_to_show.convertTo(image_to_show, CV_8U);

				cv::imshow(window_name, image_to_show);
			}

			void drawSigma(cv::Mat &image, int ksize)
			{
				std::string sKsize = "Gauss-Filter Size:" + std::to_string(ksize);
				cv::putText(image, sKsize, cv::Point(15, 25), cv::FONT_HERSHEY_PLAIN,
							1.2, cv::Scalar(0, 255, 255), 2, 8, 0);
			}

			void drawCross(cv::Mat &image, int row, int col, int radius, cv::Scalar color, int thickness)
			{
				cv::line(image, cv::Point(col - radius, row), cv::Point(col + radius, row), color, thickness);
				cv::line(image, cv::Point(col, row - radius), cv::Point(col, row + radius), color, thickness);
			}

			// 20230512 spring lesson homework
			// struct MSKeyPoint
			// {
			// 	int x;
			// 	int y;
			// 	int ksize;
			// };

			struct MSKeyPoint
			{
				int x; // col 
				int y; // row
				int ksize; // sigma, size of the gaussian kernel
			};
			
			int multiScaleKeyPoints(std::string path)
			{

				// read the image
				cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);
				if (image.empty())
				{
					std::cout << "Reading image failed!" << std::endl;
					return -1;
				}

				cv::imshow("image", image);
				cv::waitKey(0);

				
				// Step 1: construct the gaussian pyramid

				const int layers_kpt = 3;
				const int layers_DOG = layers_kpt + 2;
				const int layers_G = layers_DOG + 1;
	
				float sigma0 = 1.6;
				float k1 = 1.0 / 3;

				std::vector<cv::Mat> pyramid_G;
				std::vector<int> pyramid_G_ksize;

				cv::Mat image32f = image.clone();
				image32f.convertTo(image32f, CV_32FC1);

				for (int i = 0; i < layers_G; i++)
				{
					// compute the kernel size of gaussian filter
					float sigma = sigma0 * pow(2, i * k1);

					int ksize = getKsizeFromSigma(sigma);
					pyramid_G_ksize.push_back(ksize);

					// gaussian blur
					cv::Mat image_G;
					cv::GaussianBlur(image32f, image_G, cv::Size(ksize, ksize), sigma, sigma);

					// push the gaussian result to the pyramid
					pyramid_G.push_back(image_G);

					// show the mid-result
					showF32C1Image(image_G, "Gussian_" + std::to_string(i));
				}
				cv::waitKey(0);

				// Step 2: compute the DOG pyramid
				std::vector<cv::Mat> pyramid_DOG;

				for (int i = 0; i < layers_DOG; i++)
				{
					// compute difference of gaussian
					cv::Mat image_DOG = pyramid_G[i + 1] - pyramid_G[i];

					// push the result to the DOG pyramid
					pyramid_DOG.push_back(cv::abs(image_DOG));

					// show mid-result
					showF32C1Image(image_DOG, "DOG_" + std::to_string(i));
				}

				cv::waitKey(0);

				// non-maximum suppression in the DOG pyramid
				std::vector<MSKeyPoint> key_points;

				float threshold_DOG = 10;

				for (int layer = 1; layer < layers_DOG - 1; layer++)
				{
					for (int row = 1; row < image.rows - 1; row++)
					{
						for (int col = 1; col < image.cols - 1; col++)
						{
							float t_value = pyramid_DOG[layer].at<float>(row, col);
							if (t_value < threshold_DOG)
								continue;

							bool local_max = true;

							for (int layer_off = -1; layer_off <= 1; layer_off++)
							{
								for (int row_off = -1; row_off <= 1; row_off++)
								{
									for (int col_off = -1; col_off <= 1; col_off++)
									{
										int layer_nbgr = layer + layer_off;
										int row_ngbr = row + row_off;
										int col_ngbr = col + col_off;

										float t_value_ngbr = pyramid_DOG[layer_nbgr].at<float>(row_ngbr, col_ngbr);

										if (t_value < t_value_ngbr)
										{
											local_max = false;
											break;
										}
									}

									if (local_max == false)
										break;
								}

								if (local_max == false)
									break;
							}

							if (local_max)
							{
								MSKeyPoint kpt;

								kpt.x = col;						// X
								kpt.y = row;						// Y
								kpt.ksize = pyramid_G_ksize[layer]; // scale: ksize or sigma

								key_points.push_back(kpt);
							}
						}
					}
				}

				// show result in every layer
				for (int layer = 1; layer < layers_DOG - 1; layer++)
				{
					int ksize_curr = pyramid_G_ksize[layer];

					cv::Mat im_toshow = image.clone();
					cv::cvtColor(im_toshow, im_toshow, cv::COLOR_GRAY2BGR);

					for (int i = 0; i < key_points.size(); i++)
					{
						if (key_points[i].ksize == ksize_curr)
						{
							// draw current keypoint in the image
							cv::Scalar color(255, 255, 0);
							cv::Point center(key_points[i].x, key_points[i].y);

							drawCross(im_toshow, center.y, center.x, 1, color, 1);
							cv::circle(im_toshow, center, key_points[i].ksize / 2, color, 1);
						}
					}

					cv::imshow("KeyPoints_" + std::to_string(layer), im_toshow);

					cv::waitKey(0);
				}

				// draw all keypoints in the final result
				cv::Mat result = image.clone();
				cv::cvtColor(result, result, cv::COLOR_GRAY2BGR);
				for (int i = 0; i < key_points.size(); i++)
				{

					cv::Scalar color(255, 0, 255);
					cv::Point center(key_points[i].x, key_points[i].y);

					drawCross(result, center.y, center.x, 2, color, 1);
					// cv::circle(result, center, key_points[i].ksize / 2, color, 1);
				}
				cv::imshow("KeyPoints_All", result);
				cv::waitKey(0);

				return 0;
			}
			//==================

			int multiScaleCorner(std::string path)
			{
				using namespace cv;
				using namespace std;

				cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);
				if (image.empty())
				{
					std::cout << "Reading file failed!" << std::endl;
					return -1;
				}

				cv::imshow("Image", image);
				cv::waitKey(0);

				// gaussian filter
				const int scales_nms = 3;
				const int scales_DOG = scales_nms + 2;
				const int scales_pyramid = scales_DOG + 1;

				const float sigma0 = 1.6;
				const float k1 = 1.0 / scales_nms;

				std::vector<cv::Mat> pyramid_gassian;
				std::vector<int> pyramid_Ksize;

				for (int i = 0; i < scales_pyramid; i++)
				{
					float scale_weight = pow(2, i * k1);
					float sigma = sigma0 * scale_weight;

					int ksize = getKsizeFromSigma(sigma);

					pyramid_Ksize.push_back(ksize);

					cv::Mat gaussian_image = image.clone();
					gaussian_image.convertTo(gaussian_image, CV_32F);
					cv::GaussianBlur(gaussian_image, gaussian_image, cv::Size(ksize, ksize), sigma, sigma);
					pyramid_gassian.push_back(gaussian_image);

					// show mid-result
					showF32C1Image(gaussian_image, "Gaussian_" + std::to_string(i));
				}
				cv::waitKey(0);

				// compute DOG of the pyramid
				std::vector<cv::Mat> pyramid_DOG;
				for (int i = 0; i < scales_DOG; i++)
				{
					cv::Mat image_DOG = pyramid_gassian[i + 1] - pyramid_gassian[i];
					pyramid_DOG.push_back(cv::abs(image_DOG));

					// show mid-result
					showF32C1Image(image_DOG, "DOG_" + std::to_string(i));
				}
				cv::waitKey(0);

				// non-maximum-suppression to find the corner
				cv::Mat result = image.clone();
				cv::cvtColor(image, result, cv::COLOR_GRAY2BGR);

				float th_DOG = 10;
				for (int scale = 1; scale < scales_DOG - 1; scale++)
				{
					int radius = pyramid_Ksize[scale] / 2;

					Mat image_to_show = image.clone();
					cvtColor(image, image_to_show, cv::COLOR_GRAY2BGR);

					for (int row = 1; row < image.rows - 1; row++)
					{
						for (int col = 1; col < image.cols - 1; col++)
						{
							float DOG_curr = pyramid_DOG[scale].at<float>(row, col);
							if (DOG_curr < th_DOG)
								continue;

							bool local_max = true;
							for (int s_off = -1; s_off <= 1; s_off++)
							{
								for (int r_off = -1; r_off <= 1; r_off++)
								{
									for (int c_off = -1; c_off <= 1; c_off++)
									{
										int s_ngbr = scale + s_off;
										int r_ngbr = row + r_off;
										int c_ngbr = col + c_off;
										float DOG_ngbr = pyramid_DOG[s_ngbr].at<float>(r_ngbr, c_ngbr);

										if (DOG_ngbr > DOG_curr)
										{
											local_max = false;
											break;
										}
									}
									if (local_max == false)
										break;
								}
								if (local_max == false)
									break;
							}

							if (local_max) // corner
							{
								// draw key-point in this layer of the pyramid
								cv::Scalar color(0, 255, 255);
								drawCross(image_to_show, row, col, 1, color, 1);
								circle(image_to_show, Point(col, row), radius, color, 1);

								// show the gaussian-kernel size of the current layer
								drawSigma(image_to_show, pyramid_Ksize[scale]);

								// label the key-point as a cross in final result
								cv::Scalar color1(255, 255, 0);
								drawCross(result, row, col, 3, color1, 1);
							}
						}
					}

					std::string window_name = "Corner_" + std::to_string(scale);
					cv::imshow(window_name, image_to_show);
					cv::waitKey(0);
				}

				cv::imshow("Corners", result);
				cv::waitKey(0);
				return 0;
			}

			int multiScaleDOGCorner(std::string path)
			{
				using namespace cv;
				using namespace std;

				cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);
				if (image.empty())
				{
					std::cout << "Reading file failed!" << std::endl;
					return -1;
				}

				float zoomFactor = 1; // 1.3
				cv::resize(image, image, cv::Size(image.cols * zoomFactor, image.rows * zoomFactor), cv::INTER_CUBIC);
				cv::imshow("Image", image);
				cv::waitKey(0);

				// Gaussian filtering
				const int cornerScales = 3;
				const int dogScales = cornerScales + 2;
				const int gussianScales = dogScales + 1;

				const float k1 = 1.0 / cornerScales;
				// const float k2 = sqrt(2.0);  //plan B
				const float initalSigma = 1.6;

				vector<cv::Mat> pyramidGaussian;
				vector<int> pyramidKsize;

				for (int i = 0; i < gussianScales; i++)
				{
					float scaleTimes = pow(2, i * k1);
					float sigma = initalSigma * scaleTimes;

					// float sigma = initalSigma * pow(k2, i); //plan B

					int ksize = getKsizeFromSigma(sigma);

					pyramidKsize.push_back(ksize * 1.2);

					cv::Mat gaussImage = image.clone();
					gaussImage.convertTo(gaussImage, CV_32F);
					GaussianBlur(gaussImage, gaussImage, Size(ksize, ksize), sigma, sigma);
					pyramidGaussian.push_back(gaussImage);

					// show middle result======
					cv::Mat gaussImage8U;
					cv::normalize(gaussImage, gaussImage8U, 0, 255, cv::NORM_MINMAX);
					gaussImage8U.convertTo(gaussImage8U, CV_8U);

					std::string window_name = "Gaussian_" + std::to_string(i);
					cv::imshow(window_name, gaussImage8U);
					//================================
				}
				cv::waitKey(0);

				// compute pyramid of DOG
				vector<cv::Mat> pyramidDOG;
				for (int i = 0; i < dogScales; i++)
				{
					cv::Mat image_dog = pyramidGaussian.at(i + 1) - pyramidGaussian.at(i);
					pyramidDOG.push_back(cv::abs(image_dog));

					// show middle result================
					double maxv, minv;
					minMaxLoc(image_dog, &minv, &maxv);

					cv::Mat im_toshow;
					cv::normalize(image_dog, im_toshow, 0, 255, cv::NORM_MINMAX);
					im_toshow.convertTo(im_toshow, CV_8U);

					std::string window_name = "DOG_" + std::to_string(i);
					cv::imshow(window_name, im_toshow);
					//====================================
				}
				cv::waitKey(0);

				// corner NMS
				Mat finalResult = image.clone();
				cvtColor(image, finalResult, cv::COLOR_GRAY2BGR);

				cv::Scalar color(255, 255, 0);
				int thickness = 1;

				float dogTh = 10;
				for (int scaleIndex = 1; scaleIndex < dogScales - 1; scaleIndex++)
				{
					int radius = pyramidKsize.at(scaleIndex) / 2;
					Mat resultInScale = image.clone();
					cvtColor(image, resultInScale, cv::COLOR_GRAY2BGR);

					for (int r = 1; r < image.rows - 1; r++)
					{
						for (int c = 1; c < image.cols - 1; c++)
						{
							bool flag = true;
							float centerDOGValue = pyramidDOG.at(scaleIndex).at<float>(r, c);
							if (centerDOGValue < dogTh)
								continue;

							for (int localScaleIndex = -1; localScaleIndex <= 1; localScaleIndex++)
							{
								for (int m = -1; m <= 1; m++)
								{
									for (int n = -1; n <= 1; n++)
									{
										if (pyramidDOG.at(scaleIndex + localScaleIndex).at<float>(r + m, c + n) > centerDOGValue)
										{
											flag = false;
											break;
										}
									}
									if (flag == false)
										break;
								}
								if (flag == false)
									break;
							}

							int corssLength = 3;

							if (flag) // corner
							{
								// draw keypoint in this scale
								circle(resultInScale, Point(c, r), 1, color, thickness);
								circle(resultInScale, Point(c, r), radius, color, thickness);

								stringstream ss1;
								ss1 << pyramidKsize.at(scaleIndex);
								string sKsize;
								ss1 >> sKsize;
								sKsize = "Gauss Filter Size: " + sKsize;
								cv::putText(resultInScale, sKsize, cv::Point(15, 25), cv::FONT_HERSHEY_PLAIN, 1.0, cv::Scalar(0, 255, 255), 1.5, 8, 0);

								// draw keypoint in final result
								line(finalResult, Point(c - corssLength, r), Point(c + corssLength, r), color, thickness);
								line(finalResult, Point(c, r - corssLength), Point(c, r + corssLength), color, thickness);
							}
						}
					}

					std::string window_name = "corner_" + std::to_string(scaleIndex);
					cv::imshow(window_name, resultInScale);
					cv::waitKey(0);
				}

				cv::imshow("Corners", finalResult);
				cv::waitKey(0);
				return 0;
			}

			int computePCA(const cv::Mat &image, cv::Rect ROI,
						   float &max_lambda, float &min_lambda, float &angle_rad)
			{

				if (ROI.area() == 0)
					ROI = cv::Rect(0, 0, image.cols, image.rows);

				cv::Mat binary_image = image(ROI).clone();

				// construct data matrix for pca=================
				// 数据矩阵每行（row）对应一个样本
				// Each row of the data matrix is a sample,
				// i.e. a 2-D point coordinate of white pixel of ship
				std::vector<cv::Point> points; // output, locations of non-zero pixels
				cv::findNonZero(binary_image, points);

				if (points.size() < 5)
				{
					max_lambda = -1;
					min_lambda = -1;
					return -2;
				}
				cv::Mat data(points.size(), 2, CV_32FC1);
				for (int i = 0; i < points.size(); i++)
				{
					// data
					data.at<float>(i, 0) = points[i].x;
					data.at<float>(i, 1) = image.rows - 1 - points[i].y;
				}

				// PCA==========================================
				int num_components = 2;
				cv::PCA pca(data, cv::Mat(), cv::PCA::DATA_AS_ROW, num_components);

				// output pca result
				std::cout << "eigen values:" << std::endl;
				std::cout << pca.eigenvalues << std::endl;
				std::cout << "eigen vectors:" << std::endl;
				std::cout << pca.eigenvectors << std::endl;

				double cos_theta = pca.eigenvectors.at<float>(0, 0);
				double sin_theta = pca.eigenvectors.at<float>(0, 1);

				double L1 = pca.eigenvalues.at<float>(0, 0);
				double L2 = pca.eigenvalues.at<float>(0, 1);

				angle_rad = std::atan(sin_theta / cos_theta);

				if (L1 > L2)
				{
					if (cos_theta >= 0)

						max_lambda = L1;
					min_lambda = L2;
				}
				else
				{
					angle_rad += CV_PI / 2;
					max_lambda = L2;
					min_lambda = L1;
				}
				std::cout << "Angle(degree): " << (angle_rad / CV_PI) * 180 << std::endl;
				// max_lambda = pca.eigenvalues.at<float>(0, 0) > pca.eigenvalues.at<float>(0, 1) ? pca.eigenvalues.at<float>(0, 0) : pca.eigenvalues.at<float>(0, 1);
				// min_lambda = pca.eigenvalues.at<float>(0, 0) < pca.eigenvalues.at<float>(0, 1) ? pca.eigenvalues.at<float>(0, 0) : pca.eigenvalues.at<float>(0, 1);

				return 0;
			}

			void drawPCA(cv::Mat &image, cv::Rect ROI, double maxl, double minl, double angle_rad)
			{

				// show result====================
				cv::rectangle(image, ROI, cv::Scalar(0, 128, 0));

				cv::Mat result_image = image(ROI);
				if (maxl <= 0 || minl < 0)
				{
					std::string text = "Lambda1 <= 0";
					int baseline;
					cv::Size text_size = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX, 0.3, 1, &baseline);
					cv::putText(result_image, text, cv::Point(0, 0 + text_size.height + 10), cv::FONT_HERSHEY_SIMPLEX, 0.3, cv::Scalar(0, 0, 255));
					return;
				}

				// center
				int ctx = result_image.cols / 2, cty = result_image.rows / 2;
				cv::Point center(ctx, cty);

				// major direction
				cv::Point pt1(0, cty + ctx / cos(angle_rad) * sin(angle_rad));
				cv::Point pt2(2 * ctx, cty - ctx / cos(angle_rad) * sin(angle_rad));
				cv::line(result_image, pt1, pt2, cv::Scalar(0, 0, 255), 2);

				// ortho direction
				float orthoangle = angle_rad + CV_PI / 2;
				cv::Point pt3(0, cty + ctx / cos(orthoangle) * sin(orthoangle));
				cv::Point pt4(2 * ctx, cty - ctx / cos(orthoangle) * sin(orthoangle));
				cv::line(result_image, pt3, pt4, cv::Scalar(0, 0, 255), 1);

				// ellipse
				cv::ellipse(result_image, center, cv::Size(sqrt(minl), sqrt(maxl)), 90 - angle_rad / CV_PI * 180, 0, 360,
							cv::Scalar(0, 0, 255), 1);
			}

			// calculate the score for an entire image
			//  blocksize 3*3
			double harrisCornerScore20220516(std::string path)
			{
				cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);

				double sum_Ix = 0, sum_Iy = 0, sum_Ixy = 0;

				double mean_Ix = 0, mean_Iy = 0;

				for (int row = 1; row < image.rows; row++)
				{
					for (int col = 1; col < image.cols; col++)
					{
						double pixel_value = image.at<uchar>(row, col);
						double pixel_left = image.at<uchar>(row, col - 1);
						double pixel_top = image.at<uchar>(row - 1, col);

						double Ix = (pixel_value - pixel_left);
						double Iy = (pixel_value - pixel_top);

						mean_Ix += Ix;
						mean_Iy += Iy;
					}
				}

				float count = (image.rows - 1) * (image.cols - 1);
				mean_Ix /= count;
				mean_Iy /= count;

				for (int row = 1; row < image.rows; row++)
				{
					for (int col = 1; col < image.cols; col++)
					{
						double pixel_value = image.at<uchar>(row, col);
						double pixel_left = image.at<uchar>(row, col - 1);
						double pixel_top = image.at<uchar>(row - 1, col);

						double Ix = (pixel_value - pixel_left);
						double Iy = (pixel_value - pixel_top);

						sum_Ix += (Ix - mean_Ix) * (Ix - mean_Ix);
						sum_Iy += (Iy - mean_Iy) * (Iy - mean_Iy);
						sum_Ixy += (Ix - mean_Ix) * (Iy - mean_Iy);
					}
				}

				cv::Mat corvar(2, 2, CV_64FC1);
				corvar.at<double>(0, 0) = sum_Ix;
				corvar.at<double>(0, 1) = sum_Ixy;
				corvar.at<double>(1, 0) = sum_Ixy;
				corvar.at<double>(1, 1) = sum_Iy;

				cv::Mat eigenvalues(2, 1, CV_64FC1), eigenvectors;

				cv::eigen(corvar, eigenvalues, eigenvectors);

				double L1 = eigenvalues.at<double>(0, 0);
				double L2 = eigenvalues.at<double>(1, 0);

				double L_max = L1 > L2 ? L1 : L2;
				double L_min = L1 + L2 - L_max;

				std::cout << "eigenvalues:" << std::endl;
				std::cout << eigenvalues << std::endl;

				std::cout << "eigenvectors:" << std::endl;
				std::cout << eigenvectors << std::endl;

				double ratio = L_max / L_min;

				double R = L1 * L2 - 0.04 * (L1 + L2) * (L1 + L2);

				return R;
			}

			double harrisCornerScore(std::string path)
			{
				cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);

				// compute co-variance matrix
				double sumX, sumY, sumCross;
				sumX = sumY = sumCross = 0;

				for (int i = 1; i < image.rows; i++)
				{
					for (int j = 1; j < image.cols; j++)
					{
						// Roberts gradients
						float diffY = image.at<uchar>(i, j) - image.at<uchar>(i - 1, j);
						float diffX = image.at<uchar>(i, j) - image.at<uchar>(i, j - 1);

						sumX += diffX * diffX;
						sumY += diffY * diffY;
						sumCross += diffX * diffY;
					}
				}

				// I is the co-variance matrix
				cv::Mat I = cv::Mat(2, 2, CV_32F);

				I.at<float>(0, 0) = sumX;
				I.at<float>(0, 1) = sumCross;
				I.at<float>(1, 0) = sumCross;
				I.at<float>(1, 1) = sumY;

				// v is the vector consisting of eigen values
				cv::Mat eigenvalues = cv::Mat(2, 1, CV_64F);
				cv::Mat eigenvectors;

				cv::eigen(I, eigenvalues, eigenvectors);
				double lambda1 = eigenvalues.at<float>(0, 0);
				double lambda2 = eigenvalues.at<float>(1, 0);

				std::cout << "eigenvalues:" << std::endl;
				std::cout << eigenvalues << std::endl;

				std::cout << "eigenvectors:" << std::endl;
				std::cout << eigenvectors << std::endl;

				double max_l = lambda1 > lambda2 ? lambda1 : lambda2;
				double min_l = lambda1 + lambda2 - max_l;

				double ratio = max_l / min_l;

				double R = lambda1 * lambda2 - 0.04 * (lambda1 + lambda2) * (lambda1 + lambda2);

				return R;
			}

			int harrisCorner(std::string path)
			{
				using namespace cv;
				using namespace std;

				Mat source, sourceRGB = cv::imread(path, cv::IMREAD_COLOR);
				if (!sourceRGB.data)
				{
					cout << "Fail to read the image: " << path << endl;
					return -1;
				}
				cvtColor(sourceRGB, source, cv::COLOR_BGR2GRAY);

				Mat destination, destination_norm, destination_norm_scaled;
				destination = Mat::zeros(source.size(), CV_32FC1);

				/// Detector parameters
				int blockSize = 30;
				int apertureSize = 3;
				double k = 0.04;

				/// Detecting corners
				cv::cornerHarris(source, destination, blockSize, apertureSize, k, BORDER_DEFAULT);

				/// Normalizing
				cv::normalize(destination, destination_norm, 0, 255, NORM_MINMAX, CV_32FC1, Mat());

				// convert float to unsigned char
				destination_norm.convertTo(destination_norm_scaled, CV_8U);
				// convertScaleAbs(destination_norm, destination_norm_scaled);

				/// Drawing a circle around corners
				bool bMarkCorners = true;
				if (bMarkCorners)
				{
					double thresh = 200;
					int radius = 5;
					int nms_size = blockSize;

					for (int row = 0; row < destination_norm.rows; row++)
					{
						for (int col = 0; col < destination_norm.cols; col++)
						{
							if (destination_norm.at<float>(row, col) > 120)
							{
								// circle(destination_norm_scaled, Point(i, j), radius, Scalar(255), 1, 8, 0);
								// circle(sourceRGB, Point(i, j), radius, Scalar(0, 255, 255), 1, 4, 0);
								// nms
								bool local_max = true;
								for (int i = -nms_size / 2; i <= nms_size / 2; i++)
								{
									for (int j = -nms_size / 2; j <= nms_size / 2; j++)
									{
										if (i == 0 & j == 0)
											continue;

										if (destination_norm.at<float>(row, col) <=
											destination_norm.at<float>(row + i, col + j))
										{
											local_max = false;
											break;
										}
									}
									if (local_max == false)
										break;
								}
								if (local_max)
								{
									line(sourceRGB, Point(col - radius - 2, row), Point(col + radius + 2, row), Scalar(0, 255, 255), 1, 8, 0);
									line(sourceRGB, Point(col, row - radius - 2), Point(col, row + radius + 2), Scalar(0, 255, 255), 1, 8, 0);
								}
							}
						}
					}
				}

				/// Show the result
				imshow("respond", destination_norm_scaled);
				imshow("harris", sourceRGB);
				// imshow("harris", sourceRGB);
				waitKey(0);

				return 0;
			}

			void harrisCornerDetector()
			{
				cv::Mat imageToShow, imageData;

				imageToShow = cv::imread(
					"D:\\Others\\Teaching\\3本科教学-Image-Analysis-Understanding\\Samples\\Data\\cameraman.bmp",
					cv::IMREAD_COLOR);

				if (!imageToShow.empty())
				{
					cv::imshow("ImageToShow window", imageToShow);
					cv::waitKey(0);
				}

				cv::cvtColor(imageToShow, imageData, cv::COLOR_RGB2GRAY);
				if (!imageData.empty())
				{
					cv::imshow("ImageData window", imageData);
					cv::waitKey(0);
				}

				// R = harris response
				cv::Mat result /*32-bit Float*/;
				result = cv::Mat::zeros(imageData.size(), CV_32FC1);

				// Define harris detector
				int blockSize = 2;	  // size of neighbor window 2 * blockSize + 1
				int apertureSize = 3; // size of gradient operator(sobel) window
				double k = 0.04;	  // harris responding coefficient -- 32-bit float

				cv::cornerHarris(imageData, result, blockSize, apertureSize, k);

				/// Normalizing image to 0-255
				cv::Mat resultNorm /*0-255 32-bit float*/;
				cv::normalize(result, resultNorm, 0, 255,
							  cv::NORM_MINMAX, CV_32FC1, cv::Mat());

				// convert float to uint8
				cv::Mat resultNormUInt8 /*0-255 uisigned char*/;
				cv::convertScaleAbs(resultNorm, resultNormUInt8);

				cv::imshow("response", resultNormUInt8);
				cv::waitKey(0);

				// Drawing circless around corners
				bool bMarkCorners = true;
				if (bMarkCorners)
				{
					double thHarrisRes = 150;
					int radius = 5;

					for (int j = 0; j < resultNorm.rows; j++)
					{
						for (int i = 0; i < resultNorm.cols; i++)
						{
							if ((int)resultNorm.at<float>(j, i) > thHarrisRes)
							{
								// cv::circle(resultNormUInt8, cv::Point(i, j),
								// radius, cv::Scalar(255), 1, 8, 0);
								// cv::circle(imageToShow, cv::Point(i, j),
								// radius, cv::Scalar(0, 255, 255), 1, 4, 0);

								cv::line(imageToShow, cv::Point(i - radius - 2, j),
										 cv::Point(i + radius + 2, j), cv::Scalar(0, 255, 255), 1, 8, 0);
								cv::line(imageToShow, cv::Point(i, j - radius - 2),
										 cv::Point(i, j + radius + 2), cv::Scalar(0, 255, 255), 1, 8, 0);
							}
						}
					}
				}

				cv::imshow("Corners", imageToShow);
				cv::waitKey(0);
			}

			// Harris, translation
			// Multi-scale LOG/DOG, translation + scale
			// SIFT translation + scale + rotation,  complete affine transform model

			int siftCornerDetector(std::string path)
			{
				cv::Mat image_toshow = imread(path, cv::IMREAD_COLOR);
				if (image_toshow.empty())
				{
					std::cout << "siftCornerDetector ERROR: read image failed!" << std::endl;
					return -1;
				}

				cv::Mat image; // this one is for computation
				cv::cvtColor(image_toshow, image, cv::COLOR_RGB2GRAY);

				// image as input,  key points, the number of keypoints is unpredictable
				std::vector<cv::KeyPoint> keyPoints;

				float thContrast = 0.1; // 越高，要求越严格，更高质量的角点
				float thEdge = 8;		// 越小，要求越严格，更高质量的角点

				cv::Ptr<cv::Feature2D> f2d = cv::SIFT::create(0, 3, thContrast, thEdge);

				f2d->detect(image, keyPoints); // SIFT's detect()

				cv::drawKeypoints(image_toshow,
								  keyPoints, image_toshow,
								  cv::Scalar(255, 255, 0),
								  cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS); // DEFAULT

				cv::imshow("SIFT Corners", image_toshow);
				cv::waitKey(0);

				return 0;
			}

			int findDirectionsUsingHOG(const cv::Mat &image, cv::Rect ROI) // ROI: Region of Interest
			{
				// compute gradients
				cv::Mat grad_x, grad_y;
				cv::Sobel(image(ROI), grad_x, CV_32F, 1, 0);
				cv::Sobel(image(ROI), grad_y, CV_32F, 0, 1, 3, -1.0);

				cv::Mat angle_deg(ROI.size(), CV_32FC1);
				cv::Mat magnitude = angle_deg.clone();

				cv::cartToPolar(grad_x, grad_y, magnitude, angle_deg, true);

				cv::Mat image_toshow = image.clone();
				cv::cvtColor(image_toshow, image_toshow, cv::COLOR_GRAY2BGR);
				cv::rectangle(image_toshow, ROI, cv::Scalar(0, 255, 0), 2);
				cv::imshow("image", image_toshow);

				// cv::waitKey(0);

				// compute HOG
				const int circle = 360;
				const int bin_width = 3;

				int bin_number = circle / bin_width; // 120

				cv::Mat HOG = cv::Mat::zeros(bin_number, 1, CV_32FC1);

				for (int row = 0; row < ROI.height; row++)
				{
					for (int col = 0; col < ROI.width; col++)
					{
						float angle = angle_deg.at<float>(row, col);

						int lower_bound = (int)angle / bin_width * bin_width;
						int upper_bound = (int)angle / bin_width * bin_width + bin_width;

						float ratio_upper = (angle - lower_bound) / bin_width;
						float ratio_lower = (upper_bound - angle) / bin_width;

						float mag = magnitude.at<float>(row, col);

						HOG.at<float>(lower_bound / bin_width, 0) += mag * ratio_lower;

						if (upper_bound > circle - 1)
							upper_bound = 0;
						HOG.at<float>(upper_bound / bin_width, 0) += mag * ratio_upper;
					}
				}

				std::cout << "HOG:" << std::endl;
				std::cout << HOG.t() << std::endl;

				cv::normalize(HOG, HOG, 0, 1, cv::NORM_MINMAX);

				// draw HOG
				std::vector<int> maxima_indices;
				common::utilities::findLocalMaximasLoc(HOG, maxima_indices, 3, 0.1, 0.3);

				cv::Mat hist_image;
				common::Drawing::DrawHist(HOG, hist_image, maxima_indices);

				cv::imshow("HOG", hist_image);
				// cv::waitKey(0);

				// draw principal directions
				double temp, maxval;
				cv::minMaxLoc(HOG, &temp, &maxval, NULL, NULL);

				for (int i = 0; i < maxima_indices.size(); i++)
				{
					int row = maxima_indices[i];
					if (HOG.at<float>(row, 0) > maxval * 0.6)
					{
						float angle_deg = row * bin_width;
						// angles_deg.push_back(angle_deg);

						std::cout << "Principal Angle: " << angle_deg << std::endl;

						cv::Point center = ROI.tl() + cv::Point(ROI.width / 2, ROI.height / 2);

						float rho = ROI.width / 2 * sqrt(2) + 3;
						float theta = angle_deg / 180 * CV_PI;
						cv::Point pt1 = center + cv::Point(rho * cos(theta), -rho * sin(theta));

						cv::line(image_toshow, center, pt1, cv::Scalar(0, 0, 255), 2);
					}
				}

				cv::imshow("image", image_toshow);
				cv::waitKey(0);

				return 0;
			}

			int findDirections(const cv::Mat &image, cv::Rect &ROI, bool is_binary)
			{

				if (ROI.area() == 0)
					ROI = cv::Rect(0, 0, image.cols, image.rows);

				cv::Mat image_toshow = image.clone();
				cv::cvtColor(image, image_toshow, cv::COLOR_GRAY2BGR);

				cv::rectangle(image_toshow, ROI, cv::Scalar(0, 255, 0), 2);
				cv::imshow("findDirections", image_toshow);
				cv::waitKey(0);

				if (is_binary) // compute principal component
				{
					float angle, max_eigenvalue, min_eigenvalue;
					computePCA(image, ROI, max_eigenvalue, min_eigenvalue, angle);

					cv::Mat image_rgb;
					cv::cvtColor(image, image_rgb, cv::COLOR_GRAY2BGR);
					drawPCA(image_rgb, ROI, max_eigenvalue, min_eigenvalue, angle);

					cv::imshow("PCA", image_rgb);
					cv::waitKey(0);

					return 0;
				}
				else // compute histogram of oriented gradients
				{
					findDirectionsUsingHOG(image, ROI);

					// const int circle = 360;
					// const int bin_width = 3;

					// const int bin_number = circle / bin_width;

					// cv::Mat HOG = cv::Mat::zeros(bin_number, 1, CV_32FC1);

					// // compute gradients
					// cv::Mat gradX, gradY;
					// cv::Sobel(image(ROI), gradX, CV_32F, 1, 0);
					// cv::Sobel(image(ROI), gradY, CV_32F, 0, 1, 3, -1.0);

					// // compute mode and angle of gradients
					// cv::Mat magnitude = cv::Mat::zeros(ROI.size(), CV_32F);
					// cv::Mat angle_rad = magnitude.clone();

					// cv::cartToPolar(gradX, gradY, magnitude, angle_rad, true);

					// for (int row = 0; row < angle_rad.rows; row++)
					// {
					// 	for (int col = 0; col < angle_rad.cols; col++)
					// 	{
					// 		float m = magnitude.at<float>(row, col);

					// 		float a_deg = angle_rad.at<float>(row, col);

					// 		int lower_bound = (int)a_deg / bin_width * bin_width;
					// 		int upper_bound = (int)a_deg / bin_width * bin_width + bin_width;

					// 		float ratio_lower = float(upper_bound - a_deg) / (float)bin_width;
					// 		float ratio_upper = float(a_deg - lower_bound) / (float)bin_width;

					// 		HOG.at<float>(lower_bound / bin_width, 0) += m * ratio_lower;
					// 		if (upper_bound > circle - 1)
					// 			upper_bound = 0;
					// 		HOG.at<float>(upper_bound / bin_width, 0) += m * ratio_upper;
					// 	}
					// }

					// std::cout << "HOG:" << std::endl;
					// std::cout << HOG.t() << std::endl;

					// // draw HOG
					// int hist_width = 400, hist_height = 400;
					// int hist_bin_width = cvRound((double)hist_width / bin_number);
					// hist_width = bin_number * hist_bin_width + 1;
					// cv::Mat hist_image = cv::Mat(hist_height, hist_width, CV_8UC3, cv::Scalar(0, 0, 0));

					// // [ 0, histImage.rows ]
					// cv::normalize(HOG, HOG, 0, hist_image.rows, cv::NORM_MINMAX, -1, cv::Mat());

					// // draw data of histogram
					// for (int i = 1; i < bin_number; i++)
					// {
					// 	cv::line(hist_image,
					// 			 cv::Point(hist_bin_width * (i - 1), hist_height - cvRound(HOG.at<float>(i - 1))),
					// 			 cv::Point(hist_bin_width * (i), hist_height - cvRound(HOG.at<float>(i))),
					// 			 cv::Scalar(255, 255, 255), 1, 8, 0);

					// 	cv::line(hist_image,
					// 			 cv::Point(hist_bin_width * (i), hist_height),
					// 			 cv::Point(hist_bin_width * (i), hist_height - cvRound(HOG.at<float>(i))),
					// 			 cv::Scalar(0, 255, 0), 1, 8, 0);
					// }

					// cv::namedWindow("HOG", cv::WINDOW_AUTOSIZE);
					// imshow("HOG", hist_image);

					// cv::Point maxloc;
					// double temp;
					// cv::minMaxLoc(HOG, &temp, NULL, NULL, &maxloc);

					// float best_angle_deg = maxloc.y * bin_width;
					// std::vector<float> angles_deg;
					// // angles_deg.push_back(best_angle_deg);

					// for (int row = 0; row < HOG.rows; row++)
					// {
					// 	if (HOG.at<float>(row, 0) > HOG.at<float>(maxloc) * 0.7)
					// 	{
					// 		float angle_deg = row * bin_width;
					// 		angles_deg.push_back(angle_deg);

					// 		std::cout << "Principal Angle: " << angle_deg << std::endl;

					// 		cv::Point center = ROI.tl() + cv::Point(ROI.width / 2, ROI.height / 2);

					// 		float rho = ROI.width / 2 * sqrt(2) + 3;
					// 		float theta = angle_deg / 180 * CV_PI;
					// 		cv::Point pt1 = center + cv::Point(rho * cos(theta), -rho * sin(theta));

					// 		cv::line(image_toshow, center, pt1, cv::Scalar(0, 0, 255), 2);
					// 	}
					// }

					// cv::imshow("findDirections", image_toshow);

					// cv::waitKey(0);
				}

				return 0;
			}

			int Test_findDirections(std::string path)
			{
				cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);
				if (image.empty())
				{
					std::cout << "computeDirection: Read image failed!" << std::endl;
					return -1;
				}

				cv::threshold(image, image, 50, 255, cv::THRESH_BINARY);
				cv::Rect empty_roi;
				return findDirections(image, empty_roi, true);

				// cv::Rect sar_ROI(475, 472, 72, 72);
				// cv::threshold(image, image, 50,255,cv::THRESH_BINARY);
				// return findDirections(image, sar_ROI, true);

				std::vector<cv::Rect> ROI_list;
				ROI_list.push_back(cv::Rect(155, 162, 32, 32));
				ROI_list.push_back(cv::Rect(103, 19, 32, 32));
				ROI_list.push_back(cv::Rect(76, 162, 32, 32));
				ROI_list.push_back(cv::Rect(25, 100, 32, 32));
				ROI_list.push_back(cv::Rect(35, 68, 32, 32));
				ROI_list.push_back(cv::Rect(65, 50, 32, 32));

				for (int i = 0; i < ROI_list.size(); i++)
				{
					// cv::threshold(image, image, 50, 255, cv::THRESH_BINARY);
					// findDirections(image, ROI_list.at(i), true);
					findDirections(image, ROI_list.at(i), false);
				}
				return 0;
			}

		} // end namespace corners
	}
}