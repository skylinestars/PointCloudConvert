#include "FileTool.h"
#include <algorithm> 
#include <fstream>
#include <cstdio>
#include <iostream>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <iconv.h>
#include <cstring>
#endif
#include <algorithm>

using namespace std;
using namespace pcc;

void FileTool::GetFileSuffix(const std::string& fileName, std::string& fileSuffix)
{
	if (fileName.size()<1)
	{
		return;
	}
	std::string::size_type pos = fileName.rfind('.');
	std::string strExt = fileName.substr(pos == std::string::npos ? fileName.length() : pos + 1);
	std::transform(strExt.begin(), strExt.end(), strExt.begin(), ::tolower);
	fileSuffix.clear();
	fileSuffix.append(strExt);
}

void pcc::FileTool::GetFileFolder(const std::string& filePath, std::string& fileName)
{
    std::string filePathTemp = filePath;
    NormalPath(filePathTemp);
    std::string::size_type rx = filePathTemp.rfind('/');
    if (rx == string::npos)
    {
        return;
    }
    fileName.clear();
    fileName.append(filePathTemp.substr(0, rx));
}

void pcc::FileTool::GetFileName(const std::string& filePath, std::string& fileName)
{
    std::string filePathTemp = filePath;
    NormalPath(filePathTemp);
    std::string::size_type rx = filePathTemp.rfind('/');
    std::string::size_type dian = filePathTemp.rfind('.');
    if (rx==string::npos || dian == string::npos)
    {
        return;
    }
    fileName.clear();
    fileName.append(filePathTemp.substr(rx + 1, dian - rx - 1));
}

void pcc::FileTool::GetFileNameAndSuffix(const std::string& filePath, std::string& fileName)
{
    std::string filePathTemp = filePath;
    NormalPath(filePathTemp);
    std::string::size_type rx = filePathTemp.rfind('/');
    if (rx == string::npos)
    {
        return;
    }
    fileName.clear();
    fileName.append(filePathTemp.substr(rx + 1, filePath.size() - rx - 1));

}

void pcc::FileTool::SaveFile(const std::string& fileName, std::string& content)
{
	FILE* file = fopen(fileName.c_str(), "w"); 
	if (file != NULL) 
	{	
		fprintf(file, "%s", content.c_str()); 
		fclose(file);
	}
	else {
		cout << "ERROR SaveFile" << endl;
	}
}

std::vector<char> pcc::FileTool::Decompress(char* input, int inputLength, int outputLength)
{
    unsigned iidx = 0;
    unsigned oidx = 0;
    std::vector<char> output(outputLength);
    do
    {
        char ctrl = input[iidx++];

        if (ctrl < (1 << 5))
        {
            ctrl++;

            if (oidx + ctrl > outputLength)
            {
                return output;
            }

            do
                output[oidx++] = input[iidx++];
            while ((--ctrl) != 0);
        }
        else
        {
            char len = ctrl >> 5;
            int reference = (int)(oidx - ((ctrl & 0x1f) << 8) - 1);
            if (len == 7)
                len += input[iidx++];
            reference -= input[iidx++];
            if (oidx + len + 2 > outputLength)
            {
                return output;
            }
            if (reference < 0)
            {
                return output;
            }
            output[oidx++] = output[reference++];
            output[oidx++] = output[reference++];
            do
                output[oidx++] = output[reference++];
            while ((--len) != 0);
        }
    } while (iidx < inputLength);

    return output;
}

bool pcc::FileTool::FileExists(const std::string& fileName)
{
    std::ifstream file(fileName);
    bool exist =  file.good();
    file.close();
    return exist;
}

bool pcc::FileTool::FolderExists(const std::string& folderName)
{
    struct stat info;
    if (stat(folderName.c_str(), &info) != 0)
        return false;
    else if (info.st_mode & S_IFDIR)
        return true;
    else
        return false;
}

bool pcc::FileTool::CreateFileFolder(const std::string& fileName)
{
    int status;
    #ifdef _WIN32
    status = mkdir(fileName.c_str());
    #else
    status = mkdir(fileName.c_str(), 0755);
    #endif
    return status == 0 ? true : false;
}

void pcc::FileTool::NormalPath(std::string& filePath)
{
    replace(filePath.begin(), filePath.end(), '\\', '/'); //替换'\'为'/
}

bool pcc::FileTool::PCCCopyFile(const std::string& sourcePath, const std::string& destinationPath)
{
    std::ifstream sourceFile(sourcePath, std::ios::binary);
    std::ofstream destinationFile(destinationPath, std::ios::binary);

    if (!sourceFile || !destinationFile) {
        return false;
    }

    destinationFile << sourceFile.rdbuf();
    return true;
}

std::string pcc::FileTool::TryConvertToGb2312(std::string const& str)
{
    if (IsTextUTF8(str.c_str(), str.size()))
        return utf8_to_gb2312(str);

    return str;
}

bool pcc::FileTool::IsTextUTF8(const char* str, uint64_t length)
{
    int nBytes = 0;//UFT8可用1-6个字节编码,ASCII用一个字节
    unsigned char chr;
    bool bAllAscii = true; //如果全部都是ASCII, 说明不是UTF-8
    for (int i = 0; i < length; ++i)
    {
        chr = *(str + i);
        if ((chr & 0x80) != 0) // 判断是否ASCII编码,如果不是,说明有可能是UTF-8,ASCII用7位编码,但用一个字节存,最高位标记为0,o0xxxxxxx
            bAllAscii = false;
        if (nBytes == 0) //如果不是ASCII码,应该是多字节符,计算字节数
        {
            if (chr >= 0x80)
            {
                if (chr >= 0xFC && chr <= 0xFD)
                    nBytes = 6;
                else if (chr >= 0xF8)
                    nBytes = 5;
                else if (chr >= 0xF0)
                    nBytes = 4;
                else if (chr >= 0xE0)
                    nBytes = 3;
                else if (chr >= 0xC0)
                    nBytes = 2;
                else
                    return false;

                nBytes--;
            }
        }
        else //多字节符的非首字节,应为 10xxxxxx
        {
            if ((chr & 0xC0) != 0x80)
                return false;

            nBytes--;
        }
    }
    if (nBytes > 0) //违返规则
        return false;
    if (bAllAscii) //如果全部都是ASCII, 说明不是UTF-8
        return false;

    return true;
}

#ifdef _WIN32
std::string pcc::FileTool::utf8_to_gb2312(std::string const& strUtf8)
{
    std::wstring_convert<std::codecvt_utf8<wchar_t>> cutf8;
    std::wstring wTemp = cutf8.from_bytes(strUtf8);
#ifdef _MSC_VER
    std::locale loc("zh-CN");
#else
    std::locale loc("zh_CN.GB18030");
#endif
    const wchar_t* pwszNext = nullptr;
    char* pszNext = nullptr;
    mbstate_t state = {};

    std::vector<char> buff(wTemp.size() * 2);
    int res = std::use_facet<std::codecvt<wchar_t, char, mbstate_t> >
        (loc).out(state,
            wTemp.data(), wTemp.data() + wTemp.size(), pwszNext,
            buff.data(), buff.data() + buff.size(), pszNext);

    if (std::codecvt_base::ok == res)
    {
        return std::string(buff.data(), pszNext);
    }
    return "";
}
#else
int charset_convert(const char* from_charset, const char* to_charset,
    char* in_buf, size_t in_left, char* out_buf, size_t out_left)
{
    iconv_t icd = (iconv_t)-1;
    size_t sRet = -1;
    char* pIn = in_buf;
    char* pOut = out_buf;
    size_t outLen = out_left;

    if (NULL == from_charset || NULL == to_charset || NULL == in_buf || 0 >= in_left || NULL == out_buf || 0 >= out_left)
    {
        return -1;
    }

    icd = iconv_open(to_charset, from_charset);
    if ((iconv_t)-1 == icd)
    {
        return -1;
    }

    sRet = iconv(icd, &pIn, &in_left, &pOut, &out_left);
    if ((size_t)-1 == sRet)
    {
        iconv_close(icd);
        return -1;
    }

    out_buf[outLen - out_left] = 0;
    iconv_close(icd);
    return (int)(outLen - out_left);
}
std::string pcc::FileTool::utf8_to_gb2312(std::string const& strUtf8)
{
    char* pIn = new char[strUtf8.length() + 1];
    std::strcpy(pIn, strUtf8.c_str());
    char* pOut = NULL;
    size_t outLen = 0;
    size_t inLen = 0;
    int iRet = -1;

    inLen = strUtf8.size();
    outLen = inLen * 3;
    pOut = (char*)malloc(sizeof(char) * outLen);
    if (NULL == pOut)
    {
        delete[] pIn;
        delete[] pOut;
        return "";
    }
    memset(pOut, 0, sizeof(char) * outLen);
    charset_convert("UTF-8", "GB2312", pIn, inLen, pOut, outLen);
   
    std::string result = pOut;
    delete[] pIn;
    delete[] pOut;
    return result;
}
#endif


void pcc::FileTool::DeleteFolder(std::string& filepath)
{
#ifdef _WIN32
    std::string command = "rmdir /s /q ";
    std::replace(filepath.begin(), filepath.end(), '/', '\\');
#else
    std::string command = "rm -r ";
#endif
    command += filepath;
    std::cout << command << std::endl;
    int result = std::system(command.c_str());
    if (result == 0) {
        std::cout << "DeleteFolder success" << std::endl;
    }
    else {
        std::cerr << "DeleteFolder failed" << std::endl;
    }
   
}