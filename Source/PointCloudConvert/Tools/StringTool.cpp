#include "StringTool.h"
#include <iostream>
#include <sstream>
#include <string>
#include <locale>
#include <cwchar>
#include <regex>
using namespace std;

void pcc::StringTool::GetWKTProjCode(const char* wkt, std::string& name, std::string& code)
{
    std::string wktStr(wkt);
    int indexStart = -1;
    int indexEnd = -1;
    GetWKTAttribute(wktStr, "PROJCS", indexStart, indexEnd);
    if (indexStart <0 || indexEnd <0)
    {
        return;
    }
    string projStr = wktStr.substr(indexStart, indexEnd - indexStart);

    //解析EPSG的名字
    string projName = "";
    GetWKTAttributeName(projStr, projName);
    name.append(projName);

    //解析EPSG的代号
    indexStart = -1;
    indexEnd = -1;
    GetWKTAttribute(projStr, "AUTHORITY", indexStart, indexEnd);
    if (indexStart < 0 || indexEnd < 0)
    {
        return;
    }
    string epsgStr = projStr.substr(indexStart, indexEnd - indexStart);
    size_t douhaoIndex = epsgStr.find(',');
    if (douhaoIndex == string::npos)
    {
        return;
    }
    string epsgCodeTemp = epsgStr.substr(douhaoIndex, epsgStr.size() - douhaoIndex);
    string epsgCode = ""; 
    GetWKTAttributeName(epsgCodeTemp, epsgCode);
    code.append(epsgCode);
}

std::vector<std::string> pcc::StringTool::Split(const char* text, char separator)
{
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(text);
    while (std::getline(tokenStream, token, separator)) 
    {
        tokens.push_back(token);
    }
    return tokens;
}

float pcc::StringTool::ByteToFloat(std::vector<unsigned char> data, int start)
{
    unsigned char byte[4];
    byte[0] = data[start++];
    byte[1] = data[start++];
    byte[2] = data[start++];
    byte[3] = data[start];
    float* floatPtr;
    floatPtr = reinterpret_cast<float*>(byte);
    return (*floatPtr);
}

void pcc::StringTool::SingleToRGB(float single, float& r, float& g, float& b)
{
    float R = 0, G = 0, B = 0;
    if (single<0.333f)
    {
        //蓝->绿  (0,0,1)->(0,1,0)
        float percent = single / 0.333f;
        r = 0;
        g = percent;
        b = 1.0f - percent;
    }
    else if (single<0.666f)
    {
        //绿到黄 (0,1,0)->(1,1,0)
        float percent = (single - 0.333f) / (0.666f - 0.333f);
        r = percent;
        g = 1.0f;
        b = 0;

    }
    else
    {
        //黄到红 (1,1,0)->(1,0,0)
        float percent = (single - 0.666f) / (1.0f - 0.666f);
        r = 1.0f;
        g = 1.0f - percent;
        b = 0;
    }
}

bool pcc::StringTool::ContainsChinese(const char* str)
{
    char c;
    while (1)
    {
        c = *str++;
        if (c == 0) break; //如果到字符串尾则说明该字符串没有中文字符
        if (c & 0x80) //如果字符高位为1且下一字符高位也是1则有中文字符
            if (*str & 0x80) return true;
    }
    return false;
}

bool pcc::StringTool::TxtLineNormalize(std::string& line)
{
    //去掉多余的\r\n
    std::regex rnRegex("[\\r\\n]+");
    line = std::regex_replace(line, rnRegex, "");

    //将特殊符号（空格、制表符、逗号）（多个）转换为一个空格
    std::regex spacesTabsCommaRegex("[ \\t,]+");
    line = std::regex_replace(line, spacesTabsCommaRegex, " ");
   
    //是否除了数字、空格、负号、小数点还包含其他字符
    std::regex pattern(R"([^\d. -])");
    bool isSearch = std::regex_search(line, pattern);
    return !isSearch;
}

void pcc::StringTool::ConvertToColor(float* colorArray, unsigned int color, bool hasA)
{
    if (hasA)
    {
        colorArray[3] = (color >> 24) & 0xFF;
        colorArray[0] = (color >> 16) & 0xFF;
        colorArray[1] = (color >> 8) & 0xFF;
        colorArray[2] = color & 0xFF;
    }
    else
    {
        colorArray[0] = (color >> 16) & 0xFF;
        colorArray[1] = (color >> 8) & 0xFF;
        colorArray[2] = color & 0xFF;
    }
}

void pcc::StringTool::GetWKTAttribute(const std::string& wkt, const std::string& key, int& start, int& end, int level)
{
    int currentLevel = 0;
    for (int i=0; i< wkt.size(); ++i)
    {
        if (wkt.at(i) == '[')
        {
            ++currentLevel;
        }
        else if (wkt.at(i) == ']')
        {
            --currentLevel;
        }
        string target = wkt.substr(i, key.size());
        if (target == key && currentLevel== level)
        {
            start = i + key.size();
            int zkh = 0;
            bool isFirst = false;
            for (unsigned j = start; j < wkt.size(); ++j)
            {
                if (wkt.at(j) == '[')
                {
                    ++zkh;
                }
                else if (wkt.at(j) == ']')
                {
                    --zkh;
                    if (zkh == 0)
                    {
                        end = j+1;
                        break;
                    }
                }
            }
            break;
        }
       
    }

}

void pcc::StringTool::GetWKTAttributeName(const std::string& attr, std::string& name)
{
    size_t start = attr.find('"');
    if (start == string::npos)
    {
        return;
    }
    int end = -1;
    ++start;
    for (int i= start; i< attr.size(); ++i)
    {
        if (attr.at(i)=='"')
        {
            end = i;
            break;
        }
    }
    if (end<0)
    {
        return;
    }
    name.append(attr.substr(start, end-start));
}
