cmake_minimum_required(VERSION 3.11.0)
set(PROJECT_NAME PointCloudConvert)
PROJECT (${PROJECT_NAME})

option(CONVERT_FBX "Enable ouput of fbx" ON)
option(CONVERT_E57 "Enable input of e57" ON)
option(USE_GEOGRAM "Using Geogram to rebuild mesh" ON)
add_definitions(-DLUTOOL_EXPORTS_OPTION)
#CMAKE_BUILD_TYPE
set (CMAKE_BUILD_TYPE Debug CACHE STRING "build type(Debug,Release)")
if(CONVERT_E57)
	MESSAGE(STATUS "Reading EF7 Point Cloud Files")
	add_definitions(-DCONVERT_E57)
endif()

if(CONVERT_FBX)
	MESSAGE(STATUS "Export files using FBXSDK")
	add_definitions(-DCONVERT_FBX)
endif()

if(USE_GEOGRAM)
	MESSAGE(STATUS "Using Geogram to rebuild mesh")
	add_definitions(-DUSE_GEOGRAM)
endif()


if(CMAKE_BUILD_TYPE MATCHES Release)
set(CMAKE_PREFIX_PATH "D:/Soft/FMT_Rel;D:/Soft/LuToolRel;${CMAKE_PREFIX_PATH}")
add_definitions(-DAUTHORIZE)
else()
set(CMAKE_PREFIX_PATH "D:/Soft/FMTDebug;D:/Soft/LuToolDeb;${CMAKE_PREFIX_PATH}")
endif()
find_package(fmt REQUIRED)
find_package(LuTool REQUIRED)
# 输出打印资源目录，与HELLO_SOURCE_DIR 一样 
MESSAGE(STATUS "This is PROJECT_SOURCE_DIR " ${PROJECT_SOURCE_DIR})
# 输出打印 CMake 资源目录，与 PROJECT_SOURCE_DIR 一样 
MESSAGE(STATUS "This is PROJECT_BINARY_DIR " ${PROJECT_BINARY_DIR})
ADD_SUBDIRECTORY (Source)
ADD_SUBDIRECTORY (Sample)

