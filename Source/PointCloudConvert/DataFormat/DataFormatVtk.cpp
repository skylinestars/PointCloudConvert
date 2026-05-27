#include "DataFormatVtk.h"
#include "../Tools/StringTool.h"
#include <regex>
#include <iostream>
using namespace std;

pcc::DataFormatVtk::DataFormatVtk(const std::string& filePath, FileFormat fileFormat):
	DataFormat(filePath, fileFormat)
{

}

pcc::DataFormatVtk::~DataFormatVtk()
{
}

bool pcc::DataFormatVtk::OpenFile()
{
	if (isOpen_)
	{
		return false;
	}
	if (file_)
	{
		CloseFile();
	}
	hasColor_ = false;
	pointIndex_ = 0;
	file_ = std::make_shared<std::ifstream>(filePath_, std::ios::binary);
	if (!file_->is_open())
	{
		return false;
	}
	std::string line;
	if (!std::getline(*file_, line))
	{
		std::cout << "ERROR file format" << std::endl;
		return false;
	}
	StringTool::TxtLineNormalize(line);
	versionStr_ = line.substr(23, line.size() - 24);
	if (!std::getline(*file_, line))
	{
		std::cout << "ERROR file format" << std::endl;
		return false;
	}
	if (!std::getline(*file_, dataFormat_))
	{
		std::cout << "ERROR file format" << std::endl;
		return false;
	}
	StringTool::TxtLineNormalize(dataFormat_);

	while (true)
	{
		if (!std::getline(*file_, line))
		{
			return true;
		}
		StringTool::TxtLineNormalize(line);
		if (line.find("POINTS") != std::string::npos)
		{
			//Reader Postion
			ReaderPosition(line);
		}
		else if (line.find("POINT_DATA") != std::string::npos)
		{
			std::vector<std::string> pointDataSplit = StringTool::Split(line.c_str(), ' ');
			if (pointDataSplit.size() < 2)
			{
				return true;
			}
			int pointSize = std::stoi(pointDataSplit[1]);
			if (!std::getline(*file_, line))
			{
				return true;
			}
			if (line.find("COLOR_SCALARS") != std::string::npos)
			{
				//Reader Color
				colorSize_ = pointSize;
				ReaderColor(line);
			}
			else if (line.find("intensity") != std::string::npos)
			{
				//Reader Intensity
				intensitySize_ = pointSize;
				ReaderIntensity(line);
			}
		}
	}
	file_->close();
	file_ = nullptr;
	return true;
}

bool pcc::DataFormatVtk::ReaderIntensity(std::string& line)
{
	std::vector<std::string> lineIntensityInfo = StringTool::Split(line.c_str(), ' ');
	if (lineIntensityInfo.size()<3)
	{
		return false;
	}
	std::string intensityFormat = lineIntensityInfo[2];
	if (dataFormat_.find("ASCII") != std::string::npos)
	{
		return ReaderAsciiIntensity();
	}
	else
	{
		return ReaderBinIntensity();
	}
}

bool pcc::DataFormatVtk::ReaderColor(std::string& line)
{
	std::vector<std::string> lineColorInfo = StringTool::Split(line.c_str(), ' ');
	if (lineColorInfo.size() < 3)
	{
		std::cout << "ERROR: COLOR_SCALARS" << line << std::endl;
		return false;
	}
	int channels = std::stoi(lineColorInfo[2]);
	if (channels != 3 && channels != 4)
	{
		std::cout << "ERROR: Reader Color channels" << channels << std::endl;
		return false;
	}
	hasColor_ = true;
	std::vector<std::string> colorlist;
	if (dataFormat_.find("ASCII") != std::string::npos)
	{
		return ReaderAsciiColor(channels);
	}
	else
	{
		return ReaderBinColor(channels);
	}
}

bool pcc::DataFormatVtk::ReaderPosition(std::string& line)
{
	std::vector<std::string> lineSplit = StringTool::Split(line.c_str(), ' ');
	if (lineSplit.size() != 3)
	{
		std::cout << "ERROR file format POINTS" << std::endl;
		return false;
	}
	amount_ = std::stoi(lineSplit[1]);
	dataType_ = lineSplit[2];
	if (dataFormat_.find("ASCII") != std::string::npos)
	{
		return ReaderAsciiPosition();
	}
	else
	{
		return ReaderBinPosition();
	}
}

bool pcc::DataFormatVtk::ReaderAsciiPosition()
{
	std::vector<std::string> pointStr;
	int64_t index = 0;
	while (true)
	{
		std::string line;
		if (!std::getline(*file_, line))
		{
			return true;
		}
		if (!StringTool::TxtLineNormalize(line))
		{
			std::cout << "ERROR file format:" << line << std::endl;
			return false;
		}
		std::vector<std::string> linePoint = StringTool::Split(line.c_str(), ' ');
		pointStr.insert(pointStr.end(), linePoint.begin(), linePoint.end());
		while (pointStr.size() >= 3)
		{
			if (points_.size() > index)
			{
				PointData& pointData = points_[index];
				pointData.position_[0] = std::stod(pointStr[0]);
				pointData.position_[1] = std::stod(pointStr[1]);
				pointData.position_[2] = std::stod(pointStr[2]);
			}
			else
			{
				PointData pointData;
				pointData.index_ = index;
				pointData.position_[0] = std::stod(pointStr[0]);
				pointData.position_[1] = std::stod(pointStr[1]);
				pointData.position_[2] = std::stod(pointStr[2]);
				points_.push_back(pointData);
			}
			++index;
			pointStr.erase(pointStr.begin(), pointStr.begin() + 3);
		}
		if (index >= amount_)
		{
			return true;
		}
	}
}

bool pcc::DataFormatVtk::ReaderAsciiColor(int channels)
{
	std::vector<std::string> colors;
	int64_t index = 0;
	while (true)
	{
		std::string line;
		if (!std::getline(*file_, line))
		{
			return true;
		}
		if (!StringTool::TxtLineNormalize(line))
		{
			std::cout << "ERROR file format:" << line << std::endl;
			return false;
		}
		std::vector<std::string> linePoint = StringTool::Split(line.c_str(), ' ');
		colors.insert(colors.end(), linePoint.begin(), linePoint.end());
		while (colors.size() >= channels)
		{
			if (points_.size() > index)
			{
				PointData& pd = points_[index];
				pd.color_[0] = std::stof(colors[0]);
				pd.color_[1] = std::stof(colors[1]);
				pd.color_[2] = std::stof(colors[2]);
				if (channels == 4)
				{
					pd.color_[3] = std::stof(colors[3]);
				}
			}
			else
			{
				PointData pointData;
				pointData.index_ = index;
				pointData.color_[0] = std::stof(colors[0]);
				pointData.color_[1] = std::stof(colors[1]);
				pointData.color_[2] = std::stof(colors[2]);
				if (channels == 4)
				{
					pointData.color_[3] = std::stof(colors[3]);
				}
				points_.push_back(pointData);
			}
			colors.erase(colors.begin(), colors.begin() + channels);
			++index;
		}
		if (index >= colorSize_)
		{
			return true;
		}
	}
}

bool pcc::DataFormatVtk::ReaderAsciiIntensity()
{
	std::string line;
	std::getline(*file_, line);//skip "LOOKUP_TABLE default"
	std::vector<std::string> intensitys;
	for (int64_t i=0; i<amount_;)
	{
		if (std::getline(*file_, line))
		{
			return false;
		}
		if (!StringTool::TxtLineNormalize(line))
		{
			std::cout << "ERROR file format:" << line << std::endl;
			return false;
		}
		std::vector<std::string> intenList = StringTool::Split(line.c_str(), ' ');
		intensitys.insert(intensitys.end(), intensitys.begin(), intensitys.end());
		i = intensitys.size();
	}
	if (intensitys.size()!= amount_)
	{
		return false;
	}
	for (int64_t i = 0; i < amount_; ++i)
	{
		PointData& pd = points_[i];
		pd.intensity_ = std::stof(intensitys[i]);
	}
	return true;
}

//字节排序大小端转换
void swap_bytes(void* data, size_t size) 
{
	uint8_t* bytes = reinterpret_cast<uint8_t*>(data);
	for (size_t i = 0; i < size / 2; i++) 
	{
		std::swap(bytes[i], bytes[size - 1 - i]);
	}
}

bool pcc::DataFormatVtk::ReaderBinPosition()
{
	amount_ /= 3;
	for (uint64_t i=0; i< amount_; ++i)
	{
		PointData pd;
		pd.index_ = i;
		for (int j=0; j<3; ++j)
		{
			if (dataType_ == "float")
			{
				float value = 0.0f;
				file_->read(reinterpret_cast<char*>(&value), sizeof(float));
				swap_bytes(&value, sizeof(float));
				pd.position_[j] = value;
			}
			else if (dataType_ == "double")
			{
				double value = 0.0f;
				file_->read(reinterpret_cast<char*>(&value), sizeof(double));
				swap_bytes(&value, sizeof(double));
				pd.position_[j] = value;
			}
			else
			{
				std::cout << "ERROR DataType:" << dataType_ << std::endl;
				return false;
			}	
		}
		if (points_.size()>i)
		{
			points_[i].position_[0] = pd.position_[0];
			points_[i].position_[1] = pd.position_[1];
			points_[i].position_[2] = pd.position_[2];
		}
		else
		{
			points_.push_back(pd);
		}
		
	}
	return true;
}

bool pcc::DataFormatVtk::ReaderBinColor(int channels)
{
	colorSize_ /= channels;
	for (uint64_t i = 0; i < colorSize_; ++i)
	{
		PointData pd;
		pd.index_ = i;
		for (int j=0; j< channels; ++j)
		{
			unsigned char value;
			file_->read(reinterpret_cast<char*>(&value), sizeof(unsigned char));
			swap_bytes(&value, sizeof(unsigned char));
			float* floatPtr;
			floatPtr = reinterpret_cast<float*>(&value);
			pd.color_[j] = *floatPtr;
		}
		if (points_.size() > i)
		{
			points_[i].color_[0] = pd.color_[0];
			points_[i].color_[1] = pd.color_[1];
			points_[i].color_[2] = pd.color_[2];
			points_[i].color_[3] = pd.color_[3];
		}
		else
		{
			points_.push_back(pd);
		}
	}
	return true;
}

bool pcc::DataFormatVtk::ReaderBinIntensity()
{
	intensitySize_ /= 3;
	for (uint64_t i = 0; i < intensitySize_; ++i)
	{
		double intensity = 0;
		if (dataType_ == "float")
		{
			float value = 0.0f;
			file_->read(reinterpret_cast<char*>(&value), sizeof(float));
			swap_bytes(&value, sizeof(float));
			intensity = value;
		}
		else if (dataType_ == "double")
		{
			double value = 0.0f;
			file_->read(reinterpret_cast<char*>(&value), sizeof(double));
			swap_bytes(&value, sizeof(double));
			intensity = value;
		}
		else
		{
			std::cout << "ERROR DataType:" << dataType_ << std::endl;
			return false;
		}
		if (points_.size() > i)
		{
			PointData& pd = points_[i];
			pd.intensity_ = intensity;
		}
		else
		{
			PointData pd;
			pd.intensity_ = intensity;
			points_.push_back(pd);
		}
	}
	return true;
}


bool pcc::DataFormatVtk::CloseFile()
{
	DataFormat::CloseFile();
	return true;
}

int pcc::DataFormatVtk::ReadNextPoint()
{
	return -1;
}



