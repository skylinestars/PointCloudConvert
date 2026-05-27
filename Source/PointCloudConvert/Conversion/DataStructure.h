/**
 * 数据结构集合
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include <vector>
#include <string>
#include <array>
#include <algorithm>

#ifndef _HUGE_ENUF
#define _HUGE_ENUF  1e+300  // _HUGE_ENUF*_HUGE_ENUF must overflow
#endif

#define INFINITY   ((float)(_HUGE_ENUF * _HUGE_ENUF))
#define HUGE_VAL   ((double)INFINITY)

namespace pcc
{
	typedef std::array<double, 3> Vector3D;
	typedef std::array<float, 3> Vector3F;
	typedef std::array<float, 4> Vector4F;
	typedef std::array<float, 2> Vector2F;


	enum ConvertAlgorithm
	{
		BPA = 0,//Ball-Pivoting Algorithm  滚球法
		CO3NE,//Concurrent Co-Cones 并发协锥，通过利用“安全半径”定理并行计算受限的 Voronoi 图
		DELAUNAY,//Delaunay三角剖分
		GREEDY_PROJ//Greedy Projection Algorithm贪婪投影算法
	};

	//文件格式
	enum FileFormat
	{
		UNKNOW = 0,
		LAS,
		LAZ,
		PCD,
		TXT,//包括所有文本格式：txt xyz asc csv neu pts
		PLY,
		OBJ,
		E57,
		PTX,
		VTK
	};

	//点云每个点的数据属性
	struct PointData
	{
		unsigned index_ = 0;
		Vector3D position_ = { 0, 0, 0 };
		Vector4F color_ = { 0.0f,0.0f,0.0f,1.0f };
		float intensity_ = 0;
		Vector3F normal_ = { 0,0,0 };
		void Clear()
		{
			std::fill(position_.begin(), position_.end(), 0);
			std::fill(color_.begin(), color_.end(), 0);
			std::fill(normal_.begin(), normal_.end(), 0);

			index_ = 0;
			color_[3] = 1.0f;
			intensity_ = 0;
		}
	};

	//转换配置
	struct Config
	{
		std::string inputPath_ = "";//输入
		std::string exportFolder_ = "";//导出文件夹
		std::string textureName_ = "default.png";
		float scale_ = 1.0f;//顶点缩放值
		double anchorConvert_[3] = { 0,0,0 };//转换锚点，用于点云到网格变换过程使用
		bool isYup_ = false;//坐标系是否是y朝上
		ConvertAlgorithm conAlg_ = CO3NE;//转换算法
		bool hasColor_ = true;//是否有颜色
		bool hasTexture_ = true;

		bool isRemesh_ = false;
		bool isBakingColor_ = true;
		long pointSize_ = 0;// 30000;
		float anisotropy_ = 0.2f;
		unsigned int neighbors_ = 30U;//用来计算最佳切平面的邻居数量，建议范围：20 至 50。
		unsigned int iterations_ = 2U;//迭代次数，建议范围：1 至 5。
		float radius_ = 5.0f;//重建过程中允许的最大边长

		double impurityRadius_ = 0.0;//杂质点的半径
		unsigned int impurityNeighbors_ = 70U;//杂质点邻居数量
		unsigned int splitMaxSize_ = 700U;//控制是否切分文件，700表示大于700M切分，等于0表示不切分
		bool isSplit_ = false;
		bool type_ = true;
	};

	struct BoundingBox
	{
		double min_[3] = { HUGE_VAL, HUGE_VAL, HUGE_VAL };
		double max_[3] = { -HUGE_VAL, -HUGE_VAL, -HUGE_VAL };
		void Merge(double x, double y, double z)
		{
			if (x < min_[0])
				min_[0] = x;
			if (y < min_[1])
				min_[1] = y;
			if (z < min_[2])
				min_[2] = z;
			if (x > max_[0])
				max_[0] = x;
			if (y > max_[1])
				max_[1] = y;
			if (z > max_[2])
				max_[2] = z;
		}
		void Center(double& x, double& y, double& z)
		{
			x = (min_[0] + max_[0]) * 0.5f;
			y = (min_[1] + max_[1]) * 0.5f;
			z = (min_[2] + max_[2]) * 0.5f;
		}
		void Center(double* center)
		{
			center[0] = (min_[0] + max_[0]) * 0.5f;
			center[1] = (min_[1] + max_[1]) * 0.5f;
			center[2] = (min_[2] + max_[2]) * 0.5f;
		}
	};

	struct MeshData
	{
		std::string parent_ = "";
		std::string fbxPath_ = "";
		std::string fbxTexPath_ = "";
		std::vector<Vector3D> vertexs_;
		std::vector<std::vector<unsigned int>> indices_;
		std::vector<Vector4F> colors_;
		std::vector<Vector2F> uvs_;
		std::vector<std::vector<unsigned int>> uvIndices_;

		void Clear()
		{
			parent_ = "";
			fbxPath_ = "";
			fbxTexPath_ = "";
			vertexs_.clear();
			indices_.clear();
			colors_.clear();
			uvs_.clear();
			uvIndices_.clear();
		}
	};
}
