/**
 * Vtk格式的点云文件解析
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
	class DataFormatVtk : public DataFormat
	{
	public:
		DataFormatVtk(const std::string& filePath, FileFormat fileFormat);
		~DataFormatVtk();
		bool OpenFile() override;
		bool CloseFile() override;
		int ReadNextPoint() override;
	private:
		bool ReaderPosition(std::string& line);
		bool ReaderColor(std::string& line);
		bool ReaderIntensity(std::string& line);
		
		bool ReaderAsciiPosition();
		bool ReaderAsciiColor(int channels);
		bool ReaderAsciiIntensity();

		bool ReaderBinPosition();
		bool ReaderBinColor(int channels);
		bool ReaderBinIntensity();
	private:
		std::shared_ptr<std::ifstream> file_;
		std::string versionStr_="";
		std::string dataFormat_="";
		std::string dataType_="";
		int colorSize_ = 0;
		int intensitySize_ = 0;
	};
}