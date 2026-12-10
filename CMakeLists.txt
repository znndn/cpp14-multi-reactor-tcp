cmake_minimum_required(VERSION 3.22)
project(cpp14-tcp-qt-client LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.12.1 EXACT REQUIRED COMPONENTS Core Widgets Network)

qt_add_executable(cpp14-tcp-qt-client WIN32
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/HexCodec.h
    src/HexCodec.cpp
    src/ProtocolCodec.h
    src/ProtocolCodec.cpp
    src/TcpSession.h
    src/TcpSession.cpp
    src/BenchmarkWorker.h
    src/BenchmarkWorker.cpp
    src/BenchmarkManager.cpp
)

target_compile_options(cpp14-tcp-qt-client PRIVATE -Wall -Wextra)
target_include_directories(cpp14-tcp-qt-client PRIVATE src)
target_link_libraries(cpp14-tcp-qt-client PRIVATE Qt6::Core Qt6::Widgets Qt6::Network)
