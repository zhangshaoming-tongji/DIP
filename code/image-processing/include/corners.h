#ifndef _CVRSG_KONGZI_CORNERS_H
#define _CVRSG_KONGZI_CORNERS_H

#include <iostream>
#include <sstream>
#include <vector>

#include "utilities.h"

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
			int multiScaleKeyPoints(std::string path);

			inline int getKsizeFromSigma(float sigma);

			int multiScaleDOGCorner(std::string path);
			int multiScaleCorner(std::string path);

			int harrisCorner(std::string path);
			int siftCorners(const std::string &path);

			int extractSIFTAndMatch(const std::string &path1, const std::string &path2);


			double harrisCornerScore(std::string path);
			double harrisCornerScore20220516(std::string path);

			void harrisCornerDetector();
			
			int siftCornerDetector(std::string path);
			int siftMatch(const std::string &path1, const std::string &path2);


			int findDirections(const cv::Mat& image, cv::Rect& ROI, bool is_binary = false);
			int findDirectionsUsingHOG(const cv::Mat& image, cv::Rect ROI) ;
			int Test_findDirections(std::string path);


			
		
		}
	}
}

#endif //_CVRSG_KONGZI_CORNERS_H
