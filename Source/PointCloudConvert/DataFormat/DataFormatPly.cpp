#include "DataFormatPly.h"

pcc::DataFormatPly::DataFormatPly(const std::string& filePath, FileFormat fileFormat):
	DataFormat(filePath, fileFormat)
{
}

pcc::DataFormatPly::~DataFormatPly()
{
}

bool pcc::DataFormatPly::OpenFile()
{
	return false;
}

bool pcc::DataFormatPly::CloseFile()
{
	return false;
}

int pcc::DataFormatPly::ReadNextPoint()
{
	return 0;
}

bool pcc::DataFormatPly::IsPointCloud()
{
	return false;
}
