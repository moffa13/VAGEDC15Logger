cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(vagedc15loggercore STATIC
	VAGEDC15Logger/Clock.cpp
	VAGEDC15Logger/Diagnostics.cpp
	VAGEDC15Logger/MeasurementCatalog.cpp
	VAGEDC15Logger/Utilities.cpp
	VAGEDC15Logger/EDC15/EDC15File.cpp
	VAGEDC15Logger/Logging/CSVLogger.cpp
	VAGEDC15Logger/Logging/Logger.cpp
	VAGEDC15Logger/Protocol/ECUSession.cpp
	VAGEDC15Logger/Protocol/IKWP.cpp
	VAGEDC15Logger/Protocol/Utilities.cpp
	VAGEDC15Logger/Protocol/KWP1281/KWP1281.cpp
	VAGEDC15Logger/Protocol/KWP1281/KWP1281ACKBlock.cpp
	VAGEDC15Logger/Protocol/KWP1281/KWP1281Block.cpp
	VAGEDC15Logger/Protocol/KWP2000/CustomKWP2000.cpp
	VAGEDC15Logger/Protocol/KWP2000/KWP2000.cpp
	VAGEDC15Logger/Protocol/KWP2000/KWP2000Message.cpp
	VAGEDC15Logger/Transport/FTDITransport.cpp
)

target_include_directories(vagedc15loggercore PUBLIC VAGEDC15Logger/)
target_include_directories(vagedc15loggercore PUBLIC VAGEDC15Logger/Third-Party/include)
target_link_libraries(vagedc15loggercore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/VAGEDC15Logger/Third-Party/lib/ftd2xx.lib)

add_executable(VAGEDC15Logger VAGEDC15Logger/VAGEDC15Logger.cpp)
target_link_libraries(VAGEDC15Logger PRIVATE vagedc15loggercore)
