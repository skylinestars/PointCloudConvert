/**
 * 解析Las文件
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include "DataFormat.h"
#include <LASlib/inc/lasreader.hpp>

namespace pcc
{
	class DataFormatLas : public DataFormat
	{
	public:
		DataFormatLas(const std::string& filePath, FileFormat fileFormat);
		~DataFormatLas();

		bool OpenFile() override;
		bool CloseFile() override;
		int ReadNextPoint() override;
		bool IsPointCloud() override;
	private:
		std::shared_ptr<LASreadOpener> lasreadopener_;
		LASreader* lasreader_ = nullptr;
	};
}