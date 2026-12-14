QT += widgets testlib
CONFIG += c++17 console testcase
CONFIG -= app_bundle
TEMPLATE = app
TARGET = tst_eventfilter
INCLUDEPATH += ..
SOURCES += tst_eventfilter.cpp ../mainwindow.cpp ../digitfilter.cpp ../hotkeyfilter.cpp
HEADERS += ../mainwindow.h ../digitfilter.h ../hotkeyfilter.h
