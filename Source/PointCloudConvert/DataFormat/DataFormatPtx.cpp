#include "DataFormatPtx.h"
#include "../Tools/StringTool.h"
#include <iostream>

pcc::DataFormatPtx::DataFormatPtx(const std::string& filePath, FileFormat fileFormat):
	DataFormat(filePath, fileFormat)
{
}

pcc::DataFormatPtx::~DataFormatPtx()
{
}

bool pcc::DataFormatPtx::OpenFile()
{
	if (isOpen_)
	{
		return false;
	}
	if (file_)
	{
		CloseFile();
	}
	pointInfo_.Clear();
	ptxHeader_.Clear();
	hasColor_ = false;
	pointIndex_ = 0;
	file_ = std::make_shared<std::ifstream>(filePath_);
	if (!file_->is_open())
	{
		return false;
	}
	isOpen_ = true;
	return true;
}

bool pcc::DataFormatPtx::ReaderHeader()
{
	std::string line;
	//reader rows
	if (!std::getline(*file_, line))
	{
		std::cout << "ERROR getline rows" << std::endl;
		return false;
	}
	int rows = std::stoi(line);
	if (rows == 0)
	{
		std::cout << "ERROR PTX Reader rows" << std::endl;
		return false;
	}
	ptxHeader_.rows_ = rows;
	//reader scannerPos
	if (!std::getline(*file_, line))
	{
		std::cout << "ERROR getline scannerPos" << std::endl;
		return false;
	}
	std::vector<std::string> lineSplit = StringTool::Split(line.c_str(), ' ');
	if (lineSplit.size() < 3)
	{
		std::cout << "ERROR PTX Reader scannerPos" << std::endl;
		return false;
	}

	ptxHeader_.scannerPos_[0] = std::stod(lineSplit[0]);
	ptxHeader_.scannerPos_[1] = std::stod(lineSplit[1]);
	ptxHeader_.scannerPos_[2] = std::stod(lineSplit[2]);
	//reader scannerTran_
	for (Index i = 0; i < 3; ++i)
	{
		if (!std::getline(*file_, line))
		{
			std::cout << "ERROR getline scannerTran" << std::endl;
			return false;
		}
		std::vector<std::string> scannerTranSp = StringTool::Split(line.c_str(), ' ');
		if (scannerTranSp.size() < 3)
		{
			std::cout << "ERROR PTX Reader scannerTran" << std::endl;
			return false;
		}
		ptxHeader_.scannerTran_(i, 0) = std::stod(scannerTranSp[0]);
		ptxHeader_.scannerTran_(i, 1) = std::stod(scannerTranSp[1]);
		ptxHeader_.scannerTran_(i, 2) = std::stod(scannerTranSp[2]);
	}
	//reader pointTran_
	for (Index i = 0; i < 4; ++i)
	{
		if (!std::getline(*file_, line))
		{
			std::cout << "ERROR getline pointTran" << std::endl;
			return false;
		}
		std::vector<std::string> pointTranSp = StringTool::Split(line.c_str(), ' ');
		if (pointTranSp.size() < 4)
		{
			std::cout << "ERROR PTX Reader pointTran" << std::endl;
			return false;
		}
		ptxHeader_.pointTran_(i, 0) = std::stod(pointTranSp[0]);
		ptxHeader_.pointTran_(i, 1) = std::stod(pointTranSp[1]);
		ptxHeader_.pointTran_(i, 2) = std::stod(pointTranSp[2]);
		ptxHeader_.pointTran_(i, 3) = std::stod(pointTranSp[3]);
	}
	ptxHeader_.hasHeader_ = true;
	return true;
}


bool pcc::DataFormatPtx::CloseFile()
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

int pcc::DataFormatPtx::ReadNextPoint()
{
	if (!file_ || !isOpen_)
	{
		return -1;
	}
	std::string line;
	if (!std::getline(*file_, line))
	{
		return -1;
	}

	if (line.find(' ')==std::string::npos)
	{
		int columns = std::stoi(line);
		ptxHeader_.columns_ = columns;
		if (!ReaderHeader())
		{
			return -1;
		}
		else
		{
			return 0;
		}
	}
	else
	{
		std::vector<std::string> lineSplit = StringTool::Split(line.c_str(), ' ');
		if (lineSplit.size() < 3)
		{
			return -1;
		}
		Vector4d pointPos(std::stod(lineSplit[0]), std::stod(lineSplit[1]), std::stod(lineSplit[2]), 1);
		if (ptxHeader_.hasHeader_)
		{
			pointPos = ptxHeader_.pointTran_.transpose() * pointPos;
		}
		pointInfo_.Clear();
		pointInfo_.position_[0] = pointPos[0];
		pointInfo_.position_[1] = pointPos[1];
		pointInfo_.position_[2] = pointPos[2];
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
		else if (lineSplit.size() == 7)//xyz I rgb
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
	}
	return 1;
}

