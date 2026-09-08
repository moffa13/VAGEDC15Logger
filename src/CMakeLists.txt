cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(vagedc15loggercore STATIC
	Core/Clock.cpp
	Core/CommandInterpreter.cpp
	Core/Config.cpp
	Core/MeasurementSelection.cpp
	Core/Utilities.cpp
	EDC15/ECUReadRam.cpp
	EDC15/DTC.cpp
	EDC15/DummyECU.cpp
	EDC15/EDC15File.cpp
	EDC15/ECUMessageMapping.cpp
	EDC15/MeasurementCatalog.cpp
	Logging/CSVLogger.cpp
	Logging/Logger.cpp
	Protocol/Diagnostics.cpp
	Protocol/ECUSession.cpp
	Protocol/IKWP.cpp
	Protocol/Utilities.cpp
	Protocol/KWP1281/Protocol.cpp
	Protocol/KWP1281/Block.cpp
	Protocol/KWP1281/Response.cpp
	Protocol/KWP2000/CustomProtocol.cpp
	Protocol/KWP2000/Protocol.cpp
	Protocol/KWP2000/Message.cpp
)

target_include_directories(vagedc15loggercore PUBLIC ./)
if(WIN32)
	target_link_libraries(vagedc15loggercore PRIVATE winmm)
endif()
