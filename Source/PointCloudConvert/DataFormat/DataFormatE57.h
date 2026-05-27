/**
 * E57格式的点云解析
 * Author: WangLu
 * Date:   2024-05-16
 */
#ifdef CONVERT_E57
#pragma once
#include "DataFormat.h"
#include <E57Format/E57SimpleData.h>
#include <E57Format/E57SimpleReader.h>
#include <memory>

namespace pcc
{
	class DataFormatE57 : public DataFormat
	{
	public:
		DataFormatE57(const std::string& filePath, FileFormat fileFormat);
		~DataFormatE57();

		bool OpenFile() override;
		bool CloseFile() override;
		int ReadNextPoint() override;
	
	};
}

#endif // CONVERT_E57