cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(VAGEDC15Logger VAGEDC15Logger.cpp Transport/FTDITransport.cpp)

if(WIN32)
	target_sources(VAGEDC15Logger PRIVATE resource.rc)
	target_include_directories(VAGEDC15Logger PUBLIC ${CMAKE_SOURCE_DIR}/Third-Party/include/win32)
	target_link_libraries(VAGEDC15Logger PUBLIC ${CMAKE_SOURCE_DIR}/Third-Party/lib/win32/ftd2xx.lib)
else()
	target_link_libraries(VAGEDC15Logger PRIVATE dl pthread)
	target_include_directories(VAGEDC15Logger PUBLIC ${CMAKE_SOURCE_DIR}/Third-Party/include/linux)
	target_link_libraries(VAGEDC15Logger PUBLIC ${CMAKE_SOURCE_DIR}/Third-Party/lib/linux/libftd2xx.a)
endif()


target_link_libraries(VAGEDC15Logger PRIVATE vagedc15loggercore)





