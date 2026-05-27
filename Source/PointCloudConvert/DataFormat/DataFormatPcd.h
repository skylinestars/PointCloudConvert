/**
 * 解析Pcd文件
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include "DataFormat.h"
#include <fstream>

namespace pcc
{
	//x y z rgb intensity timestamp normal_x、normal_y、normal_z j1、j2、j3
	enum PCDFieldEnum
	{
		X,
		Y,
		Z,
		RGB,
		RGBA,
		INTENSITY,
		TIMESTAMP,
		NORMAL_X,
		NORMAL_Y,
		NORMAL_Z,
		J1,
		J2,
		J3,
		NONE
	};

	struct PCDHeader
	{
		float version_ = 0.0f;
		std::vector<PCDFieldEnum> fields_;
		std::vector<unsigned> size_;
		std::vector<char> type_;
		std::vector<unsigned> count_;
		int width_ = 0;
		int height_ = 0;
		float viewpoint_[7] = { 0,0,0,1,0,0,0 };//tx-ty-tz qw-qx-qy-qz
		int points_ = 0;
		std::string data_;
	};
	
	union FieldValue
	{
		float floatValue_=0.0f;
		int intValue_;
		unsigned int uValue_;
	};

	class DataFormatPcd : public DataFormat
	{
	public:
		DataFormatPcd(const std::string& filePath, FileFormat fileFormat);
		~DataFormatPcd();
		bool OpenFile() override;
		bool CloseFile() override;
		int ReadNextPoint() override;
	private:
		void RmoveNaNPoint();
		unsigned char GetUchar(std::ifstream& file);
		void WriteUchar(std::ofstream& stream, const unsigned char* data, int length);
		bool DecompressPcd(std::ifstream& file);//解压PCD数据
		PCDFieldEnum GetPCDFieldEnum(const std::string& fileName);
		void GetDataFromDecompressPcd(const std::vector<unsigned char>& output);
		void GetDataFromBinaryPcd(std::ifstream& file);
		void GetDataFromAscii(std::ifstream& file);
		FieldValue GetFieldValue(int size, char type, const std::vector<unsigned char>& output);
		void AddPointData(const PointData& pointData, PCDFieldEnum fieldEnum);
		void ConvertToColor(PointData& pointData, unsigned int color, bool hasA=false);
	private:
		PCDHeader pcdHeader_;
		std::string tempFile_="";
		int currentIndex_ = 0;
	};



	
}