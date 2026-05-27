#ifdef CONVERT_FBX
#include "Convert2fbx.h"
#include "../Tools/StringTool.h"
#include "../Tools/FileTool.h"
#include <fbxsdk.h>
#include <fbxsdk/fileio/fbxiosettings.h>
#include <iostream>
#include <cstdio>
#include "IO/Logger.h"

pcc::Convert2fbx::Convert2fbx(MeshData& meshData, Config& config)
{
	ToFBX(meshData, config);
}

void pcc::Convert2fbx::ToFBX(MeshData& meshData, Config& config)
{
	if (meshData.vertexs_.size()==0)
	{
		return;
	}
	// Create the SDK manager.
	FbxManager* lSdkManager = FbxManager::Create();
	// Create the scene.
	FbxScene* lScene = FbxScene::Create(lSdkManager, "Scene Name");
	// Get the root node of the scene.
	FbxNode* lRootNode = lScene->GetRootNode();
	FbxNode* lNode = FbxNode::Create(lScene, "");
	FbxMesh* fbxMesh = FbxMesh::Create(lScene, "mesh");

	// 顶点
	int vertixCount = meshData.vertexs_.size();
	fbxMesh->InitControlPoints(vertixCount);
	FbxVector4* lControlPoints = fbxMesh->GetControlPoints();
	FbxVector4 lControlPoint;
	for (size_t i = 0, j = 0; i < vertixCount; i++)
	{
		if (config.isYup_)
			lControlPoint = FbxVector4(meshData.vertexs_[i][0], meshData.vertexs_[i][2], -meshData.vertexs_[i][1]);
		else
			lControlPoint = FbxVector4(meshData.vertexs_[i][0], meshData.vertexs_[i][1], meshData.vertexs_[i][2]);

		lControlPoints[i] = lControlPoint * config.scale_;
	}

	FbxGeometryElementUV* lUVElement = nullptr;
	if (config.hasColor_)
	{
		//顶点颜色
		FbxGeometryElementVertexColor* vertexColors = fbxMesh->CreateElementVertexColor();
		vertexColors->SetMappingMode(FbxGeometryElement::eByControlPoint);
		vertexColors->SetReferenceMode(FbxGeometryElement::eDirect);
		//vertexColors->GetDirectArray().SetCount(vertixCount);
		for (int i = 0; i < vertixCount; ++i)
		{
			FbxColor color(meshData.colors_[i][0], meshData.colors_[i][1], meshData.colors_[i][2], meshData.colors_[i][3]);
			//vertexColors->GetDirectArray().SetAt(i, color);
			vertexColors->GetDirectArray().Add(color);
		}
	}
	//UV
	if (config.hasTexture_)
	{
		int vertexCount = fbxMesh->GetControlPointsCount();
		lUVElement = fbxMesh->CreateElementUV("DiffuseUV");
		FBX_ASSERT(lUVElement != NULL);
		lUVElement->SetMappingMode(FbxGeometryElement::eByPolygonVertex);
		lUVElement->SetReferenceMode(FbxGeometryElement::eIndexToDirect);
		for (unsigned i = 0; i < meshData.uvs_.size(); ++i)
		{
			FbxVector2 lVectors(meshData.uvs_[i][0], meshData.uvs_[i][1]);
			lUVElement->GetDirectArray().Add(lVectors);
		}
		lUVElement->GetIndexArray().SetCount(meshData.indices_.size() * 3);
		//Material Texture
		FbxString lMaterialName = "material";
		FbxString lShadingName = "Phong";
		FbxDouble3 lBlack(0.0, 0.0, 0.0);
		FbxDouble3 lwhite(1.0, 1.0, 1.0);
		FbxDouble3 lDiffuseColor(0.75, 0.75, 0.0);
		auto lMaterial = FbxSurfacePhong::Create(lScene, lMaterialName.Buffer());

		// Generate primary and secondary colors.
		lMaterial->Emissive.Set(lBlack);
		lMaterial->Ambient.Set(lwhite);
		lMaterial->AmbientFactor.Set(1.);
		// Add texture for diffuse channel
		lMaterial->Diffuse.Set(lDiffuseColor);
		lMaterial->DiffuseFactor.Set(1.);
		//lMaterial->TransparencyFactor.Set(0.4);
		lMaterial->ShadingModel.Set(lShadingName);
		lMaterial->Shininess.Set(0.5);
		lMaterial->Specular.Set(lwhite);
		lMaterial->SpecularFactor.Set(0.3);
		lNode->AddMaterial(lMaterial);
		FbxFileTexture* lTexture = FbxFileTexture::Create(lScene, "Diffuse Texture");
		// Set texture properties.
		/*std::string textureName = "defalue";
		FileTool::GetFileName(config.exportTexturePath_, textureName);*/

		lTexture->SetFileName(meshData.fbxTexPath_.c_str()); // Resource file is in current directory. config.exportTexturePath_.c_str()
		
		lTexture->SetTextureUse(FbxTexture::eStandard);
		lTexture->SetMappingType(FbxTexture::eUV);
		lTexture->SetMaterialUse(FbxFileTexture::eModelMaterial);
		lTexture->SetSwapUV(false);
		lTexture->SetTranslation(0.0, 0.0);
		lTexture->SetScale(1.0, 1.0);
		lTexture->SetRotation(0.0, 0.0);
		// don't forget to connect the texture to the corresponding property of the material
		if (lMaterial)
			lMaterial->Diffuse.ConnectSrcObject(lTexture);
		 
			
	}

	// 面索引
	for (unsigned i = 0; i < meshData.indices_.size(); ++i)
	{
		fbxMesh->BeginPolygon();
		for (unsigned j = 0; j < meshData.indices_[i].size(); ++j)
		{
			fbxMesh->AddPolygon(meshData.indices_[i][j]);
			if (config.hasTexture_)
			{
				lUVElement->GetIndexArray().SetAt(i * meshData.indices_[i].size() + j, meshData.uvIndices_[i][j]);
			}
		}
		fbxMesh->EndPolygon();
	}

	lNode->SetNodeAttribute(fbxMesh);
	lRootNode->AddChild(lNode);

	// Create an IOSettings object.
	FbxIOSettings* ios = FbxIOSettings::Create(lSdkManager, IOSROOT);
	lSdkManager->SetIOSettings(ios);
	// ... Configure the FbxIOSettings object here ... TODO

	// Create an exporter.
	FbxExporter* lExporter = FbxExporter::Create(lSdkManager, "");
	(*(lSdkManager->GetIOSettings())).SetBoolProp(EXP_FBX_EMBEDDED, true);
	(*(lSdkManager->GetIOSettings())).SetBoolProp(EXP_FBX_MATERIAL, true);
	(*(lSdkManager->GetIOSettings())).SetBoolProp(EXP_FBX_TEXTURE, true);
	//可以选择文件格式
	/*const char* lFileTypes[] =
	{
		"_dae.dae",            "Collada DAE (*.dae)",
		"_fbx7binary.fbx", "FBX binary (*.fbx)",
		"_fbx7ascii.fbx",  "FBX ascii (*.fbx)",
		"_fbx6binary.fbx", "FBX 6.0 binary (*.fbx)",
		"_fbx6ascii.fbx",  "FBX 6.0 ascii (*.fbx)",
		"_obj.obj",            "Alias OBJ (*.obj)",
		"_dxf.dxf",            "AutoCAD DXF (*.dxf)"
	};
	int lFileFormat = lSdkManager->GetIOPluginRegistry()->FindWriterIDByDescription(lFileTypes[3]);*/
	int lFileFormat = lSdkManager->GetIOPluginRegistry()->GetNativeWriterFormat();

	// Initialize the exporter.
	bool lExportStatus;
#ifdef _WIN32
	if (StringTool::ContainsChinese(meshData.fbxPath_.c_str()))
	{
		FbxString retStr = "";
		char* newStr = NULL;

		FbxAnsiToUTF8(meshData.fbxPath_.c_str(), newStr);// Fbx Sdk 提供的字符编码转换API
		if (NULL != newStr)
		{
			retStr = newStr;
			delete[] newStr; 
		}
		lExportStatus = lExporter->Initialize(retStr, lFileFormat, lSdkManager->GetIOSettings());
	}
	else
#endif
	{
		lExportStatus = lExporter->Initialize(meshData.fbxPath_.c_str(), lFileFormat, lSdkManager->GetIOSettings());
	}
	
	// Export the scene to the file.
	lExporter->Export(lScene);
	lScene->Destroy();
	lExporter->Destroy(true);
	std::remove(meshData.fbxTexPath_.c_str());
	if (lExportStatus)
	{
		LOG_INFO("Success: {}", meshData.fbxPath_.c_str());
	}
	else
	{
		LOG_ERROR("Fail: {}", meshData.fbxPath_.c_str());
	}
	
}


int LoadScene(FbxManager* pSdkManager, FbxScene* pScene, const char* filename) {
	// Create the io settings object.
	FbxIOSettings* ios = FbxIOSettings::Create(pSdkManager, IOSROOT);
	pSdkManager->SetIOSettings(ios);

	// Create an importer using our sdk manager.
	FbxImporter* lImporter = FbxImporter::Create(pSdkManager, "");

	// Use the first argument as the filename for the importer.
	if (!lImporter->Initialize(filename, -1, pSdkManager->GetIOSettings())) {
		printf("Call to FbxImporter::Initialize() failed.\n");
		printf("Error returned: %s\n\n", lImporter->GetStatus().GetErrorString());
		lImporter->Destroy();
		return -1;
	}

	// Import the contents of the file into the scene.
	lImporter->Import(pScene);

	// The file has been imported; we can get rid of the importer.
	lImporter->Destroy();
	return 0;
}

void StartMerging(std::string& fbxFile, FbxManager* lSdkManager, FbxScene* lMyRefScene, unsigned int index)
{

	std::string fbxsceneName = "FbxScene" + std::to_string(index);
	// Create a new scene so it can be populated by the imported file.
	FbxScene* lCurrentScene = FbxScene::Create(lSdkManager, fbxsceneName.c_str());
	// Load the scene.
	LoadScene(lSdkManager, lCurrentScene, fbxFile.c_str());
	std::string childName = "NodeName" +std::to_string(index);
	// Modify the scene. In this example, only one node name is changed.
	lCurrentScene->GetRootNode()->GetChild(0)->SetName(childName.c_str());
	// Move the node tree of the currently loaded scene into the reference scene.
	int lNumChildren = lCurrentScene->GetRootNode()->GetChildCount();
	for (int i = 0; i < lNumChildren; i++) {

		// Obtain a child node from the currently loaded scene.
		FbxNode* lChildNode = lCurrentScene->GetRootNode()->GetChild(i);

		// Attach the child node to the reference scene's root node.
		lMyRefScene->GetRootNode()->AddChild(lChildNode);
	}
	// Remove the children from the root node.
	lCurrentScene->GetRootNode()->DisconnectAllSrcObject();
	// Move other objects to the reference scene.
	int lNumSceneObjects = lCurrentScene->GetSrcObjectCount();
	for (int i = 0; i < lNumSceneObjects; i++) {
		FbxObject* lObj = lCurrentScene->GetSrcObject(i);
		if (lObj == lCurrentScene->GetRootNode() || *lObj == lCurrentScene->GetGlobalSettings()) {
			// Don't move the root node or the scene's global settings; these
			// objects are created for every scene.
			continue;
		}
		// Attach the object to the reference scene.
		lObj->ConnectDstObject(lMyRefScene);
	}
	// Disconnect all scene objects.
	lCurrentScene->DisconnectAllSrcObject();
	lCurrentScene->Destroy();

	std::remove(fbxFile.c_str());
}

void pcc::Convert2fbx::MergeFbx(std::list<std::string>& fbxList, std::string& srcFbxName)
{
	if (fbxList.size()==0)
	{
		LOG_ERROR("ERROR: fbxList size is 0");
		return;
	}
	// Create an SDK manager.
	FbxManager* lSdkManager = FbxManager::Create();

	// Create a reference scene to store the contents of the currently loaded scene.
	FbxScene* lMyRefScene = FbxScene::Create(lSdkManager, "My Reference Scene");
 
	int index = 0;
	for (std::list<std::string>::iterator it = fbxList.begin(); it != fbxList.end(); ++it) 
	{
		StartMerging(*it, lSdkManager, lMyRefScene,index);
		index++;
	}
	/* 
	std::string fbxpath1 = "D:/Data/model/pointcloud/xzgl/Fbx/TileOutFbx/tile_475390_4419190.fbx";
	StartMerging(fbxpath1, lSdkManager, lMyRefScene, 1);
	std::string fbxpath2 = "D:/Data/model/pointcloud/xzgl/Fbx/TileOutFbx/tile_475390_4419200.fbx";
	StartMerging(fbxpath2, lSdkManager, lMyRefScene, 2);*/

	FbxExporter* lExporter = FbxExporter::Create(lSdkManager, "");
	(*(lSdkManager->GetIOSettings())).SetBoolProp(EXP_FBX_EMBEDDED, true);
	(*(lSdkManager->GetIOSettings())).SetBoolProp(EXP_FBX_MATERIAL, true);
	(*(lSdkManager->GetIOSettings())).SetBoolProp(EXP_FBX_TEXTURE, true);
	int lFileFormat = lSdkManager->GetIOPluginRegistry()->GetNativeWriterFormat();
	bool lExportStatus = lExporter->Initialize(srcFbxName.c_str(), lFileFormat, lSdkManager->GetIOSettings());
	 
	lExporter->Export(lMyRefScene);
	lMyRefScene->Destroy();
	lSdkManager->Destroy();

	for (std::list<std::string>::iterator it = fbxList.begin(); it != fbxList.end(); ++it)
	{
		std::string fileName = "";
		std::string foloder = "";
		pcc::FileTool::GetFileName(*it, fileName);
		pcc::FileTool::GetFileFolder(*it, foloder);
		std::string deleteFile = foloder + "/" + fileName + ".fbm";
		std::cout << "Delete folder:" << deleteFile << std::endl;
		pcc::FileTool::DeleteFolder(deleteFile);
	}
}

#endif
