QT += widgets testlib network
CONFIG += c++17 testcase console
TARGET = ui-components-tests
INCLUDEPATH += ../../src
include(../../src/ui/components/components.pri)
SOURCES += main.cpp
HEADERS += ../../src/ui/pages/explore/musicitem.h \
           ../../src/ui/pages/explore/musicitemwidget.h \
           ../../src/ui/pages/download/bilibili/biliresultitem.h \
           ../../src/ui/pages/download/bilibili/biliresultlist.h
SOURCES += ../../src/ui/pages/explore/musicitem.cpp \
           ../../src/ui/pages/explore/musicitemwidget.cpp \
           ../../src/ui/pages/download/bilibili/biliresultitem.cpp \
           ../../src/ui/pages/download/bilibili/biliresultlist.cpp
