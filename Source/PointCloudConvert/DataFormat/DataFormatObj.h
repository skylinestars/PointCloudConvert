/**
 * obj格式的点云解析
 * Author: WangLu
 * Date:   2024-05-16
 */
#include "DataFormat.h"
#include <string>
#include <memory>
#include <fstream>

namespace pcc 
{
	class DataFormatObj : public DataFormat
	{
	public:
		DataFormatObj(const std::string& filePath, FileFormat fileFormat);
		bool OpenFile() override;
		bool CloseFile() override;
		int ReadNextPoint() override;
		bool IsPointCloud() override;
	private:
		std::shared_ptr<std::ifstream> file_;
		char splitFormat_ = ' ';//文本一行内容分隔
	};
}