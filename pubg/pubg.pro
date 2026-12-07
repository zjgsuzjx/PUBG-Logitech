QT       += core gui
QT       += network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11
DEFINES += NOMINMAX

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    appfiles.cpp \
    componentlabels.cpp \
    bloodrecognize.cpp \
    cvutils.cpp \
    dxgicapture.cpp \
    globalconfig.cpp \
    globalstatic.cpp \
    loginet.cpp \
    logitech_driver.cpp \
    macroconfigview.cpp \
    main.cpp \
    mainwindow.cpp \
    recognizeobject.cpp \
    recognizer.cpp \
    recognizeview.cpp \
    testview.cpp \
    utils.cpp \
    weaponconfig.cpp \
    weaponconfigview.cpp

HEADERS += \
    appfiles.h \
    componentlabels.h \
    bloodrecognize.h \
    cvutils.h \
    dxgicapture.h \
    globalconfig.h \
    globalstatic.h \
    loginet.h \
    logitech_driver.h \
    macroconfigview.h \
    mainwindow.h \
    recognizeobject.h \
    recognizer.h \
    recognizeview.h \
    testview.h \
    utils.h \
    weaponconfig.h \
    weaponconfigview.h

FORMS += \
    macroconfigview.ui \
    recognizeview.ui \
    testview.ui \
    weaponconfigview.ui

CONFIG += lrelease
CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# OPENCV_DIR points to the OpenCV SDK build directory for MSVC x64.
isEmpty(OPENCV_DIR): OPENCV_DIR = $$(OPENCV_DIR)
isEmpty(OPENCV_VERSION): OPENCV_VERSION = 451
win32-msvc*: !isEmpty(OPENCV_DIR) {
    INCLUDEPATH += "$$OPENCV_DIR/include"
    CONFIG(debug, debug|release): OPENCV_SUFFIX = d
    LIBS += "$$OPENCV_DIR/x64/vc15/lib/opencv_world$${OPENCV_VERSION}$${OPENCV_SUFFIX}.lib"
}
LIBS += user32.lib gdi32.lib dxgi.lib d3d11.lib dxguid.lib

RC_ICONS = pubg.ico

DISTFILES +=

RESOURCES += \
    pubg.qrc

win32-msvc*: {
    QMAKE_CFLAGS *= /utf-8
    QMAKE_CXXFLAGS *= /utf-8
}
