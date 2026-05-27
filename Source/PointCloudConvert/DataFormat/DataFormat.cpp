#include "DataFormat.h"
#include "../Tools/FileTool.h"
#include "../Tools/StringTool.h"
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif
#include <fstream>

using namespace pcc;
using namespace std;
DataFormat::DataFormat(const std::string& filePath, FileFormat fileFormat) :
	filePath_(filePath),
	isOpen_(false),
	fileFormat_(fileFormat),
	hasColor_(false)
{
#ifdef _WIN32
	bool hasChinese = StringTool::ContainsChinese(filePath.c_str());
	if (hasChinese)
	{
		std::string suff="";
		std::string tempName = "pcc";
		char	strTmpPath[MAX_PATH];
		GetTempPath(sizeof(strTmpPath), strTmpPath);
		FileTool::GetFileSuffix(filePath, suff);
		std::string tempFile = "";
		tempFile.append(strTmpPath);
		tempFile.append(tempName);
		tempFile.append(".");
		tempFile.append(suff);
		unsigned int fileIndex = 0;
		while (FileTool::FileExists(tempFile))
		{
			tempName.append(std::to_string(fileIndex));
			tempFile.clear();
			tempFile.append(strTmpPath);
			tempFile.append(tempName);
			tempFile.append(".");
			tempFile.append(suff);
			fileIndex++;
		}

		if (!FileTool::PCCCopyFile(filePath_, tempFile))
		{
			std::cout << "ERROR Copy file" << std::endl;
		}
		else
		{
			hasCopy_ = true;
			filePath_.clear();
			filePath_.append(tempFile);
		}
		
	}
#endif
}

pcc::DataFormat::~DataFormat()
{
	points_.clear();
}

bool pcc::DataFormat::CloseFile()
{
	if (hasCopy_)
	{
#ifdef _WIN32
		DeleteFile(filePath_.c_str());
#endif // _WIN32

	}
	return true;
}

void pcc::DataFormat::ReadAllPoint()
{
	int readRes = 1;
	int pointIndex_ = 0;
	while (readRes >= 0)
	{
		readRes = ReadNextPoint();
		if (readRes > 0)
		{
			points_.push_back(pointInfo_);
		}
	}
	ColorNormalize();
}

void pcc::DataFormat::Dump(const std::string& saveFileName)
{
	
	double x = points_[0].position_[0];
	double y = points_[0].position_[1];
	double z = points_[0].position_[2];
	std::string printStr = "";// "index pos.x pos.y pos.z rgb.r rgb.g rgb.b intensity \n";
	for (auto& point : points_)
	{
		point.position_[0] = (point.position_[0] - x) * 100;
		point.position_[1] = (point.position_[1] - y) * 100;
		point.position_[2] = (point.position_[2] - z) * 100;
		//printStr.append(std::to_string(point.index_));
		//printStr.append(" ");
		printStr.append(std::to_string(point.position_[0]));
		printStr.append(" ");
		printStr.append(std::to_string(point.position_[1]));
		printStr.append(" ");
		printStr.append(std::to_string(point.position_[2]));
		if (hasColor_)
		{
			printStr.append(" ");
			printStr.append(std::to_string(point.color_[0]));
			printStr.append(" ");
			printStr.append(std::to_string(point.color_[1]));
			printStr.append(" ");
			printStr.append(std::to_string(point.color_[2]));
		}
		//printStr.append(" ");
		//printStr.append(std::to_string(point.intensity_));
		printStr.append("\n");
	}
	if (saveFileName.size() > 1)
	{
		FileTool::SaveFile(saveFileName, printStr);
	}
	else
	{
		std::cout << printStr << std::endl;
	}
}

void pcc::DataFormat::GetCoordinateDescription(std::string& name, std::string& code)
{
	name.clear();
	code.clear();
	name.append(epsgName_);
	code.append(epsgCode_);
}

//目前不需要BoudingBox
//void pcc::DataFormat::UpdateBoundingBox(const RCVector3d& position)
//{
//	if (boundingBoxMin_.x > position.x) boundingBoxMin_.x = position.x;
//	if (boundingBoxMin_.y > position.y) boundingBoxMin_.y = position.y;
//	if (boundingBoxMin_.z > position.z) boundingBoxMin_.z = position.z;
//	if (boundingBoxMax_.x < position.x) boundingBoxMax_.x = position.x;
//	if (boundingBoxMax_.y < position.y) boundingBoxMax_.y = position.y;
//	if (boundingBoxMax_.z < position.z) boundingBoxMax_.z = position.z;
//}

bool pcc::DataFormat::IsPointCloud()
{
	std::ifstream f(filePath_);
	if (!f.is_open())
	{
		std::cout << "Can not open file:" << filePath_ << std::endl;
		return false;
	}
	else
	{
		f.close();
		return true;
	}
}

int pcc::DataFormat::GetColorByIntensity(const float intensity)
{
	float color = intensity;
	if (intensity > 1.0 || intensity < 0.0) 
	{
		color = intensity / 1000;
		//return 255;
	}
	return static_cast<int>(255.0 * color);
}

void pcc::DataFormat::ColorNormalize()
{
	if (!hasColor_)
	{
		return;
	}
	float normalNum = 255.0f;
	bool isNormal = false;
	unsigned loop = points_.size() > 100 ? 10 : points_.size();
	for (unsigned i = 1; i < loop; ++i)
	{
		if (points_.at(i).color_[0] > 255.0f ||
			points_.at(i).color_[1] > 255.0f ||
			points_.at(i).color_[2] > 255.0f)
		{
			isNormal = false;
			normalNum = 65535.0f;
			break;
		}else if ((points_.at(i).color_[0] > 0 && points_.at(i).color_[0] < 1.0f) ||
				  (points_.at(i).color_[1] > 0 && points_.at(i).color_[1] < 1.0f) ||
				  (points_.at(i).color_[2] > 0 && points_.at(i).color_[2] < 1.0f))
		{
			isNormal = true;
			break;
		}
	}
	if (isNormal)
	{
		return;
	}

	for (int i=0; i< points_.size(); ++i)
	{
		points_[i].color_[0] /= normalNum;
		points_[i].color_[1] /= normalNum;
		points_[i].color_[2] /= normalNum;
		points_[i].index_ = i;
	}
}


