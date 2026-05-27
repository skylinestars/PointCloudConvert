/**
 * 数据格式基类
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include <PointCloudConvert/Conversion/DataStructure.h>
#include <memory>
namespace pcc
{
	//数据格式基类，子类根据后缀名解析对于格式的点云文件。
	//比如子类：DataFormatLas则为解析las文件的类。
	class DataFormat
	{
	public:
		DataFormat(const std::string& filePath, FileFormat fileFormat);
		virtual ~DataFormat();
		virtual bool OpenFile() = 0;
		virtual bool CloseFile();
		virtual int ReadNextPoint() = 0;
		void ReadAllPoint();
		void Dump(const std::string& saveFileName);
		std::vector<PointData>& GetPoints() { return points_; }
		void GetCoordinateDescription(std::string& name, std::string& code);
		BoundingBox GetBoundingBox() { return boundingBox_; }
		bool HasColor() {return hasColor_;}
		bool Success() { return points_.size() > 0 ? true : false; }
		virtual bool IsPointCloud();
		std::string GetFilePath() {
			return filePath_;
		}
	protected:
		int GetColorByIntensity(const float intensity);
		void ColorNormalize();
	protected:
		PointData pointInfo_;
		std::string filePath_;
		FileFormat fileFormat_;
		bool isOpen_;
		uint64_t amount_ = 0;
		bool hasColor_;
		std::vector<PointData> points_;
		std::string epsgName_ = "";
		std::string epsgCode_ = "";
		uint64_t pointIndex_ = 0;
		bool hasCopy_ = false;
		BoundingBox boundingBox_;
	};


}
