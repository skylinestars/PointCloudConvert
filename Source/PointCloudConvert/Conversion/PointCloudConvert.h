/**
 * 点云转换
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include "DataStructure.h"
#include <memory>

namespace pcc
{
	class DataFormat;
	class PointCloudConvert
	{
	public:
		PointCloudConvert(Config& config, std::string pcFilePath_);
		~PointCloudConvert();
		//判断是否是点云
		bool IsPointCloud() { return isPointCloud_; }
		//开始解析点云文件
		bool ParsingFile();
		//点云网格重建
		void MeshRebuild(Config& config, std::string& inputFile);
		//获取mesh数据
		MeshData& GetMeshData() { return meshData_; }
		//获取解析后的点数据
		std::vector<PointData>& GetAllPointData();
		//导出FBX文件
		void ExportFBX();
		
		/**不常用**/
		//获取包围盒
		BoundingBox GetBoundingBox();
		//获取解析后的坐标说明，EPSG名字和EPSG代号
		void GetCoordinateDescription(std::string& epsgName, std::string& epsgCode);
		//打印
		void Dump(const std::string& filePath);
		std::string& getCurrentFilePath() {
			return pcFilePath_;
		}
		std::string& getParent() { return parent_; }
		void SetParent(std::string parent) { parent_ = parent; }
	private:
		void InitFileFormat();
	private:
		MeshData meshData_;
		FileFormat fileFormat_;
		std::shared_ptr<DataFormat> dataFormat_;
		Config& config_;
		std::string pcFilePath_ = "";
		bool isPointCloud_ = false;
		std::string parent_ = "";
	};
}