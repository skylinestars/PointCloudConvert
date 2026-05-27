#include "DataFormatPcd.h" 
#include "../Tools/StringTool.h"
#include "../Tools/FileTool.h"
#include <iostream>

const std::string VERSION = "VERSION";
const std::string FIELDS = "FIELDS";
const std::string SIZE = "SIZE";
const std::string TYPE = "TYPE";
const std::string COUNT = "COUNT";
const std::string WIDTH = "WIDTH";
const std::string HEIGHT = "HEIGHT";
const std::string VIEWPOINT = "VIEWPOINT";
const std::string POINTS = "POINTS";
const std::string DATA = "DATA";


pcc::DataFormatPcd::DataFormatPcd(const std::string& filePath, FileFormat fileFormat) :
	DataFormat(filePath, fileFormat)
{
}

pcc::DataFormatPcd::~DataFormatPcd()
{
}

unsigned char pcc::DataFormatPcd::GetUchar(std::ifstream& file)
{
	unsigned char ctrl;
	file.read(reinterpret_cast<char*>(&ctrl), sizeof(ctrl));
	return ctrl;
}

void pcc::DataFormatPcd::WriteUchar(std::ofstream& stream, const unsigned char* data, int length)
{
	stream.write(reinterpret_cast<const char*>(data), length);
}

bool pcc::DataFormatPcd::DecompressPcd(std::ifstream& file)
{
	//二进制压缩，先解析压缩前的数据量和压缩后数据量
	int compressedSize = 0;  //压缩之后的长度
	int decompressedSize = 0;  //解压之后的长度
	file.read(reinterpret_cast<char*>(&compressedSize), sizeof(compressedSize));
	std::cout << "压缩之后的长度:" << compressedSize << std::endl;
	file.read(reinterpret_cast<char*>(&decompressedSize), sizeof(decompressedSize));
	std::cout << "解压之后的长度:" << decompressedSize << std::endl;
	int iidx = 0;
	int oidx = 0;
	int inputLength = compressedSize;
	int outputLength = decompressedSize;
	std::vector<unsigned char> output(outputLength);
	do
	{
		size_t ctrl = GetUchar(file);
		iidx++;
		if (ctrl < (1 << 5))
		{
			ctrl++;

			if (oidx + ctrl > outputLength)
			{
				return false;
			}
			do
			{
				output[oidx++] = GetUchar(file);
				iidx++;
			} while ((--ctrl) != 0);
		}
		else
		{
			size_t len = ctrl >> 5;
			int reference = (int)(oidx - ((ctrl & 0x1f) << 8) - 1);
			if (len == 7)
			{
				len += GetUchar(file);
				iidx++;
			}
			reference -= GetUchar(file);
			iidx++;
			if (oidx + len + 2 > outputLength)
			{
				return false;
			}
			if (reference < 0)
			{
				return false;
			}
			output[oidx++] = output[reference++];
			output[oidx++] = output[reference++];
			do
				output[oidx++] = output[reference++];
			while ((--len) != 0);
		}
	} while (iidx < inputLength);
	GetDataFromDecompressPcd(output);
	return true;
}

void pcc::DataFormatPcd::GetDataFromDecompressPcd(const std::vector<unsigned char>& output)
{
	using namespace pcc;
	currentIndex_ = 0;
	for (int i=0; i< pcdHeader_.fields_.size(); ++i)
	{
		int bufferSize = pcdHeader_.size_[i];
		switch (pcdHeader_.fields_[i])
		{
		case PCDFieldEnum::X:
			for (int j=0; j< pcdHeader_.points_; ++j)
			{
				pcc::FieldValue fieldValue = GetFieldValue( bufferSize, 'F', output);
				PointData pointInfo;
				pointInfo.index_ = j;
				pointInfo.position_[0] = fieldValue.floatValue_;
				AddPointData(pointInfo, PCDFieldEnum::X);
			}
			break;
		case PCDFieldEnum::Y:
			for (int j = 0; j < pcdHeader_.points_; ++j)
			{
				pcc::FieldValue fieldValue = GetFieldValue(bufferSize, 'F', output);
				PointData pointInfo;
				pointInfo.index_ = j;
				pointInfo.position_[1] = fieldValue.floatValue_;
				AddPointData(pointInfo, PCDFieldEnum::Y);
			}
			break;
		case PCDFieldEnum::Z:
			for (int j = 0; j < pcdHeader_.points_; ++j)
			{
				pcc::FieldValue fieldValue = GetFieldValue(bufferSize, 'F', output);
				PointData pointInfo;
				pointInfo.index_ = j;
				pointInfo.position_[2] = fieldValue.floatValue_;
				AddPointData(pointInfo, PCDFieldEnum::Z);
			}
			break;
		case PCDFieldEnum::INTENSITY:
			for (int j = 0; j < pcdHeader_.points_; ++j)
			{
				pcc::FieldValue fieldValue = GetFieldValue(bufferSize, 'F', output);
				PointData pointInfo;
				pointInfo.index_ = j;
				pointInfo.intensity_ = fieldValue.floatValue_;
				AddPointData(pointInfo, PCDFieldEnum::INTENSITY);
			}
			break;
		case PCDFieldEnum::RGB:
			for (int j = 0; j < pcdHeader_.points_; ++j)
			{
				pcc::FieldValue fieldValue = GetFieldValue(bufferSize, 'U', output);
				PointData pointInfo;
				pointInfo.index_ = j;
				ConvertToColor(pointInfo, fieldValue.uValue_);
				AddPointData(pointInfo, PCDFieldEnum::RGB);
			}
			break;
		case PCDFieldEnum::RGBA:
			for (int j = 0; j < pcdHeader_.points_; ++j)
			{
				pcc::FieldValue fieldValue = GetFieldValue(bufferSize, 'U', output);
				PointData pointInfo;
				pointInfo.index_ = j;
				ConvertToColor(pointInfo, fieldValue.uValue_, true);
				AddPointData(pointInfo, PCDFieldEnum::RGBA);
			}
			break;
		case PCDFieldEnum::TIMESTAMP:
			break;
		case PCDFieldEnum::NORMAL_X:
			break;
		case PCDFieldEnum::NORMAL_Y:
			break;
		case PCDFieldEnum::NORMAL_Z:
			break;
		case PCDFieldEnum::J1:
			break;
		case PCDFieldEnum::J2:
			break;
		case PCDFieldEnum::J3:
			break;
		default:
			break;
		}
	}
}

void pcc::DataFormatPcd::GetDataFromBinaryPcd(std::ifstream& file)
{
	for (int i=0; i<pcdHeader_.points_; ++i)
	{
		PointData pointInfo;
		pointInfo.index_ = i;
		for (int j=0; j<pcdHeader_.fields_.size(); ++j)
		{
			int bufferSize = pcdHeader_.size_[j];
			switch (pcdHeader_.fields_[j])
			{
			case PCDFieldEnum::X:
			{
				float filedDataX = 0.0f;
				file.read(reinterpret_cast<char*>(&filedDataX), sizeof(bufferSize));
				pointInfo.position_[0] = filedDataX;
				break;
			}
			case PCDFieldEnum::Y:
			{
				float filedDataY = 0.0f;
				file.read(reinterpret_cast<char*>(&filedDataY), sizeof(bufferSize));
				pointInfo.position_[1] = filedDataY;
				break;
			}
			case PCDFieldEnum::Z:
			{
				float filedDataZ = 0.0f;
				file.read(reinterpret_cast<char*>(&filedDataZ), sizeof(bufferSize));
				pointInfo.position_[2] = filedDataZ;
				break;
			}
			case PCDFieldEnum::RGB:
			{
				unsigned int filedDataRGB = 0;
				file.read(reinterpret_cast<char*>(&filedDataRGB), sizeof(bufferSize));
				ConvertToColor(pointInfo, filedDataRGB);
				break;
			}case PCDFieldEnum::RGBA:
			{
				unsigned int filedDataRGB = 0;
				file.read(reinterpret_cast<char*>(&filedDataRGB), sizeof(bufferSize));
				ConvertToColor(pointInfo, filedDataRGB, true);
				break;
			}
			case PCDFieldEnum::INTENSITY:
			{
				float filedDataI = 0.0f;
				file.read(reinterpret_cast<char*>(&filedDataI), sizeof(bufferSize));
				pointInfo.intensity_ = filedDataI;
				break;
			}
			default:
			{
				float dataD = 0.0f;
				file.read(reinterpret_cast<char*>(&dataD), sizeof(bufferSize));
				break;
			}
			}
		}
		boundingBox_.Merge(pointInfo.position_[0], pointInfo.position_[1], pointInfo.position_[2]);
		points_.push_back(pointInfo);
	
	}
}

pcc::PCDFieldEnum pcc::DataFormatPcd::GetPCDFieldEnum(const std::string& fileName)
{
	//x y z rgb intensity timestamp normal_x、normal_y、normal_z j1、j2、j3
	if (fileName == "x")
	{
		return pcc::PCDFieldEnum::X;
	}
	else if (fileName == "y")
	{
		return pcc::PCDFieldEnum::Y;
	}
	else if (fileName == "z")
	{
		return pcc::PCDFieldEnum::Z;
	}
	else if (fileName == "rgb")
	{
		hasColor_ = true;
		return pcc::PCDFieldEnum::RGB;
	}
	else if (fileName == "rgba")
	{
		hasColor_ = true;
		return pcc::PCDFieldEnum::RGBA;
	}
	else if (fileName == "intensity")
	{
		return pcc::PCDFieldEnum::INTENSITY;
	}
	else if (fileName == "timestamp")
	{
		return pcc::PCDFieldEnum::TIMESTAMP;
	}
	else if (fileName == "normal_x")
	{
		return pcc::PCDFieldEnum::NORMAL_X;
	}
	else if (fileName == "normal_y")
	{
		return pcc::PCDFieldEnum::NORMAL_Y;
	}
	else if (fileName == "normal_z")
	{
		return pcc::PCDFieldEnum::NORMAL_Z;
	}
	else if (fileName == "j1")
	{
		return pcc::PCDFieldEnum::J1;
	}
	else if (fileName == "j2")
	{
		return pcc::PCDFieldEnum::J2;
	}
	else if (fileName == "j3")
	{
		return pcc::PCDFieldEnum::J3;
	}
	else
	{
		return pcc::PCDFieldEnum::NONE;
	}
}

pcc::FieldValue pcc::DataFormatPcd::GetFieldValue(int size, char type, const std::vector<unsigned char>& output)
{
	pcc::FieldValue fieldValue;
	fieldValue.floatValue_ = 0.0f;
	int maxLoop = currentIndex_ + size;
	std::vector<unsigned char> byteData(size);
	int byteDataIndex = 0;
	for (int i = currentIndex_; i < maxLoop; ++i)
	{
		byteData[byteDataIndex] = output[i];
		++byteDataIndex;
	}
	switch (type)
	{
	case 'F':
		float* floatPtr;
		floatPtr = reinterpret_cast<float*>(&byteData[0]);
		fieldValue.floatValue_ = *floatPtr;
		break;
	case 'U':
		unsigned int* uPtr;
		uPtr = reinterpret_cast<unsigned int*>(&byteData[0]);
		fieldValue.uValue_ = *uPtr;
		break;
	case 'I':
		int* iPtr;
		iPtr = reinterpret_cast<int*>(&byteData[0]);
		fieldValue.intValue_ = *iPtr;
		break;
	default:
		break;
	}
	currentIndex_ += size;
	return fieldValue;
}

bool isRmove(pcc::PointData& pointData)
{
	if (std::to_string(pointData.position_[0]) == "nan")
	{
		return true;
	}
	return false;
}

void pcc::DataFormatPcd::RmoveNaNPoint()
{
	points_.erase(std::remove_if(points_.begin(), points_.end(), isRmove), points_.end());
}

void pcc::DataFormatPcd::GetDataFromAscii(std::ifstream& file)
{
	for (int i=0;i<pcdHeader_.points_;++i)
	{
		std::string line;
		std::istream& is = std::getline(file, line);
		if (is)
		{
			std::vector<std::string> lineVec = StringTool::Split(line.c_str(), ' ');
			{
				PointData pointData;
				pointData.index_ = i;
				for (int j=0; j< pcdHeader_.fields_.size(); ++j)
				{
					switch (pcdHeader_.fields_[j])
					{
					case PCDFieldEnum::X:
						pointData.position_[0] = std::stod(lineVec[j]);
						break;
					case PCDFieldEnum::Y:
						pointData.position_[1] = std::stod(lineVec[j]);
						break;
					case PCDFieldEnum::Z:
						pointData.position_[2] = std::stod(lineVec[j]);
						break;
					case PCDFieldEnum::RGB:
						pointData.color_[0] = std::stof(lineVec[j]);
						pointData.color_[1] = std::stof(lineVec[j+1]);
						pointData.color_[2] = std::stof(lineVec[j+2]);
						break;
					case PCDFieldEnum::INTENSITY:
						pointData.intensity_ = std::stof(lineVec[j]);
						break;
					default:
						break;
					}
				}
				boundingBox_.Merge(pointData.position_[0], pointData.position_[1], pointData.position_[2]);
				points_.push_back(pointData);
			}
		}
	}
}

void pcc::DataFormatPcd::ConvertToColor(PointData& pointData, unsigned int color, bool hasA)
{
	if (hasA)
	{
		pointData.color_[3] = (color >> 24) & 0xFF; 
		pointData.color_[0] = (color >> 16) & 0xFF; 
		pointData.color_[1] = (color >> 8) & 0xFF; 
		pointData.color_[2] = color & 0xFF;
	}
	else
	{
		pointData.color_[0] = (color >> 16) & 0xFF;
		pointData.color_[1] = (color >> 8) & 0xFF;
		pointData.color_[2] = color & 0xFF;
	}
	       
}

void pcc::DataFormatPcd::AddPointData(const PointData& pointData, PCDFieldEnum fieldEnum)
{
	if (points_.size() >= (pointData.index_+1))
	{
		switch (fieldEnum)
		{
		case PCDFieldEnum::X:
			points_[pointData.index_].position_[0] = pointData.position_[0];
			break;
		case PCDFieldEnum::Y:
			points_[pointData.index_].position_[1] = pointData.position_[1];
			break;
		case PCDFieldEnum::Z:
			points_[pointData.index_].position_[2] = pointData.position_[2];
			break;
		case PCDFieldEnum::RGB:
			points_[pointData.index_].color_[0] = pointData.color_[0];
			points_[pointData.index_].color_[1] = pointData.color_[1];
			points_[pointData.index_].color_[2] = pointData.color_[2];
			break;
		case PCDFieldEnum::RGBA:
			points_[pointData.index_].color_[0] = pointData.color_[0];
			points_[pointData.index_].color_[1] = pointData.color_[1];
			points_[pointData.index_].color_[2] = pointData.color_[2];
			points_[pointData.index_].color_[3] = pointData.color_[3];
			break;
		case PCDFieldEnum::INTENSITY:
			points_[pointData.index_].intensity_ = pointData.intensity_;
			break;
		default:
			break;

		}
	}
	else
	{
		boundingBox_.Merge(pointData.position_[0], pointData.position_[1], pointData.position_[2]);
		points_.push_back(pointData);
	}
}


bool pcc::DataFormatPcd::OpenFile()
{
	int dataPos = 0;
	hasColor_ = false;
	std::ifstream file(filePath_, std::ios::binary);
	//file_ = std::make_shared<std::ifstream>(filePath_, std::ios::binary);
	const int HEADLINENUM = 11;
	if (file.is_open())
	{
		//读取head
		for (unsigned i = 0U; i < HEADLINENUM; ++i)
		{
			std::string line;
			std::istream& is = std::getline(file, line);
			if (!is)
			{
				return false;
			}
			if (i == 0)
			{
				continue;
			}
			std::vector<std::string> lineVec = StringTool::Split(line.c_str(), ' ');
			if (lineVec.size() < 2)
			{
				continue;
			}
			if (lineVec[0] == VERSION)
			{
				pcdHeader_.version_ = std::stof(lineVec[1]);
			}
			else if (lineVec[0] == FIELDS)
			{
				for (unsigned j = 1U; j < lineVec.size(); ++j)
				{
					pcdHeader_.fields_.push_back(GetPCDFieldEnum(lineVec[j]));
				}
			}
			else if (lineVec[0] == SIZE)
			{
				for (unsigned j = 1U; j < lineVec.size(); ++j)
				{
					pcdHeader_.size_.push_back(std::stoi(lineVec[j]));
				}
			}
			else if (lineVec[0] == TYPE)
			{
				for (unsigned j = 1U; j < lineVec.size(); ++j)
				{
					pcdHeader_.type_.push_back(lineVec[j].at(0));
				}
			}
			else if (lineVec[0] == COUNT)
			{
				for (unsigned j = 1U; j < lineVec.size(); ++j)
				{
					pcdHeader_.count_.push_back(std::stoi(lineVec[j]));
				}
			}
			else if (lineVec[0] == WIDTH)
			{
				pcdHeader_.width_ = std::stoi(lineVec[1]);
			}
			else if (lineVec[0] == HEIGHT)
			{
				pcdHeader_.height_ = std::stoi(lineVec[1]);
			}
			else if (lineVec[0] == VIEWPOINT)
			{
				unsigned index = 0U;
				for (unsigned j = 1U; j < lineVec.size(); ++j)
				{
					pcdHeader_.viewpoint_[index] = std::stof(lineVec[j]);
					++index;
				}
			}
			else if (lineVec[0] == POINTS)
			{
				pcdHeader_.points_ = std::stoi(lineVec[1]);
			}
			else if (lineVec[0] == DATA)
			{
				pcdHeader_.data_ = lineVec[1];
			}
			else
			{
				file.close();
				std::cout << "ERROR Line" << std::endl;
				return false;
			}
		}
	}
	if (pcdHeader_.data_ == "ascii")
	{
		//读取文本形式的数据
		GetDataFromAscii(file);
	}else if (pcdHeader_.data_ == "binary_compressed")
	{
		//读取压缩的二进制数据
		DecompressPcd(file);
	}
	else if (pcdHeader_.data_ == "binary")
	{
		//读取二进制数据
		GetDataFromBinaryPcd(file);
	}
	RmoveNaNPoint();
	file.close();
	return true;
}

bool pcc::DataFormatPcd::CloseFile()
{
	DataFormat::CloseFile();
	//pcd文件关闭放到了OpenFile中
	return false;
}

int pcc::DataFormatPcd::ReadNextPoint()
{
	//pcd文件解析的内容放到了OpenFile中
	return -1;
}
