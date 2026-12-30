cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(THIRD_PARTY "${CMAKE_CURRENT_SOURCE_DIR}/../Third-Party")

add_executable(VAGEDC15Logger
    VAGEDC15Logger.cpp
    ${PROJECT_SOURCE_DIR}/common/Transport/FTDITransport.cpp
    version.h
)

target_include_directories(
    VAGEDC15Logger
    PRIVATE 
    .
    ${PROJECT_SOURCE_DIR}/common 
)

if(WIN32)
    # target_sources(VAGEDC15Logger PRIVATE resource.rc)
    target_sources(
        VAGEDC15Logger
        PRIVATE
            ${PROJECT_SOURCE_DIR}/common/console_input_win.cpp
            VAGEDC15Logger.rc
    )

    target_include_directories(
        VAGEDC15Logger
        PRIVATE "${THIRD_PARTY}/include/win32"
    )

    target_link_libraries(
        VAGEDC15Logger
        PRIVATE "${THIRD_PARTY}/lib/win32/ftd2xx.lib"
    )
else()
    # Common POSIX part (Linux + macOS)
    find_package(PkgConfig REQUIRED)
    find_package(Threads REQUIRED)

    pkg_check_modules(
        LIBUSB
        REQUIRED
        IMPORTED_TARGET
        libusb-1.0
    )

    target_sources(
        VAGEDC15Logger
        PRIVATE
            ${PROJECT_SOURCE_DIR}/common/Transport/linux/usb.cpp
            ${PROJECT_SOURCE_DIR}/common/console_input_posix.cpp
    )

    # D2XX headers are the same on Linux and macOS
    target_include_directories(
        VAGEDC15Logger
        SYSTEM PRIVATE "${THIRD_PARTY}/include/linux"
    )

    target_link_libraries(
        VAGEDC15Logger
        PRIVATE
            PkgConfig::LIBUSB
            Threads::Threads
            ${CMAKE_DL_LIBS}
    )

    if(APPLE)
        # macOS build of D2XX needs CoreFoundation and IOKit
        target_link_libraries(
            VAGEDC15Logger
            PRIVATE
                "${THIRD_PARTY}/lib/macos/libftd2xx.a"
                "-framework CoreFoundation"
                "-framework IOKit"
		"-framework Security"
        )
    else()
        target_link_libraries(
            VAGEDC15Logger
            PRIVATE "${THIRD_PARTY}/lib/linux/libftd2xx.a"
        )
    endif()
endif()

# Embed message_numbers.txt as a header, regenerated when the file changes
set_property(
    DIRECTORY
    APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/common/message_numbers.txt
)
file(READ ${PROJECT_SOURCE_DIR}/common/message_numbers.txt CONTENT)
file(
    WRITE ${PROJECT_SOURCE_DIR}/common/message_numbers.h
    "inline constexpr char MESSAGE_NUMBERS_TXT_DATA[] = R\"RAW(${CONTENT})RAW\";\n"
)

target_link_libraries(
    VAGEDC15Logger
    PRIVATE
        vagedc15loggercore
        vagedc15core
)
