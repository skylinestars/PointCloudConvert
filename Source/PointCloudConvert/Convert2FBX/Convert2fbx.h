/**
 * 网格重建和导出FBX
 * Author: WangLu
 * Date:   2024-06-03
 */
#ifdef CONVERT_FBX
#pragma once

#include <vector>
#include <PointCloudConvert/Conversion/DataStructure.h>
#include <list>
namespace pcc
{
	class Convert2fbx
	{
	public:
		Convert2fbx(MeshData& meshData, Config& config);
		void ToFBX(MeshData& meshData, Config& config);
		static void MergeFbx(std::list<std::string>& fbxFolder, std::string& srcFbxName);
	};
}
#endif // CONVERT_FBX