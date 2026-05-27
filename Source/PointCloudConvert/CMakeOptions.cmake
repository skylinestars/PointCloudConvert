#windows
if(WIN32)
	#LuTool
	set(LUTOOL_LIB_RELEASE "D:/Soft/LuTool/lib/release/LuTool.lib")
	set(LUTOOL_LIB_DEBUG "D:/Soft/LuTool/lib/debug/LuTool.lib")
	set(LUTOOL_DLL_RELEASE "D:/Soft/LuTool/bin/release/LuTool.dll")
	set(LUTOOL_DLL_DEBUG "D:/Soft/LuTool/bin/debug/LuTool.dll")
	set(LUTOOL_INCLUDE "D:/Soft/LuTool/include")
	# FBX
	set(FBX_LIB_RELEASE 
		"D:/Data/fbxsdk/lib/vs2017/x64/release/libfbxsdk-md.lib"
		"D:/Data/fbxsdk/lib/vs2017/x64/release/libxml2-md.lib" 
		"D:/Data/fbxsdk/lib/vs2017/x64/release/zlib-md.lib")
	set(FBX_LIB_DEBUG 
		"D:/Data/fbxsdk/lib/vs2017/x64/debug/libfbxsdk-md.lib"
		"D:/Data/fbxsdk/lib/vs2017/x64/debug/libxml2-md.lib" 
		"D:/Data/fbxsdk/lib/vs2017/x64/debug/zlib-md.lib")
	set(FBX_INCLUDE 
		"D:/Data/fbxsdk/include")
	# GEOGRAM
	set(GEOGRAM_LIB_RELEASE 
		"C:/Program Files (x86)/Geogram/lib/release/geogram.lib")
	set(GEOGRAM_LIB_DEBUG 
		"C:/Program Files (x86)/Geogram/lib/debug/geogram.lib")
	set(GEOGRAM_DLL_RELEASE
		"C:/Program Files (x86)/Geogram/bin/release/geogram.dll"
		"C:/Program Files (x86)/Geogram/bin/release/geogram_num_3rdparty.dll")
	set(GEOGRAM_DLL_DEBUG
		"C:/Program Files (x86)/Geogram/bin/debug/geogram.dll"
		"C:/Program Files (x86)/Geogram/bin/debug/geogram_num_3rdparty.dll")
	set(GEOGRAM_INCLUDE
		"C:/Program Files (x86)/Geogram/include/geogram1")
	# E57
	set(E57_LIB_RELEASE 
		"C:/Program Files/E57Format-3.1-AMD64_64-vc1939/lib/release/E57Format.lib" 
		"C:/Program Files/xerces-c/lib/release/xerces-c_3.lib")
	set(E57_LIB_DEBUG 
		"C:/Program Files/E57Format-3.1-AMD64_64-vc1939/lib/debug/E57Format.lib" 
		"C:/Program Files/xerces-c/lib/debug/xerces-c_3.lib")
	SET(E57_INCLUDE "C:/Program Files/E57Format-3.1-AMD64_64-vc1939/include")
#LINUX
elseif(UNIX)
	#FBX
	set(FBX_LIB_RELEASE 
		"/home/wanglu/Soft/fbxsdk/lib/release/libfbxsdk.so")		 
	set(FBX_LIB_DEBUG 
		"/home/wanglu/Soft/fbxsdk/lib/debug/libfbxsdk.so") 
	set(FBX_INCLUDE 
		"/home/wanglu/Soft/fbxsdk/include")
	#GEOGRAM
	set(GEOGRAM_LIB_RELEASE 
		"/home/wanglu/Soft/geogram/lib/libgeogram.so.1.9.0")
	set(GEOGRAM_LIB_DEBUG 
		"/home/wanglu/Soft/geogram_debug/lib/libgeogram.so.1.9.0")
	set(GEOGRAM_INCLUDE
		"/home/wanglu/Soft/geogram/include/geogram1")
	#E57
	set(E57_LIB_RELEASE 
		"/home/wanglu/Soft/E57Format/lib/libE57Format.so" 
		"/home/wanglu/Soft/xerces-c/lib/libxerces-c-3.2.so")
	set(E57_LIB_DEBUG 
		"/home/wanglu/Soft/E57Format_debug/lib/libE57Format-d.so"
		"/home/wanglu/Soft/xerces-c_debug/lib/libxerces-c-3.2.so")
	SET(E57_INCLUDE "/home/wanglu/Soft/E57Format/include")
endif()