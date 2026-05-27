/**
 * 测试案例
 * Author: WangLu
 * Date:   2024-05-16
 */

#include <iostream>
#include <PointCloudConvert/Conversion/PointCloudManager.h>
#include <PointCloudConvert/Tools/StringTool.h>
#include <PointCloudConvert/Tools/FileTool.h>


using namespace std;
using namespace pcc;
std::string inputFilePath = "";
bool ParseParam(int argc, char** argv, pcc::Config& config);
int main(int argc, char** argv)
{
	pcc::Config config;
	if (!ParseParam(argc, argv, config))
	{
		return -1;
	}
	std::map<std::string, const MeshData&> meshData;
	config.inputPath_ = inputFilePath;
	PointCloudManager manager(config);
	manager.Convert();
	manager.GetMeshData(meshData);
	manager.ExportFBX();
	return 0;
}

bool ParseParam(int argc, char** argv, pcc::Config& config)
{
	for (unsigned int i = 1; i < argc; ++i)
	{
		std::string value = argv[i];
		if (value == "-help")
		{
			cout << "-i" << " input folder" << endl;
			cout << "-o" << " ouput fbx folder" << endl;
			cout << "-s" << "scale size" << endl;
			cout << "-impurity" << "impurity point radius. eg: 0.1" << endl;
			cout << "-r" << " remeshing, to accelerate the generation speed of UV" << endl;
			cout << "-bake" << "baking texture" << endl;
			cout << "-anchor" << "eg: -anchor \"10,5,20\"" << endl;
			cout << "-n" << "用来计算最佳切平面的邻居数量，建议范围：20 至 50。" << endl;
			cout << "-d" << "迭代次数，建议范围：1 至 5。" << endl;
			cout << "-radius" << "重建过程中允许的最大边长" << endl;
			return false;

		}else if (value == "-i")
		{
			++i;
			if (i >= argc)
			{
				cout << "ERROR InputFile. Please View instructions using '-help'" << endl;
				return false;
			}
			inputFilePath = argv[i];
		}
		else if (value == "-o")
		{
			++i;
			if (i >= argc)
			{
				cout << "ERROR OuputFile. Please View instructions using '-help'" << endl;
				return false;
			}
			config.exportFolder_ = argv[i];
		}
		else if (value == "-s")
		{
			++i;
			if (i >= argc)
			{
				cout << "ERROR Scale. Please View instructions using '-help'" << endl;
				return false;
			}
			config.scale_ = std::stof(argv[i]);
		}
		else if (value == "-impurity")
		{
			//杂质点距离半径
			++i;
			double impurity = std::stod(argv[i]);
			if (impurity>0.0001)
			{
				config.impurityRadius_ = impurity;
			}
		}
		else if (value == "-r")
		{
			++i;
			long remesh = std::stol(argv[i]);
			if (remesh>0)
			{
				config.isRemesh_ = true;
				if (remesh > 10)
				{
					config.pointSize_ = remesh;
				}
			}
			else
			{
				config.isRemesh_ = false;

			}
		}
		else if (value == "-bake")
		{
			++i;
			int bake = std::stoi(argv[i]);
			if (bake >0)
			{
				config.hasTexture_ = true;
			}
			else
			{
				config.hasTexture_ = false;
			}
		}
		else if (value == "-anchor")
		{
			++i;
			std::vector<std::string> posVec = pcc::StringTool::Split(argv[i], ',');
			if (posVec.size()<3)
			{
				cout << "ERROR anchor. Please View instructions using '-help'" << endl;
				return false;
			}
			config.anchorConvert_[0] = std::stod(posVec[0]);
			config.anchorConvert_[1] = std::stod(posVec[1]);
			config.anchorConvert_[2] = std::stod(posVec[2]);
		}
		else if (value == "-n")
		{
			//网格重构轻量化，需要多少邻居的点进行切面计算
			++i;
			int nei = std::stoi(argv[i]);
			config.neighbors_ = nei;
		}
		else if (value == "-d")
		{
			++i;
			int nei = std::stoi(argv[i]);
			config.iterations_ = nei;
		}
		else if (value == "-radius")
		{
			++i;
			float nei = std::stof(argv[i]);
			config.radius_ = nei;
		}
		else if (value == "-splitMaxSize")
		{
			++i;
			int nei = std::stoi(argv[i]);
			config.splitMaxSize_ = nei;
		}
	}
	return true;
}