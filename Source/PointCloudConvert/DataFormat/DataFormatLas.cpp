#include "DataFormatLas.h"
#include <LASlib/inc/lasreader.hpp>
#include "../Tools/StringTool.h"
#include <fstream>
#ifdef _WIN32
#include <codecvt>
#include <locale>
#endif
#include <iostream>

#define LAS_IO_OBUFFER_SIZE 262144
U32 decompress_selective = LASZIP_DECOMPRESS_SELECTIVE_CHANNEL_RETURNS_XY;
using namespace pcc;

pcc::DataFormatLas::DataFormatLas(const std::string& filePath, FileFormat fileFormat) :
	DataFormat(filePath, fileFormat)
{
	lasreadopener_ = std::make_shared<LASreadOpener>();
	lasreadopener_->set_file_name(filePath_.c_str());
	lasreadopener_->set_decompress_selective(decompress_selective);
}

pcc::DataFormatLas::~DataFormatLas()
{
	lasreadopener_ = nullptr;
	std::cout << "DataFormatLas::~DataFormatLas" << std::endl;
}

bool pcc::DataFormatLas::OpenFile()
{
	lasreader_ = lasreadopener_->open();
	if (!lasreader_ || isOpen_)
	{
		return false;
	}
	pointIndex_ = 0;
	LASheader* header = &(lasreader_->header);
	//读取.las文件的版本号
	//unsigned char Vmajor = header->version_major;
	//unsigned char Vminor = header->version_minor;
	//获取地理坐标信息
	char* WKT = header->vlr_geo_ogc_wkt;
	epsgName_.clear();
	epsgCode_.clear();
	if (WKT)
	{
		StringTool::GetWKTProjCode(WKT, epsgName_, epsgCode_);
	}
	else
	{
		auto* vlrGeoKeys = header->vlr_geo_keys;
		if (vlrGeoKeys)
		{
			int numof_keys = vlrGeoKeys->number_of_keys;
			for (int i = 0; i < numof_keys; i++)
			{
				U16 id = (header->vlr_geo_key_entries + i)->key_id;
				U16 Location = (header->vlr_geo_key_entries + i)->tiff_tag_location;
				U16 count = (header->vlr_geo_key_entries + i)->count;
				U16 value_offset = (header->vlr_geo_key_entries + i)->value_offset;

				if (id == 3072)//EPSG
				{
					epsgCode_.append(std::to_string(value_offset));
				}
				else if (id == 3073)//EPSG Description
				{

					CHAR value_char[32];
					for (int j = 0; j < count; j++)
					{
						value_char[j] = header->vlr_geo_ascii_params[value_offset + j];
					}
					std::string content(value_char, count);
					epsgName_.append(content);

				}
			}
		}
	}
	hasColor_ = true;
	isOpen_ = true;
	return true;
}

bool pcc::DataFormatLas::CloseFile()
{
	if (lasreader_)
	{
		lasreader_->close();
		delete lasreader_;
	}
	isOpen_ = false;
	DataFormat::CloseFile();
	return true;
}

int pcc::DataFormatLas::ReadNextPoint()
{
	if (!isOpen_ || !lasreader_)
	{
		return -1;
	}
	pointInfo_.Clear();
	if (lasreader_->read_point())
	{
		pointInfo_.position_[0] = lasreader_->point.get_x();
		pointInfo_.position_[1] = lasreader_->point.get_y();
		pointInfo_.position_[2] = lasreader_->point.get_z();
		boundingBox_.Merge(pointInfo_.position_[0], pointInfo_.position_[1], pointInfo_.position_[2]);
		pointInfo_.intensity_ = lasreader_->point.get_intensity();
		pointInfo_.color_[0] = lasreader_->point.rgb[0];
		pointInfo_.color_[1] = lasreader_->point.rgb[1];
		pointInfo_.color_[2] = lasreader_->point.rgb[2];
		pointInfo_.color_[3] = lasreader_->point.rgb[3];
		pointInfo_.color_[3] = pointInfo_.color_[3] < 0.000001 ? 1.0f : pointInfo_.color_[3];
		pointInfo_.index_ = pointIndex_;
		++pointIndex_;
		return 1;
	}
	else
	{
		return -1;
	}
	
}

bool pcc::DataFormatLas::IsPointCloud()
{
	if (fileFormat_ == FileFormat::PLY)
	{
		//读取PLY头部数据
		std::ifstream f(filePath_);
		if (f.is_open())
		{
			std::string line;
			while (true)
			{
				std::istream& is = std::getline(f, line);
				if (!is)
				{
					f.close();
					return false;
				}
				if (line.find("element face") != std::string::npos)
				{
					f.close();
					return false;
				}
				//到最后也没有找到面，所以为点云文件
				if (line.find("end_header")!=std::string::npos)
				{
					f.close();
					return true;
				}
			}
			f.close();
		}
		else
		{
			return false;
		}
	}
	else
	{
		return true;
	}
}
