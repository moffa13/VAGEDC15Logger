cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES CXX)

enable_testing()

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


add_compile_options(
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)



add_subdirectory(src)
add_subdirectory(app)

include(CTest)
if(BUILD_TESTING)
	add_subdirectory(tests)
endif()
