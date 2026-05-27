set (TARGET_NAME LASLibOBJ)

FILE( GLOB LASLIB_SOURCE src/*.cpp inc/*.hpp)

if (!MSVC)
	add_compile_options(-O3 -Wall -Wno-strict-aliasing)
	add_compile_options(-Wno-deprecated -Wno-write-strings -Wno-unused-result -std=c++11)
else()
	add_definitions(-D_CRT_SECURE_NO_WARNINGS)
endif()
add_definitions(-DNDEBUG -DUNORDERED -DHAVE_UNORDERED_MAP)

add_library(${TARGET_NAME} OBJECT ${LASLIB_SOURCE})

target_include_directories(${TARGET_NAME} PUBLIC 
				${CMAKE_SOURCE_DIR}/Source/ThirdParty/LASlib/inc
				${CMAKE_SOURCE_DIR}/Source/ThirdParty/LASzip)