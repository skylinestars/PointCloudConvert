#ifdef CONVERT_E57
#include "DataFormatE57.h"

using namespace pcc;

pcc::DataFormatE57::DataFormatE57(const std::string& filePath, FileFormat fileFormat):
	DataFormat(filePath, fileFormat)
{
}

pcc::DataFormatE57::~DataFormatE57()
{
	
}

bool pcc::DataFormatE57::OpenFile()
{
	isOpen_ = true;
	hasColor_ = false;
	e57::Reader originalReader(filePath_);
	e57::E57Root originalFileHeader;
	originalReader.GetE57Root(originalFileHeader);
	e57::Data3D originalData3DHeader;
	originalReader.ReadData3D(0, originalData3DHeader);
	const uint64_t cNumPoints = originalData3DHeader.pointCount;
	e57::Data3DPointsDouble originalPointsData(originalData3DHeader);
	auto vectorReader = originalReader.SetUpData3DPointsData(0, 1, originalPointsData);
	for (uint64_t i = 0; i < cNumPoints; ++i)
	{
		uint64_t cNumRead = vectorReader.read();
		if (!originalPointsData.cartesianX)
		{
			continue;
		}
		PointData pointInfo;
		pointInfo.position_[0] = *originalPointsData.cartesianX;
		pointInfo.position_[1] = *originalPointsData.cartesianY;
		pointInfo.position_[2] = *originalPointsData.cartesianZ;
		if (originalPointsData.colorRed)
		{
			hasColor_ = true;
			pointInfo.color_[0] = *originalPointsData.colorRed;
			pointInfo.color_[1] = *originalPointsData.colorGreen;
			pointInfo.color_[2] = *originalPointsData.colorBlue;
			pointInfo.color_[3] = 1.0f;
		}
		if (originalPointsData.intensity)
		{
			pointInfo.intensity_ = *originalPointsData.intensity;
		}
		if (originalPointsData.normalX)
		{
			pointInfo.normal_[0] = *originalPointsData.normalX;
			pointInfo.normal_[1] = *originalPointsData.normalY;
			pointInfo.normal_[2] = *originalPointsData.normalZ;
		}
		pointInfo.index_ = i;
		boundingBox_.Merge(pointInfo.position_[0], pointInfo.position_[1], pointInfo.position_[2]);
		points_.push_back(pointInfo);
	}
	//目前暂时不清楚坐标系的字符串格式，需要测试文件
	//std::string coor = originalFileHeader.coordinateMetadata;
	//printf("coordinateMetadata: %s", coor.c_str());
	vectorReader.close();
	originalReader.Close();
	isOpen_ = false;
	return true;
}

bool pcc::DataFormatE57::CloseFile()
{
	DataFormat::CloseFile();
	return true;
}

int pcc::DataFormatE57::ReadNextPoint()
{
	return -1;
}

#endif