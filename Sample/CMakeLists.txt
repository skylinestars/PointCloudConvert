# Define target name
set (TARGET_NAME Sample)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
project( ${TARGET_NAME} )

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

ADD_EXECUTABLE(${TARGET_NAME} Main.cpp)

target_include_directories( ${TARGET_NAME} PUBLIC 
				${CMAKE_SOURCE_DIR}/Source
				"C:/Program Files/PointCloudConvert/include")

target_link_libraries( ${TARGET_NAME} PUBLIC PointCloudConvert)


if(CMAKE_BUILD_TYPE MATCHES Release)
	if(WIN32)
		file(COPY "C:/Program Files (x86)/Geogram/bin/release/geogram.dll" DESTINATION ${CMAKE_BINARY_DIR}/bin/release)
		file(COPY "C:/Program Files (x86)/Geogram/bin/release/geogram_num_3rdparty.dll" DESTINATION ${CMAKE_BINARY_DIR}/bin/release)
	elseif(UNIX)
		file(COPY "/home/wanglu/Soft/geogram/lib/libgeogram.so" DESTINATION ${CMAKE_BINARY_DIR}/bin)
		file(COPY "/home/wanglu/Soft/geogram/lib/libgeogram_num_3rdparty.so" DESTINATION ${CMAKE_BINARY_DIR}/bin)
	endif()
elseif(CMAKE_BUILD_TYPE MATCHES Debug)
if(WIN32)
file(COPY "C:/Program Files/PointCloudConvert/lib/debug/geogram.dll" DESTINATION ${CMAKE_BINARY_DIR}/bin/debug)
file(COPY "C:/Program Files/PointCloudConvert/lib/debug/geogram_num_3rdparty.dll" DESTINATION ${CMAKE_BINARY_DIR}/bin/debug)
elseif(UNIX)
endif()
endif()
