QT += widgets

CONFIG += c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = PacketBuilder

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    packetbuffer.cpp

HEADERS += \
    mainwindow.h \
    packetbuffer.h
