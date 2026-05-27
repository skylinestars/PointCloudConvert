/**
 * 字符串解析类
 * Author: WangLu
 * Date:   2024-05-16
 */
#pragma once
#include<string>
#include<vector>

namespace pcc
{
	class StringTool
	{
	public:
		static void GetWKTProjCode(const char* wkt, std::string& name, std::string& code);//解析WKT坐标系
		static std::vector<std::string> Split(const char* text, char separator);
		static float ByteToFloat(std::vector<unsigned char> data, int start);
		static void SingleToRGB(float single, float& r, float& g, float &b);
		static bool ContainsChinese(const char* str);
		static bool TxtLineNormalize(std::string& line);
		static void ConvertToColor(float* colorArray, unsigned int color, bool hasA);
	private:
		static void GetWKTAttribute(const std::string& wkt, const std::string& key, int& start, int& end, int level = 1);
		static void GetWKTAttributeName(const std::string& attr, std::string& name);
	};
}