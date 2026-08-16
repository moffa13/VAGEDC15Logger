cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(VAGEDC15Logger VAGEDC15Logger.cpp resource.rc ${CMAKE_SOURCE_DIR}/src/Transport/FTDITransport.cpp)
target_link_libraries(VAGEDC15Logger PRIVATE vagedc15loggercore)
target_include_directories(VAGEDC15Logger PUBLIC ${CMAKE_SOURCE_DIR}/Third-Party/include)
target_link_libraries(VAGEDC15Logger PUBLIC ${CMAKE_SOURCE_DIR}/Third-Party/lib/ftd2xx.lib)



