#include "MeshRebuilder.h"
#include <PointCloudConvert/Tools/StringTool.h>
#include <PointCloudConvert/Tools/FileTool.h>
#include <PointCloudConvert/Convert2FBX/Convert2fbx.h>
#include <vcg/complex/complex.h>
#include <vcg/complex/algorithms/create/ball_pivoting.h>
#include <vcg/complex/allocate.h>
#ifdef USE_GEOGRAM
#include <geogram/points/co3ne.h>
#include <geogram/points/colocate.h>
#include <geogram/mesh/mesh_geometry.h>
#include <geogram/mesh/mesh_repair.h>
#include <geogram/mesh/mesh_baking.h>
#include <geogram/basic/memory.h>
#include <geogram/mesh/mesh_io.h>
#include <geogram/mesh/mesh_remesh.h>
#include <geogram/mesh/mesh_baking.h>
#include <geogram/mesh/mesh_preprocessing.h>
#include <geogram/mesh/mesh_fill_holes.h>
#include <geogram/basic/command_line.h>
#include <geogram/basic/command_line_args.h>
#include <geogram/parameterization/mesh_atlas_maker.h>
#include <geogram/image/image.h>
#include <geogram/image/image_rasterizer.h>
#include <geogram/image/image_library.h>
#include <geogram/image/morpho_math.h>
#include <geogram/points/nn_search.h>
#include <geogram/points/kd_tree.h>
#endif // USE_GEOGRAM
#include <chrono>
#include <math.h>
#include "IO/Logger.h"
using namespace pcc;
using namespace LuTool;
/*------------------------------------BPA算法Start--------------------------------------------*/
class MyFace;
class MyVertex;
template <class TT> class Color4f : public vcg::vertex::Color<vcg::Color4f, TT> {
public: static void Name(std::vector<std::string>& name) { name.push_back(std::string("Color4f")); TT::Name(name); }
};

struct MyUsedTypes : public vcg::UsedTypes<	vcg::Use<MyVertex>		::AsVertexType,
	vcg::Use<MyFace>			::AsFaceType> {};
class MyVertex : public vcg::Vertex< MyUsedTypes, vcg::vertex::Coord3d, vcg::vertex::Normal3f, vcg::vertex::BitFlags, vcg::vertex::Mark, Color4f> {};
class MyFace : public vcg::Face  < MyUsedTypes, vcg::face::VertexRef, vcg::face::Normal3f, vcg::face::BitFlags > {};
class MyMesh : public vcg::tri::TriMesh< std::vector<MyVertex>, std::vector<MyFace> > {};

bool callback(int percent, const char* str)
{
	std::cout << "str: " << str << " " << percent << "%\n";
	return true;
}
void pcc::MeshRebuilder::ConvertWithBPA(std::vector<PointData>& resultData, MeshData& meshData)
{
	using namespace vcg;
	using namespace vcg::tri;

	int n = resultData.size();
	std::vector<MyMesh::VertexPointer> index;
	index.resize(n);
	MyMesh m;
	MyMesh::VertexIterator vi = Allocator<MyMesh>::AddVertices(m, n);
	for (int j = 0; j < n; ++j)
	{
		(*vi).P()[0] = resultData.at(j).position_[0];
		(*vi).P()[1] = resultData.at(j).position_[1];
		(*vi).P()[2] = resultData.at(j).position_[2];
		(*vi).C()[0] = resultData.at(j).color_[0];
		(*vi).C()[1] = resultData.at(j).color_[1];
		(*vi).C()[2] = resultData.at(j).color_[2];
		(*vi).C()[3] = resultData.at(j).color_[3] > 0.0001 ? resultData.at(j).color_[3] : 1.0f;
		index[j] = &*vi;
		++vi;
	}
	m.vn = 0;
	for (MyMesh::VertexIterator vi = m.vert.begin(); vi != m.vert.end(); ++vi)
		if (!(*vi).IsD())
			++m.vn;
	m.fn = 0;
	for (MyMesh::FaceIterator fi = m.face.begin(); fi != m.face.end(); ++fi)
		if (!(*fi).IsD())
			++m.fn;
	vcg::tri::UpdateBounding<MyMesh>::Box(m);
	vcg::tri::UpdateNormal<MyMesh>::PerFace(m);
	printf("Input mesh  vn:%i fn:%i\n", m.VN(), m.FN());
	// Initialization
	float radius = 0;
	float clustering = 0.05f;
	tri::BallPivoting<MyMesh> pivot(m, radius, clustering);
	printf("Ball radius: %f\nClustering points withing %f radii\n", pivot.radius, clustering);
	pivot.BuildMesh(callback);
	printf("%d,%d", m.VN(), m.FN());

	SimpleTempData<typename MyMesh::VertContainer, int> indices(m.vert);
	int indiceValue = 0;
	for (MyMesh::VertexIterator vi = m.vert.begin(); vi != m.vert.end(); ++vi)
	{
		MyMesh::VertexPointer vp;
		vp = &(*vi);
		Vector3D pos{ vp->P()[0], vp->P()[1], vp->P()[2] };
		meshData.vertexs_.push_back(pos);
		Vector4F verColor{ vp->C()[0], vp->C()[1], vp->C()[2], vp->C()[3] };
		meshData.colors_.push_back(verColor);
		indices[vi] = indiceValue;
		++indiceValue;
	}
	for (MyMesh::FaceIterator fi = m.face.begin(); fi != m.face.end(); ++fi)
	{
		MyMesh::ConstFacePointer fp;
		fp = &(*fi);
		std::vector<unsigned int> faceInd;
		for (int k = 0; k < fp->VN(); ++k)
		{
			faceInd.push_back(indices[fp->cV(k)]);
		}
		meshData.indices_.push_back(faceInd);
	}
}


inline void get_mesh_point(
	const GEO::Mesh& M, GEO::index_t v, double* coords, GEO::index_t dim
) {

	using namespace GEO;
	geo_debug_assert(M.vertices.dimension() >= dim);
	if (M.vertices.single_precision()) {
		const float* p = M.vertices.single_precision_point_ptr(v);
		for (index_t c = 0; c < dim; ++c) {
			coords[c] = double(p[c]);
		}
	}
	else {
		const double* p = M.vertices.point_ptr(v);
		for (index_t c = 0; c < dim; ++c) {
			coords[c] = p[c];
		}
	}
}

void pcc::MeshRebuilder::Filter_outliers(GEO::Mesh& M, unsigned int N, double R)
{
	mesh_repair(M, GEO::MESH_REPAIR_COLOCATE, 0.0);

	GEO::NearestNeighborSearch_var NN = new GEO::BalancedKdTree(3); // 3 is for 3D
	NN->set_points(M.vertices.nb(), M.vertices.point_ptr(0));

	GEO::vector<GEO::index_t> remove_point(M.vertices.nb(), 0);

	double R2 = R * R;

	GEO::parallel_for_slice(
		0, M.vertices.nb(),
		[&M, N, &NN, R2, &remove_point](GEO::index_t from, GEO::index_t to) {
			std::vector<GEO::index_t> neigh(N);
			std::vector<double> neigh_sq_dist(N);
			for (GEO::index_t v = from; v < to; ++v) {
				NN->get_nearest_neighbors(
					N, M.vertices.point_ptr(v),
					neigh.data(), neigh_sq_dist.data()
				);
				remove_point[v] = (neigh_sq_dist[N - 1] > R2);
			}
		}
	);

	M.vertices.delete_elements(remove_point);
}


void pcc::MeshRebuilder::ConvertWithCo3Ne(MeshData& meshData, std::vector<PointData>& resultData, double radius,
	unsigned int nb_iterations, unsigned int nb_neighbors)
{
	LOG_INFO("Start rebuilding...");
#ifdef USE_GEOGRAM
	auto starttime = std::chrono::system_clock::now();
	using namespace GEO;
	GEO::initialize();
	CmdLine::import_arg_group("co3ne");
	CmdLine::import_arg_group("pre");
	CmdLine::import_arg_group("post");
	CmdLine::import_arg_group("remesh");
	CmdLine::import_arg_group("opt");
	CmdLine::import_arg_group("tet");
	CmdLine::import_arg_group("algo");

	unsigned int dimension = 3;
	Mesh mesh;
	mesh.clear();
	mesh.vertices.set_double_precision();
	mesh.vertices.set_dimension(dimension);
	mesh.vertices.create_vertices(index_t(resultData.size()));
	for (index_t i = 0; i < resultData.size(); ++i)
	{
		mesh.vertices.point_ptr(i)[0] = resultData.at(i).position_[0];
		mesh.vertices.point_ptr(i)[1] = resultData.at(i).position_[1];
		mesh.vertices.point_ptr(i)[2] = resultData.at(i).position_[2];
	}

	Attribute<double> vertex_color;
	vertex_color.create_vector_attribute(mesh.vertices.attributes(), "color", 3);
	for (index_t v = 0; v < mesh.vertices.nb(); ++v)
	{
		vertex_color[3 * v] = resultData[v].color_[0];
		vertex_color[3 * v + 1] = resultData[v].color_[1];
		vertex_color[3 * v + 2] = resultData[v].color_[2];
	}
	resultData.clear();
	if (config_.impurityRadius_ > 0.000001)
	{
		//过滤杂质点
		LOG_INFO("Start filtering impurity points...");
		LOG_INFO("Impurity Radius: {}; Neighbors Count: {}", config_.impurityRadius_, config_.impurityNeighbors_);
		Filter_outliers(mesh, config_.impurityNeighbors_, config_.impurityRadius_);
	}

	double R = bbox_diagonal(mesh);
	if (std::isinf(R) || R > 10000)
	{
		LOG_ERROR("There are many impurity points in the point cloud");
		return;
	}
	GEO::mesh_repair(mesh, MESH_REPAIR_COLOCATE, 1e-6 * R);
	radius *= 0.01 * R;

	if (nb_iterations != 0) 
	{
		Co3Ne_smooth(mesh, nb_neighbors, nb_iterations);
		//Co3Ne_compute_normals(mesh, 30, true);
	}

	LOG_INFO("nb_neighbors: {}; nb_iterations: {}; radius: {}", nb_neighbors, nb_iterations, radius);
	Co3Ne_reconstruct(mesh, radius);
	std::chrono::duration<double> diff = std::chrono::system_clock::now() - starttime;
	LOG_INFO("rebuilding time:{}", diff.count());
	if (config_.isRemesh_)
	{
		RemeshAndCalcUV(mesh, meshData);
	}
	else
	{
		CalcUVAndTexture(mesh, meshData);
	}
	SaveMeshData(mesh, meshData);
	LOG_INFO("indices size: {}; vertices size: {}", meshData.indices_.size(), meshData.vertexs_.size());
	mesh.clear();
#endif
}

void pcc::MeshRebuilder::SaveMeshData(GEO::Mesh& mesh, MeshData& meshData)
{
#ifdef USE_GEOGRAM
	using namespace GEO;

	//存储面数据
	for (index_t f : mesh.facets)
	{
		std::vector<unsigned int> faceIndex;
		for (index_t c = mesh.facets.corners_begin(f);
			c < mesh.facets.corners_end(f); ++c
			)
		{
			index_t vertexIndex = mesh.facet_corners.vertex(c);
			faceIndex.push_back(vertexIndex);
		}
		meshData.indices_.push_back(faceIndex);
	}
	mesh.facets.clear();

	//存储顶点数据
	vector<double> P(3);
	for (index_t v = 0; v < mesh.vertices.nb(); ++v)
	{
		get_mesh_point(mesh, v, P.data(), 3);
		Vector3D vPos;
		for (index_t c = 0; c < 3; ++c)
		{
			vPos[c] = P[c];
		}
		meshData.vertexs_.push_back(vPos);
	}
	mesh.vertices.clear();

	LOG_INFO("indices size: {}; vertices size: {}", meshData.indices_.size(), meshData.vertexs_.size());
#endif
}

void pcc::MeshRebuilder::RemeshAndCalcUV(GEO::Mesh& mesh, MeshData& meshData)
{
#ifdef USE_GEOGRAM
	using namespace GEO;
	if (!config_.hasTexture_)
	{
		if (config_.hasColor_)
		{
			//存储颜色信息
			Attribute<double> vertex_color;
			vertex_color.bind_if_is_defined(
				mesh.vertices.attributes(), "color"
			);
			if (!vertex_color.is_bound())
			{
				LOG_ERROR("Vertex has no color");
				return;
			}
			vector<double> colorVec = vertex_color.get_vector();
			for (index_t i = 0; i < mesh.vertices.nb(); ++i)
			{
				Vector4F colorV4;
				colorV4[0] = colorVec[3 * i];
				colorV4[1] = colorVec[3 * i + 1];
				colorV4[2] = colorVec[3 * i + 2];
				colorV4[3] = 1.0f;
				meshData.colors_.push_back(colorV4);
			}
			LOG_INFO("colors size: {}", meshData.colors_.size());
		}
		return;
	}
	
	Mesh lowres_mesh;
	///轻量化
	auto starttime = std::chrono::system_clock::now();
	LOG_INFO("start remeshing...");
	compute_normals(mesh);
	simple_Laplacian_smooth(mesh, 3, true);
	set_anisotropy(mesh, double(config_.anisotropy_) * 0.02);
	remesh_smooth(
		mesh, lowres_mesh, config_.pointSize_,
		0, // dimension (0 = default)
		5, // nb Lloyd iter.
		30 // nb Newton iter.
	);
	orient_normals(mesh);
	orient_normals(lowres_mesh);
	std::chrono::duration<double> usetime = std::chrono::system_clock::now() - starttime;
	LOG_INFO("remeshing time: {} s", usetime.count());
	///构建UV
	starttime = std::chrono::system_clock::now();
	LOG_INFO("start creating uv...");
	mesh_make_atlas(
		lowres_mesh,
		360.0, // Do not detect sharp edges
		PARAM_LSCM,
		PACK_XATLAS,
		false // verbose
	);
	usetime = std::chrono::system_clock::now() - starttime;
	LOG_INFO("creating uv time: {} s", usetime.count());

	///颜色烘焙
	starttime = std::chrono::system_clock::now();
	LOG_INFO("start baking color..");
	config_.hasColor_ = false;
	Attribute<double> vertex_color;
	vertex_color.bind_if_is_defined(
		mesh.vertices.attributes(), "color"
	);
	if (!vertex_color.is_bound())
	{
		LOG_ERROR("Vertex has no color");
		return;
	}

	Image_var geometry_image = new Image(
		Image::RGB, Image::FLOAT64, 1024, 1024
	);
	bake_mesh_geometry(&lowres_mesh, geometry_image);

	Image_var texture_image = new Image(Image::RGB, Image::BYTE, 1024, 1024);
	bake_mesh_points_attribute_indirect_Fill(
		geometry_image, texture_image, &mesh, vertex_color
	);
	
	ImageLibrary::instance()->save_image(meshData.fbxTexPath_, texture_image);


	MorphoMath mm(texture_image);
	mm.dilate(10);

	mesh.copy(lowres_mesh);
	lowres_mesh.clear();

	/*starttime = std::chrono::system_clock::now();
	std::cout << "start filling holes" << std::endl;
	fill_holes(mesh, 30);
	std::chrono::duration<double> diff = std::chrono::system_clock::now() - starttime;
	std::cout << "filling holes time:" << diff.count() << "s" << std::endl;*/

	vector<index_t> vt_old2new1;
	vector<index_t> vt_index1;
	Attribute<double> tex_coord1;
	tex_coord1.bind_if_is_defined(
		mesh.facet_corners.attributes(), "tex_coord"
	);
	index_t nb_vt = Geom::colocate_by_lexico_sort(
		&tex_coord1[0], 2, mesh.facet_corners.nb(), vt_old2new1, 2
	);
	vt_index1.assign(mesh.facet_corners.nb(), index_t(-1));
	index_t cur_vt = 0;
	for (index_t c : mesh.facet_corners)
	{
		if (vt_old2new1[c] == c)
		{
			Vector2F uvTemp{ tex_coord1[2 * c], tex_coord1[2 * c + 1] };
			meshData.uvs_.push_back(uvTemp);
			vt_index1[c] = cur_vt;
			++cur_vt;
		}
	}

	for (index_t f : mesh.facets)
	{
		std::vector<unsigned int> faceIndex;
		std::vector<unsigned int> uvIndex;
		for (index_t c = mesh.facets.corners_begin(f);
			c < mesh.facets.corners_end(f); ++c
			)
		{
			index_t vertexIndex = mesh.facet_corners.vertex(c);
			faceIndex.push_back(vertexIndex);
			if (config_.hasTexture_)
			{
				uvIndex.push_back(vt_index1[vt_old2new1[c]]);
			}
			//Vector2F uvValue = meshData_.uvs_[vt_index1[vt_old2new1[c]]];
		}
		meshData.uvIndices_.push_back(uvIndex);
	}
	usetime = std::chrono::system_clock::now() - starttime;
	LOG_INFO("baking color time: {} s", usetime.count());
#endif
}

void pcc::MeshRebuilder::CalcUVAndTexture(GEO::Mesh& mesh, MeshData& meshData)
{
#ifdef USE_GEOGRAM
	using namespace GEO;

	vector<index_t> vt_old2new1;
	vector<index_t> vt_index1;
	if (config_.hasTexture_)
	{
		auto starttime = std::chrono::system_clock::now();
		LOG_INFO("start creating UV...");
		mesh_make_atlas(//UV
			mesh,
			360.0, // Do not detect sharp edges
			PARAM_ABF,
			PACK_XATLAS,
			false // verbose
		);
		std::chrono::duration<double> usetime = std::chrono::system_clock::now() - starttime;
		LOG_INFO("creating UV time: {} s", usetime.count());
		Attribute<double> tex_coord1;
		tex_coord1.bind_if_is_defined(
			mesh.facet_corners.attributes(), "tex_coord"
		);
		index_t nb_vt = Geom::colocate_by_lexico_sort(
			&tex_coord1[0], 2, mesh.facet_corners.nb(), vt_old2new1, 2
		);
		vt_index1.assign(mesh.facet_corners.nb(), index_t(-1));
		index_t cur_vt = 0;
		for (index_t c : mesh.facet_corners)
		{
			if (vt_old2new1[c] == c)
			{
				Vector2F uvTemp{ tex_coord1[2 * c], tex_coord1[2 * c + 1] };
				meshData.uvs_.push_back(uvTemp);
				vt_index1[c] = cur_vt;
				++cur_vt;
			}
		}

		for (index_t f : mesh.facets)
		{
			std::vector<unsigned int> faceIndex;
			std::vector<unsigned int> uvIndex;
			for (index_t c = mesh.facets.corners_begin(f);
				c < mesh.facets.corners_end(f); ++c
				)
			{
				index_t vertexIndex = mesh.facet_corners.vertex(c);
				faceIndex.push_back(vertexIndex);
				if (config_.hasTexture_)
				{
					uvIndex.push_back(vt_index1[vt_old2new1[c]]);
				}
				//Vector2F uvValue = meshData_.uvs_[vt_index1[vt_old2new1[c]]];
			}
			meshData.uvIndices_.push_back(uvIndex);
		}
	}


	if (config_.hasColor_)
	{
		//存储颜色信息
		Attribute<double> vertex_color;
		vertex_color.bind_if_is_defined(
			mesh.vertices.attributes(), "color"
		);
		if (!vertex_color.is_bound())
		{
			LOG_ERROR("Vertex has no color");
			return;
		}
		vector<double> colorVec = vertex_color.get_vector();
		for (index_t i = 0; i < mesh.vertices.nb(); ++i)
		{
			Vector4F colorV4;
			colorV4[0] = colorVec[3 * i];
			colorV4[1] = colorVec[3 * i + 1];
			colorV4[2] = colorVec[3 * i + 2];
			colorV4[3] = 1.0f;
			meshData.colors_.push_back(colorV4);
		}
		LOG_INFO("Color size:{}", meshData.colors_.size());
	}

	if (config_.hasTexture_)
	{
		auto starttime = std::chrono::system_clock::now();
		LOG_INFO("start baking color..");
		BakeColors(mesh, "color", meshData.fbxTexPath_, 1024, 2);
		std::chrono::duration<double> usetime = std::chrono::system_clock::now() - starttime;
		LOG_INFO("baking color time: {} s", usetime.count());
	}
#endif
}

/*------------------------------------BPA算法END--------------------------------------------*/



pcc::MeshRebuilder::MeshRebuilder(std::vector<PointData>& resultData, Config& config, MeshData& meshData):
config_(config)
{
	CalcColor(resultData);

	switch (config_.conAlg_)
	{
	case ConvertAlgorithm::BPA:
		LOG_INFO("Using Ball-Pivoting Algorithm");
		ConvertWithBPA(resultData, meshData);
		break;
	case ConvertAlgorithm::CO3NE:
		LOG_INFO("Using Concurrent Co-Cones Algorithm");
		ConvertWithCo3Ne(meshData, resultData, config_.radius_, config_.iterations_, config_.neighbors_);//5,2,30
		break;
	case ConvertAlgorithm::GREEDY_PROJ:
		break;
	default:
		break;
	}
}

pcc::MeshRebuilder::~MeshRebuilder()
{
}

void pcc::MeshRebuilder::CalcColor(std::vector<PointData>& resultData)
{
	if (config_.hasColor_)
	{
		return;
	}
	for (int i = 0; i < resultData.size(); ++i)
	{
		if (resultData[i].intensity_ > maxIntensity_)
		{
			maxIntensity_ = resultData[i].intensity_;
		}
	}
	if (maxIntensity_ < 0.00001)
	{
		return;
	}
	if (maxIntensity_ < 1.0f)
	{
		maxIntensity_ = 1.0f;
	}
	for (int i = 0; i < resultData.size(); ++i)
	{
		float inColor = resultData[i].intensity_ / maxIntensity_;
		float r = 0, g = 0, b = 0;
		StringTool::SingleToRGB(inColor, r, g, b);
		resultData[i].color_[0] = r;
		resultData[i].color_[1] = g;
		resultData[i].color_[2] = b;
		resultData[i].color_[3] = 1.0f;
	}
	config_.hasColor_ = true;
}
void pcc::MeshRebuilder::BakeColors(GEO::Mesh& mesh, const std::string& color_attr_name, const std::string& imagePath, unsigned int size, unsigned int nb_dilate)
{
	using namespace GEO;
	Attribute<double> tex_coord;
	tex_coord.bind_if_is_defined(
		mesh.facet_corners.attributes(), "tex_coord"
	);
	if (!tex_coord.is_bound()) {
		LOG_ERROR("baking tex_coord : no such facet corner attribute");
		return;
	}
	if (tex_coord.dimension() != 2) {
		LOG_ERROR("baking tex_coord : wrong dimension");
		return;
	}

	Attribute<double> color;
	color.bind_if_is_defined(
		mesh.vertices.attributes(), color_attr_name
	);
	if (!color.is_bound()) {
		LOG_ERROR("baking {}: no such vertex attribute", color_attr_name);
		return;
	}
	if (color.dimension() < 3) {
		LOG_ERROR("baking {}: wrong dimension", color_attr_name);
		return;
	}

	Image_var color_map = new Image(Image::RGB, Image::BYTE, size, size);

	// Case 2: bake normals from a different highres surface.

		//   Step 1: create a "geometry image" from the parameterized
		// mesh.
	LOG_INFO("baking Creating geometry image");
	bake_mesh_attribute(&mesh, color_map, color);

	//Image_var geometry_image = new Image(
	//	Image::RGB, Image::FLOAT64, size, size
	//);

	//bake_mesh_geometry(&mesh, geometry_image);

	////   Step 2: create the color map by looking up the high res
	//// point nearest to each point from the geometry image.

	//bake_mesh_points_attribute_indirect(
	//	geometry_image, color_map, &mesh, color
	//);

	MorphoMath mm(color_map);
	mm.dilate(nb_dilate);
	ImageLibrary::instance()->save_image(imagePath, color_map);
}
