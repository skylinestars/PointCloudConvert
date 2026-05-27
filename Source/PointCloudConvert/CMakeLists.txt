cmake_minimum_required(VERSION 3.8)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set (TARGET_NAME PointCloudConvert)
project( ${TARGET_NAME} )
# File grouping
FILE( GLOB Conversion_files "Conversion/*.cpp" "Conversion/*.h")
FILE( GLOB DataFormat_files "DataFormat/*.cpp" "DataFormat/*.h")
FILE( GLOB Tools_files "Tools/*.cpp" "Tools/*.h")
FILE( GLOB CNVERT_FBX_files "Convert2FBX/*.cpp" "Convert2FBX/*.h")
FILE( GLOB TXT_files "CMakeOptions.cmake")
source_group( "Conversion" FILES ${Conversion_files}) 
source_group( "DataFormat" FILES ${DataFormat_files}) 
source_group( "Tools" FILES ${Tools_files}) 
source_group( "Convert2FBX" FILES ${CNVERT_FBX_files}) 

# Generate static library
add_library(${TARGET_NAME} STATIC 
			${Conversion_files} 
			${DataFormat_files} 
			${Tools_files}
			${CNVERT_FBX_files}
			${TXT_files}
		)

# Header file dependency
target_include_directories( ${TARGET_NAME} PUBLIC 
				${CMAKE_SOURCE_DIR}/Source
				${CMAKE_SOURCE_DIR}/Source/PointCloudConvert
				${CMAKE_SOURCE_DIR}/Source/ThirdParty
				)

# set output dir
set_target_properties( ${TARGET_NAME} PROPERTIES 
						RUNTIME_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_BINARY_DIR}/bin
						RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_CURRENT_BINARY_DIR}/bin)

#  Analyzing las/laz Point Cloud
target_link_libraries( ${TARGET_NAME} PUBLIC LASZipOBJ LASLibOBJ)

include(CMakeOptions.cmake)

#LuTool
#target_include_directories(${TARGET_NAME} PUBLIC ${LUTOOL_INCLUDE})
#if(CMAKE_BUILD_TYPE MATCHES Release)
#	target_link_libraries(${TARGET_NAME} PUBLIC ${LUTOOL_LIB_RELEASE})
#elseif(CMAKE_BUILD_TYPE MATCHES Debug)
#	target_link_libraries(${TARGET_NAME} PUBLIC ${LUTOOL_LIB_DEBUG})
#endif()
target_link_libraries(${TARGET_NAME} PUBLIC 
				fmt::fmt 
				LuTool::LuTool
				)
target_include_directories(${TARGET_NAME} PUBLIC ${LuTool_INCLUDE_DIRS})

#AmrtAuthorize

if(CMAKE_BUILD_TYPE MATCHES Release)
target_link_libraries(${TARGET_NAME} PUBLIC 
				${CMAKE_SOURCE_DIR}/Source/ThirdParty/AmrtAuthorize/offline_authorize.lib
				)
endif()

if(CONVERT_FBX)
	target_include_directories(${TARGET_NAME} PUBLIC ${FBX_INCLUDE})
	if(CMAKE_BUILD_TYPE MATCHES Release)
		target_link_libraries(${TARGET_NAME} PUBLIC ${FBX_LIB_RELEASE})
	elseif(CMAKE_BUILD_TYPE MATCHES Debug)
		target_link_libraries(${TARGET_NAME} PUBLIC ${FBX_LIB_DEBUG})
	endif()
endif()

if(USE_GEOGRAM)
	target_include_directories(${TARGET_NAME} PUBLIC ${GEOGRAM_INCLUDE})
	if(CMAKE_BUILD_TYPE MATCHES Release)
		target_link_libraries(${TARGET_NAME} PUBLIC ${GEOGRAM_LIB_RELEASE})
	elseif(CMAKE_BUILD_TYPE MATCHES Debug)
		target_link_libraries(${TARGET_NAME} PUBLIC ${GEOGRAM_LIB_DEBUG})
	endif()
endif()

if(CONVERT_E57)
	target_include_directories(${TARGET_NAME} PUBLIC ${E57_INCLUDE})
	if(CMAKE_BUILD_TYPE MATCHES Release)
		target_link_libraries(${TARGET_NAME} PUBLIC ${E57_LIB_RELEASE})
	elseif(CMAKE_BUILD_TYPE MATCHES Debug)
		target_link_libraries(${TARGET_NAME} PUBLIC ${E57_LIB_DEBUG})
	endif()
endif()

# Install all necessary files
if(CMAKE_BUILD_TYPE MATCHES Release)
	install(TARGETS ${TARGET_NAME} ARCHIVE DESTINATION lib/release)
	install(FILES ${LUTOOL_DLL_RELEASE} DESTINATION lib/release)
	if(CONVERT_FBX)
		install(FILES ${FBX_LIB_RELEASE} DESTINATION lib/release)
	endif()
	if(CONVERT_E57)
		install(FILES ${E57_LIB_RELEASE} DESTINATION lib/release)
	endif()
	if(USE_GEOGRAM)
		if(WIN32)
			install(FILES ${GEOGRAM_LIB_RELEASE} DESTINATION lib/release)
			install(FILES ${GEOGRAM_DLL_RELEASE} DESTINATION lib/release)
		elseif(UNIX)
			install(FILES ${GEOGRAM_LIB_RELEASE} DESTINATION lib/release RENAME libgeogram.so.1)
		endif()
	endif()
elseif(CMAKE_BUILD_TYPE MATCHES Debug)
	install(TARGETS ${TARGET_NAME} ARCHIVE DESTINATION lib/debug)
	install(FILES ${LUTOOL_DLL_DEBUG} DESTINATION lib/debug)
	if(CONVERT_FBX)
		install(FILES ${FBX_LIB_DEBUG} DESTINATION lib/debug)
		install(FILES ${FBX_DLL_DEBUG} DESTINATION bin/debug)
	endif()
	if(CONVERT_E57)
		install(FILES ${E57_LIB_DEBUG} DESTINATION lib/debug)
	endif()
	if(USE_GEOGRAM)
		if(WIN32)
			install(FILES ${GEOGRAM_DLL_DEBUG} DESTINATION lib/debug)
			install(FILES ${GEOGRAM_LIB_DEBUG} DESTINATION lib/debug)
		elseif(UNIX)
			install(FILES ${GEOGRAM_LIB_DEBUG} DESTINATION lib/debug RENAME libgeogram.so.1)
		endif()
	endif()
endif()
install(FILES ${CMAKE_SOURCE_DIR}/Source/PointCloudConvert/Conversion/PointCloudConvert.h DESTINATION include/PointCloudConvert/Conversion)
install(FILES ${CMAKE_SOURCE_DIR}/Source/PointCloudConvert/Conversion/PointCloudManager.h DESTINATION include/PointCloudConvert/Conversion)
install(FILES ${CMAKE_SOURCE_DIR}/Source/PointCloudConvert/Conversion/DataStructure.h DESTINATION include/PointCloudConvert/Conversion)


