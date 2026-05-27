/**
 * ptx格式的点云文件解析
 * Author: WangLu
 * Date:   2024-06-20
 */
#pragma once
#include "DataFormat.h"
#include <fstream>
#include <string>
#include <memory>
#include <Eigen/Core>
using namespace Eigen;
namespace pcc
{
	struct PtxHeader
	{
		int columns_ = 0;
		int rows_ = 0;
		Eigen::Vector3d scannerPos_;//扫描仪的位置
		Matrix3d scannerTran_;//扫描仪坐标轴
		Matrix4d pointTran_;//点的变换矩阵
		bool hasHeader_ = false;
		void Clear()
		{
			columns_ = 0;
			rows_ = 0;
			hasHeader_ = false;
			scannerPos_.setZero();
			scannerTran_.setZero();
			pointTran_.setZero();
		}
	};

	class DataFormatPtx : public DataFormat
	{
	public:
		DataFormatPtx(const std::string& filePath, FileFormat fileFormat);
		~DataFormatPtx();
		bool OpenFile() override;
		bool CloseFile() override;
		int ReadNextPoint() override;
	private:
		bool ReaderHeader();
	private:
		std::shared_ptr<std::ifstream> file_;
		PtxHeader ptxHeader_;
	};
}