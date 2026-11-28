cmake_minimum_required(VERSION 3.22)
project(cpp14-tcp-qt-client LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.12.1 EXACT REQUIRED COMPONENTS Core Widgets Network)

qt_add_executable(cpp14-tcp-qt-client WIN32
    src/main.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/utils/HexCodec.h
    src/utils/HexCodec.cpp
    src/protocol/ProtocolCodec.h
    src/protocol/ProtocolCodec.cpp
    src/network/TcpSession.h
    src/network/TcpSession.cpp
    src/benchmark/BenchmarkWorker.h
    src/benchmark/BenchmarkWorker.cpp
)

target_compile_options(cpp14-tcp-qt-client PRIVATE -Wall -Wextra)
target_include_directories(cpp14-tcp-qt-client PRIVATE src)
target_link_libraries(cpp14-tcp-qt-client PRIVATE Qt6::Core Qt6::Widgets Qt6::Network)
