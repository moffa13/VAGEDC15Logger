cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(VAGEDC15Logger VAGEDC15Logger.cpp ../app_common/Transport/FTDITransport.cpp)

if(WIN32)
	#target_sources(VAGEDC15Logger PRIVATE resource.rc)
	target_include_directories(VAGEDC15Logger PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../Third-Party/include/win32 ../app_common/)
	target_link_libraries(VAGEDC15Logger PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../Third-Party/lib/win32/ftd2xx.lib)
	target_sources(VAGEDC15Logger PRIVATE ../app_common/console_input_win.cpp)
else()
	find_package(PkgConfig REQUIRED)
	pkg_check_modules(LIBUSB REQUIRED libusb-1.0)
	target_sources(VAGEDC15Logger PRIVATE Transport/linux/usb.cpp console_input_posix.cpp)
   	target_link_libraries(VAGEDC15Logger PRIVATE dl pthread)
	target_include_directories(VAGEDC15Logger SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../Third-Party/include/linux ${LIBUSB_INCLUDE_DIRS})
	target_link_libraries(VAGEDC15Logger PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../Third-Party/lib/linux/libftd2xx.a ${LIBUSB_LIBRARIES})
endif()

target_include_directories(VAGEDC15Logger PRIVATE .)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ../app_common/message_numbers.txt)
file(READ ../app_common/message_numbers.txt CONTENT)
file(WRITE ../app_common/message_numbers.h "inline constexpr char MESSAGE_NUMBERS_TXT_DATA[] = R\"RAW(${CONTENT})RAW\";\n")


target_link_libraries(VAGEDC15Logger PRIVATE vagedc15loggercore vagedc15core)





