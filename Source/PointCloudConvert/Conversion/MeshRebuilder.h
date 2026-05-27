/**
 * 网格重建
 * Author: WangLu
 * Date:   2024-06-03
 */
#pragma once
#include <Eigen/Core>
#include <vector>
#include "../DataFormat/DataFormat.h"

using namespace Eigen;

namespace GEO
{
	class Mesh;
}

namespace pcc
{

	class MeshRebuilder
	{
	public:
		MeshRebuilder(std::vector<PointData>& resultData, Config& config, MeshData& meshData);
		~MeshRebuilder();
	private:
		void ConvertWithBPA(std::vector<PointData>& resultData, MeshData& meshData);
		void ConvertWithCo3Ne(MeshData& meshData, std::vector<PointData>& resultData, double radius = 5.0,
			unsigned int nb_iterations = 0, unsigned int nb_neighbors = 30);
		void CalcUVAndTexture(GEO::Mesh& mesh, MeshData& meshData);
		void RemeshAndCalcUV(GEO::Mesh& mesh, MeshData& meshData);
		void SaveMeshData(GEO::Mesh& mesh, MeshData& meshData);
		void CalcColor(std::vector<PointData>& resultData);
		void BakeColors(GEO::Mesh& mesh, const std::string& color_attr_name, const std::string& imagePath, unsigned int size, unsigned int nb_dilate);
		void Filter_outliers(GEO::Mesh& mesh, unsigned int N = 70, double R = 0.01);
	private:
		std::string diffuseName_;
		float maxIntensity_ = 0;
		float scale_ = 1.0f;
		Config& config_;
	};
}