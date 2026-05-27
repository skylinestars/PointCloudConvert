#include "DataFormatTxt.h"
#include "../Tools/StringTool.h"
using namespace std;

pcc::DataFormatTxt::DataFormatTxt(const std::string& filePath, FileFormat fileFormat):
	DataFormat(filePath, fileFormat)
{

}

pcc::DataFormatTxt::~DataFormatTxt()
{
}

bool pcc::DataFormatTxt::OpenFile()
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
	file_ = std::make_shared<std::ifstream>(filePath_);
	if (file_->is_open())
	{
		isOpen_ = true;
		return true;
	}
	return false;
}

bool pcc::DataFormatTxt::CloseFile()
{
	if (file_)
	{
		file_->close();
		file_ = nullptr;
	}
	isOpen_ = false;
	DataFormat::CloseFile();
	return true;
}

int pcc::DataFormatTxt::ReadNextPoint()
{
	if (!file_ || !isOpen_)
	{
		return -1;
	}

	std::string line;
	std::istream& is = std::getline(*file_, line);
	if (!is)
	{
		return -1;
	}
	//字符串规整化
	if (!StringTool::TxtLineNormalize(line))
	{
		return 0;
	}
	pointInfo_.Clear();
	std::vector<std::string> lineSplit = StringTool::Split(line.c_str(), ' ');
	if (lineSplit.size() < 3)
	{
		return -1;
	}
	pointInfo_.position_[0] = std::stod(lineSplit[0]);
	pointInfo_.position_[1] = std::stod(lineSplit[1]);
	pointInfo_.position_[2] = std::stod(lineSplit[2]);
	if (lineSplit.size() == 4)//xyz I
	{
		pointInfo_.intensity_ = std::stof(lineSplit[3]);
	}
	else if (lineSplit.size() == 6)//xyz rgb
	{
		hasColor_ = true;
		pointInfo_.color_[0] = std::stof(lineSplit[3]);
		pointInfo_.color_[1] = std::stof(lineSplit[4]);
		pointInfo_.color_[2] = std::stof(lineSplit[5]);
	}
	else if (lineSplit.size() == 7)//xyz I rgb：pts类型的文件每行默认排序
	{
		hasColor_ = true;
		pointInfo_.intensity_ = std::stof(lineSplit[3]);
		pointInfo_.color_[0] = std::stof(lineSplit[4]);
		pointInfo_.color_[1] = std::stof(lineSplit[5]);
		pointInfo_.color_[2] = std::stof(lineSplit[6]);
	}
	boundingBox_.Merge(pointInfo_.position_[0], pointInfo_.position_[1], pointInfo_.position_[2]);
	pointInfo_.index_ = pointIndex_;
	pointIndex_++;
	return 1;
}

bool pcc::DataFormatTxt::IsPointCloud()
{
	std::vector<std::string> lines;
	char x;
	std::ifstream f(filePath_, std::ios::ate);
	std::string line;
	int testLineNum = 10;//从文件末尾倒着测试10行数据是否包含f字符
	bool isPointCloud = true;
	if (f.is_open()) 
	{

		std::streampos size = f.tellg();
		for (int var = 1; var <= size; var++)
		{
			f.seekg(-var, std::ios::end);
			f.get(x);

			if (x == 0)
			{
				continue;
			}
			
			if (x == '\n')
			{
				std::string templine = line;
				if (templine.size() > 0)
				{
					lines.push_back(templine);
				}
				line = "";
				--testLineNum;
				if (testLineNum<=0)
				{
					break;
				}
			}
			else
			{
				line = x + line;
			}
			x = 0;
		}
		f.close();
	}
	if (testLineNum==10)
	{
		lines.push_back(line);
	}
	for (auto& temp : lines)
	{
		if (!StringTool::TxtLineNormalize(temp))
		{
			isPointCloud = false;
			break;
		}
		else
		{
			std::vector<std::string> lineSplit = StringTool::Split(temp.c_str(), ' ');
			if (lineSplit.size()<3)
			{
				isPointCloud = false;
				break;
			}
		}
	}
	return isPointCloud;
}

