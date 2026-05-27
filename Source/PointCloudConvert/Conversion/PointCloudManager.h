/**
 * 点云转换
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include "DataStructure.h"
#include <memory>
#include <list>
#include <map>

namespace pcc
{
	class PointCloudConvert;
	class PointCloudManager
	{
	public:
		PointCloudManager(pcc::Config& config);
		~PointCloudManager();
		//是否是点云
		void IsPointCloud(std::map<std::string, bool>& isPointCloudMap);
		//开始转换
		void Convert();
		//获取mesh数据
		void GetMeshData(std::map<std::string, const MeshData&>& meshData);
		//导出FBX
		void ExportFBX();
	private:
		void ConvertInner(std::shared_ptr<PointCloudConvert>& pcConvert);
		void Init();
		bool Split(std::string& currentPointCloud);
		void RunExeSimple(std::string& cmdLine, std::string& tilesFolder, std::string&  parent);
	private:
		Config& config_;
		std::list<std::string> fbxFiles_;
		std::list<std::shared_ptr<PointCloudConvert>> pcConvertList_;
		std::map<std::string, std::list<std::string>> mergeFbx_;
		
	};
}