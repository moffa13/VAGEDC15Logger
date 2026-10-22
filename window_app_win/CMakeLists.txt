cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(
    VAGEDC15LoggerWindow WIN32 
    VAGEDC15Logger.cpp 
    ../app_common/Transport/FTDITransport.cpp 
    ../app_common/console_input_win.cpp 
    GUI/WindowBase.cpp 
    GUI/MainWindow.cpp 
    Utilities.cpp
    app.manifest
)

target_compile_definitions(VAGEDC15LoggerWindow PRIVATE
    UNICODE
    _UNICODE
)


target_include_directories(VAGEDC15LoggerWindow PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../Third-Party/include/win32 ../app_common/)
target_link_libraries(VAGEDC15LoggerWindow PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../Third-Party/lib/win32/ftd2xx.lib)


target_include_directories(VAGEDC15LoggerWindow PRIVATE .)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ../app_common/message_numbers.txt)
file(READ ../app_common/message_numbers.txt CONTENT)
file(WRITE ../app_common/message_numbers.h "inline constexpr char MESSAGE_NUMBERS_TXT_DATA[] = R\"RAW(${CONTENT})RAW\";\n")


target_link_libraries(VAGEDC15LoggerWindow PRIVATE vagedc15loggercore vagedc15core)

