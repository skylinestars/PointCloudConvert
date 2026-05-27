#include "DataFormatObj.h"
#include "../Tools/StringTool.h"
pcc::DataFormatObj::DataFormatObj(const std::string& filePath, FileFormat fileFormat):
	DataFormat(filePath, fileFormat)
{
	
}

bool pcc::DataFormatObj::OpenFile()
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

bool pcc::DataFormatObj::CloseFile()
{
	if (file_)
	{
		file_->close();
		file_ = nullptr;
	}
	isOpen_ = false;
	DataFormat::CloseFile();
	return false;
}

int pcc::DataFormatObj::ReadNextPoint()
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
	if (line.at(0) != 'v')
	{
		return 0;
	}
	pointInfo_.Clear();
	std::vector<std::string> lineSplit = StringTool::Split(line.c_str(), splitFormat_);
	if (lineSplit.size()<4)
	{
		return 0;
	}
	pointInfo_.position_[0] = std::stod(lineSplit.at(1));
	pointInfo_.position_[1] = std::stod(lineSplit.at(2));
	pointInfo_.position_[2] = std::stod(lineSplit.at(3));
	pointInfo_.index_ = pointIndex_;
	boundingBox_.Merge(pointInfo_.position_[0], pointInfo_.position_[1], pointInfo_.position_[2]);
	pointIndex_++;
	return 1;
}

bool pcc::DataFormatObj::IsPointCloud()
{
	char x;
	std::ifstream f(filePath_, std::ios::ate);
	std::string line;
	int testLineNum = 10;//从文件末尾倒着测试10行数据是否包含f字符
	bool isPointCloud = true;
	if (f.is_open()) {

		std::streampos size = f.tellg();
		for (int var = 1; var <= size; var++) 
		{
			f.seekg(-var, std::ios::end);
			f.get(x);

			if (x == 0) 
			{
				continue;
			}
			if (x == 'f')
			{
				//包含面，不是点云
				isPointCloud = false;
				break;
			}
			if (x == '\n') 
			{
				std::string templine = line;
				if (templine.size() > 0) 
				{
					testLineNum--;
					if (testLineNum<=0)
					{
						break;
					}
				}
				line = "";
			}
			else 
			{
				line = x + line;
			}
			x = 0;
		}
		f.close();
	}
	return isPointCloud;
}
