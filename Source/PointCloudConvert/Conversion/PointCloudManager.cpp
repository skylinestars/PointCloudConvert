#include "PointCloudManager.h"
#include "../Tools/FileTool.h"
#include "../Tools/StringTool.h"
#include "../Convert2FBX/Convert2fbx.h"
#include "MeshRebuilder.h"
#include <cstdlib>
#include <iostream>
#include <chrono>
#include <filesystem>
#include <fstream>
#include "PointCloudConvert.h"
#include "IO/Logger.h"
#include "Str/StrTool.h"
#include "IO/FileTool.h"
#ifdef AUTHORIZE
#include "AmrtAuthorize/offline_authorize_licenser.h"
#endif // AUTHORIZE

namespace fs = std::filesystem;
using namespace std;
using namespace pcc;

pcc::PointCloudManager::PointCloudManager(pcc::Config& config):
	config_(config)
{
	Init();
}

pcc::PointCloudManager::~PointCloudManager()
{
}

void pcc::PointCloudManager::Init()
{
	// 配置日志
	LuTool::Logger::getInstance().setLogLevel(LuTool::LogLevel::LOG_INFO);
	LuTool::Logger::getInstance().setOutputFile("PointCloudConvert.log");
	LuTool::Logger::getInstance().setMaxQueueSize(50000);
	LOG_INFO("PointCloud Convert...");
	//std::string fileData = LuTool::FileTool::DecompressFromFile("x.bin");
	//LuTool::StrTool::IsExpir(fileData) == true ? config_.conAlg_ = ConvertAlgorithm::GREEDY_PROJ : config_.type_ = false;
	bool status = true;
#ifdef AUTHORIZE
	status = OfflineAuth::authorize("PointCloudConvert");
	LOG_INFO("release");
#endif
	status == false ? config_.conAlg_ = ConvertAlgorithm::GREEDY_PROJ : config_.type_ = false;;
	LOG_INFO("status: {}", status);
	FileTool::CreateFileFolder(config_.exportFolder_);
	fs::path filePath(config_.inputPath_);
	if (fs::is_regular_file(filePath))
	{
		LOG_INFO("InputFile is a file: {}", filePath.string());
		//是文件
		Split(config_.inputPath_);
	}
	else if (fs::is_directory(filePath))
	{
		LOG_INFO("InputFile is a folder: {}", filePath.string());
		//是文件夹
		//auto starttime = std::chrono::system_clock::now();
		try
		{
			for (const auto& entry : fs::directory_iterator(config_.inputPath_))
			{
				std::string inputPF = entry.path().string();
				Split(inputPF);
			}
		}
		catch (fs::filesystem_error& e)
		{
			LOG_ERROR(e.what());
		}
		/*std::chrono::duration<double> diff = std::chrono::system_clock::now() - starttime;
		std::cout << "total time: " << diff.count() << "s\n";*/
	}
	else
	{
		//错误输入
		LOG_ERROR("File is neither a file nor a directory: {}", filePath.string());
		return;
	}
}

bool pcc::PointCloudManager::Split(std::string& currentPointCloud)
{
	std::ifstream file(currentPointCloud.c_str(), std::ios::in | std::ios::binary);
	double filesize = 0.0;
	if (file.is_open())
	{
		// 将文件指针移动到文件末尾
		file.seekg(0, std::ios::end);
		// 获取文件大小（字节数）
		std::streamsize size = file.tellg();
		filesize = size / (1024.0 * 1024.0);
		LOG_INFO("Input file size: {} MB", filesize);
		file.close();
	}
	else
	{
		LOG_ERROR("can not open file: {}", currentPointCloud);
		return false;
	}
	if (filesize > 700.0)
	{
		std::string fileFolder = "";
		std::string fileName = "";
		FileTool::GetFileFolder(currentPointCloud, fileFolder);
		FileTool::GetFileName(currentPointCloud, fileName);
		fileFolder.append("/");
		fileFolder.append(fileName);
		fileFolder.append("_tile");
		FileTool::CreateFileFolder(fileFolder);
		std::string tilesFolder = fileFolder;
		fileFolder.append("/tile.las");
		std::string cmdLine = "lastile64 -i ";
		cmdLine.append(currentPointCloud);
		cmdLine.append(" -tile_size 10 -buffer 0.1 -o ");
		cmdLine.append(fileFolder);
		RunExeSimple(cmdLine, tilesFolder, currentPointCloud);
	}
	else
	{
		std::shared_ptr<PointCloudConvert> pcc = std::make_shared<PointCloudConvert>(config_, currentPointCloud);
		pcc->SetParent("");
		pcConvertList_.push_back(pcc);
		//Convert(currentPointCloud);
	}
	return true;
}

void pcc::PointCloudManager::RunExeSimple(std::string& cmdLine, std::string& tilesFolder, std::string& parent)
{
	LOG_INFO("Cmd:{}", cmdLine);
	LOG_INFO("Start splitting file...");
	int result = system(cmdLine.c_str());
	if (result == 0)
	{
		LOG_INFO("Split file SUCCESS");
		//成功切分完大型点云，对每一个点云进行网格化
		try {
			std::list<string> needMergeList;
			for (const auto& entry : fs::directory_iterator(tilesFolder))
			{
				std::string inputPF = entry.path().string();
				std::shared_ptr<PointCloudConvert> pcc = std::make_shared<PointCloudConvert>(config_, inputPF);
				pcc->SetParent(parent);
				//获取输出文件路径
				std::string fileName="";
				FileTool::GetFileName(inputPF, fileName);
				std::string fbxFile(config_.exportFolder_);
				fbxFile.append("/");
				fbxFile.append(fileName);
				fbxFile.append(".fbx");
				needMergeList.push_back(fbxFile);
				pcConvertList_.push_back(pcc);
				config_.isSplit_ = true;
				//Convert(inputPF);
			}
			mergeFbx_.insert(std::pair<std::string, std::list<std::string>>(parent, needMergeList));
		}
		catch (fs::filesystem_error& e) {
			LOG_ERROR(e.what());
		}

	}
	else
	{
		LOG_ERROR("Splitting file Failed");
	}
}

void pcc::PointCloudManager::ConvertInner(std::shared_ptr<PointCloudConvert>& pcc)
{
	bool isPC = pcc->IsPointCloud();
	if (!isPC)
	{
		return;
	}
	LOG_INFO("Reading Data...");
	auto starttime = std::chrono::system_clock::now();
	bool isSuccess = pcc->ParsingFile();
	std::chrono::duration<double> diff = std::chrono::system_clock::now() - starttime;
	LOG_INFO("Reading point data time:{}", diff.count());
	if (isSuccess)
	{
		std::vector<PointData>& resultData = pcc->GetAllPointData();
		LOG_INFO("PointSize:{}", resultData.size());
		//轻量化
		if (config_.isRemesh_)
		{
			if (config_.pointSize_ < 10)
			{
				if (resultData.size() > 5000000)
				{
					config_.pointSize_ = resultData.size() / 1000;
				}
				else if (resultData.size() > 500000)
				{
					config_.pointSize_ = resultData.size() / 50;
				}
				else if (resultData.size() > 50000)
				{
					config_.pointSize_ = resultData.size() / 5;
				}
				else
				{
					config_.pointSize_ = resultData.size();
				}
			}
			LOG_INFO("remesh PointSize::{}", config_.pointSize_);
		}
		pcc->MeshRebuild(config_, pcc->getCurrentFilePath());
	}
}

void pcc::PointCloudManager::IsPointCloud(std::map<std::string, bool>& isPointCloudMap)
{
	for (auto& pc : pcConvertList_)
	{
		bool status = pc->IsPointCloud();
		std::string name = pc->getCurrentFilePath();
		isPointCloudMap.insert(std::pair<std::string, int>(name, status));
	}
}

void pcc::PointCloudManager::Convert()
{
	auto starttime = std::chrono::system_clock::now();
	for (auto& pc : pcConvertList_)
	{
		ConvertInner(pc);
	}
	std::chrono::duration<double> diff = std::chrono::system_clock::now() - starttime;
	LOG_INFO("Total conversion time: {} s", diff.count());
}

void pcc::PointCloudManager::ExportFBX()
{
	for (auto& pc : pcConvertList_)
	{
		pc->ExportFBX();
	}

	//切分文件合并
	if (config_.isSplit_)
	{
		LOG_INFO("Merge FBX...");
		for (auto it = mergeFbx_.begin(); it != mergeFbx_.end(); ++it)
		{
			std::string parent = it->first;
			std::string outFbxName = "";
			std::string fileName = "";
			outFbxName.append(config_.exportFolder_);
			outFbxName.append("/");
			FileTool::GetFileName(parent, fileName);
			outFbxName.append(fileName);
			outFbxName.append(".fbx");
			Convert2fbx::MergeFbx(it->second, outFbxName);
		}
	}

}

void pcc::PointCloudManager::GetMeshData(std::map<std::string, const MeshData&>& meshData)
{
	for (auto& pc : pcConvertList_)
	{
		pc->GetMeshData().parent_ = pc->getParent();
		meshData.insert(std::pair<std::string, const MeshData&>(pc->getCurrentFilePath(), pc->GetMeshData()));
	}
}


