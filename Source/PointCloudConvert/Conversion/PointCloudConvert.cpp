#include "PointCloudConvert.h"
#include "../Tools/FileTool.h"
#include "../Tools/StringTool.h"
#include "../DataFormat/DataFormatLas.h"
#include "../DataFormat/DataFormatPcd.h"
#include "../DataFormat/DataFormatPly.h"
#include "../DataFormat/DataFormatTxt.h"
#include "../DataFormat/DataFormatObj.h"
#include "../DataFormat/DataFormatE57.h"
#include "../DataFormat/DataFormatPtx.h"
#include "../DataFormat/DataFormatVtk.h"
#include "../Convert2FBX/Convert2fbx.h"
#include "IO/Logger.h"
#include "MeshRebuilder.h"
#include <cstdlib>
#include <iostream>
#include <chrono>
#include <filesystem>

namespace fs = std::filesystem;
using namespace std;
using namespace pcc;
pcc::PointCloudConvert::PointCloudConvert(Config& config,std::string pcFilePath):
	config_(config),
	pcFilePath_(pcFilePath)
{
	InitFileFormat();
}

pcc::PointCloudConvert::~PointCloudConvert()
{
	meshData_.Clear();
	dataFormat_ = nullptr;
}

void pcc::PointCloudConvert::MeshRebuild(Config& config, std::string& inputFile)
{
	if (!dataFormat_ || !isPointCloud_ || !dataFormat_->Success())
	{
		return;
	}
	LOG_INFO("Start ReBuild...");
	meshData_.Clear();
	std::string fileName="";
	FileTool::GetFileName(inputFile, fileName);
	std::string fbxFile(config.exportFolder_);
	fbxFile.append("/");
	fbxFile.append(fileName);
	fbxFile.append(".fbx");
	std::string fbxTexFile(config.exportFolder_);
	fbxTexFile.append("/");
	fbxTexFile.append(fileName);
	fbxTexFile.append(".png");

	meshData_.fbxPath_.clear();
	meshData_.fbxTexPath_.clear();
	meshData_.fbxPath_.append(fbxFile);
	meshData_.fbxTexPath_.append(fbxTexFile);

	std::vector<PointData>& resultData= GetAllPointData();
	for (int i=0; i< resultData.size(); ++i)
	{
		resultData[i].position_[0] = resultData[i].position_[0] - config.anchorConvert_[0];
		resultData[i].position_[1] = resultData[i].position_[1] - config.anchorConvert_[1];
		resultData[i].position_[2] = resultData[i].position_[2] - config.anchorConvert_[2];
	}
	config.hasColor_ = dataFormat_->HasColor();
	pcc::MeshRebuilder fbx(resultData, config, meshData_);
}

bool pcc::PointCloudConvert::ParsingFile()
{
	if (!dataFormat_ || !isPointCloud_)
	{
		return false;
	}
	if (dataFormat_->OpenFile())
	{
		dataFormat_->ReadAllPoint();
		dataFormat_->CloseFile();
		return dataFormat_->Success();
	}
	else
	{
		return false;
	}
}

void pcc::PointCloudConvert::Dump(const std::string& filePath)
{
	dataFormat_->Dump(filePath);
}

pcc::BoundingBox pcc::PointCloudConvert::GetBoundingBox()
{
	return dataFormat_->GetBoundingBox();
}

std::vector<PointData>& pcc::PointCloudConvert::GetAllPointData()
{
	return dataFormat_->GetPoints();
}

void pcc::PointCloudConvert::GetCoordinateDescription(std::string& epsgName, std::string& epsgCode)
{
	dataFormat_->GetCoordinateDescription(epsgName, epsgCode);
}

void pcc::PointCloudConvert::ExportFBX()
{
#ifdef CONVERT_FBX
	Convert2fbx fbx(meshData_, config_);
#endif
}

void pcc::PointCloudConvert::InitFileFormat()
{
	isPointCloud_ = true;
	std::string suffix;
	FileTool::GetFileSuffix(pcFilePath_, suffix);
	if (suffix == "las")
	{
		fileFormat_ = FileFormat::LAS;
		dataFormat_ = std::make_shared<DataFormatLas>(pcFilePath_, fileFormat_);
	}
	else if (suffix == "laz")
	{
		fileFormat_ = FileFormat::LAZ;
		dataFormat_ = std::make_shared<DataFormatLas>(pcFilePath_, fileFormat_);
	}
	else if (suffix == "pcd")
	{
		fileFormat_ = FileFormat::PCD;
		dataFormat_ = std::make_shared<DataFormatPcd>(pcFilePath_, fileFormat_);
	}
	else if (suffix == "ply")
	{
		fileFormat_ = FileFormat::PLY;
		dataFormat_ = std::make_shared<DataFormatLas>(pcFilePath_, fileFormat_);
	}
	else if (suffix == "txt" || suffix == "xyz" || suffix == "asc" || suffix == "csv" || suffix == "neu" || suffix == "pts")
	{
		fileFormat_ = FileFormat::TXT;
		dataFormat_ = std::make_shared<DataFormatTxt>(pcFilePath_, fileFormat_);
	}
	else if (suffix == "ptx")
	{
		fileFormat_ = FileFormat::PTX;
		dataFormat_ = std::make_shared<DataFormatPtx>(pcFilePath_, fileFormat_);
	}
	else if (suffix == "obj")
	{
		fileFormat_ = FileFormat::OBJ;
		dataFormat_ = std::make_shared <DataFormatObj>(pcFilePath_, fileFormat_);
	}
	else if (suffix == "e57")
	{
#ifdef CONVERT_E57
		fileFormat_ = FileFormat::E57;
		dataFormat_ = std::make_shared<DataFormatE57>(pcFilePath_, fileFormat_);
#endif;
	}
	else if (suffix == "vtk")
	{
		fileFormat_ = FileFormat::VTK;
		dataFormat_ = std::make_shared<DataFormatVtk>(pcFilePath_, fileFormat_);
	}

	if (dataFormat_)
	{
		isPointCloud_ = dataFormat_->IsPointCloud();
	}
	else
	{
		isPointCloud_ = false;
	}
}

