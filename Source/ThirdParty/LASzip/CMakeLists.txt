set (TARGET_NAME LASZipOBJ)

FILE( GLOB LASZIP_SOURCE *.c *.cpp *.h *.hpp)

 
add_library(${TARGET_NAME} OBJECT ${LASZIP_SOURCE})


target_include_directories( ${TARGET_NAME} PUBLIC 
				${CMAKE_SOURCE_DIR}/Source/ThirdParty/LASlib/inc
				${CMAKE_SOURCE_DIR}/Source/ThirdParty/LASzip)
				
