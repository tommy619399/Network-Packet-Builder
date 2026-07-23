QT += core
QT -= gui

CONFIG += console c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = PacketBufferTests

INCLUDEPATH += ..

SOURCES += \
    test_packetbuffer.cpp \
    ../packetbuffer.cpp

HEADERS += \
    ../packetbuffer.h
