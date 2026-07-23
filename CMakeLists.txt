cmake_minimum_required(VERSION 3.16)

project(PacketBuilder VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt5 5.9 REQUIRED COMPONENTS Widgets)

add_executable(PacketBuilder WIN32
    main.cpp
    mainwindow.cpp
    mainwindow.h
    packetbuffer.cpp
    packetbuffer.h
)

target_link_libraries(PacketBuilder PRIVATE Qt5::Widgets)

include(CTest)
if(BUILD_TESTING)
    add_executable(PacketBufferTests
        tests/test_packetbuffer.cpp
        packetbuffer.cpp
        packetbuffer.h
    )
    target_include_directories(PacketBufferTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(PacketBufferTests PRIVATE Qt5::Core)
    add_test(NAME PacketBufferTests COMMAND PacketBufferTests)
endif()
