/**
 * ply格式的点云文件解析
 * 注意：目前不需要，las类库支持ply格式的点云解析
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include "DataFormat.h"


namespace pcc
{
	class DataFormatPly : public DataFormat
	{
	public:
		DataFormatPly(const std::string& filePath, FileFormat fileFormat);
		~DataFormatPly();
		bool OpenFile() override;
		bool CloseFile() override;
		int ReadNextPoint() override;
		bool IsPointCloud() override;
	};
}