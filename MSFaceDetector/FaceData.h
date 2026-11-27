#ifndef __FACEDATA_H__
#define __FACEDATA_H__

#include <opencv2/core/core.hpp>

class FaceData {
public:
	FaceData();
	void reset();

	int id;
	cv::Rect pos;
	unsigned long distance;

}; 

#endif
