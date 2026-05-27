/**
 * Txt格式的点云文件解析
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include "DataFormat.h"
#include <fstream>
#include <string>
#include <memory>

namespace pcc
{
	class DataFormatTxt : public DataFormat
	{
	public:
		DataFormatTxt(const std::string& filePath, FileFormat fileFormat);
		~DataFormatTxt();
		bool OpenFile() override;
		bool CloseFile() override;
		int ReadNextPoint() override;
		bool IsPointCloud() override;
	private:
		std::shared_ptr<std::ifstream> file_;
	};
}