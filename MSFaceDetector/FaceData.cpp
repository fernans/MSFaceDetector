#include "FaceData.h"

FaceData::FaceData() {
	reset();
}

void FaceData::reset() { 
	id=-1;
	pos=cv::Rect(0,0,0,0);
	distance=(unsigned long)-1;
}