/**
 * 文件工具类
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include<string>
#include<vector>
#include <codecvt>

namespace pcc
{
	class FileTool
	{
	public:
		static void GetFileSuffix(const std::string& fileName, std::string& fileSuffix);
		static void GetFileFolder(const std::string& fileName, std::string& fileSuffix);
		static void GetFileName(const std::string& filePath, std::string& fileName);
		static void GetFileNameAndSuffix(const std::string& filePath, std::string& fileName);
		static void SaveFile(const std::string& fileName, std::string& context);
		static std::vector<char> Decompress(char* input, int inputLength, int outputLength);
		static bool FileExists(const std::string& fileName);
		static bool FolderExists(const std::string& folderName);
		static bool CreateFileFolder(const std::string& fileName);
		static void NormalPath(std::string& filePath);
		static bool PCCCopyFile(const std::string& sourcePath, const std::string& destinationPath);
		static std::string TryConvertToGb2312(std::string const& str);
		static bool IsTextUTF8(const char* str, uint64_t length);
		static std::string utf8_to_gb2312(std::string const& strUtf8);
		static void DeleteFolder(std::string& filepath);
		
	};
}