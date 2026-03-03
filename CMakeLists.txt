cmake_minimum_required(VERSION 3.16)

project(GeigerMonitor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets SerialPort Charts)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets SerialPort Charts)

add_executable(GeigerMonitor
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/AnalogGauge.cpp
    src/AnalogGauge.h
)

target_link_libraries(GeigerMonitor PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::SerialPort
    Qt${QT_VERSION_MAJOR}::Charts
)

if(WIN32)
    # Put DLLs next to the exe in build tree (useful for windeployqt)
    set_target_properties(GeigerMonitor PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
endif()

