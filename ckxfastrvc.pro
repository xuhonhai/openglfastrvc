QT       += core gui multimedia multimediawidgets opengl

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH +=  $$PWD/oe-workdir/recipe-sysroot/usr/include \
                $$PWD/oe-workdir/recipe-sysroot/usr/include/glib-2.0 \
                $$PWD/oe-workdir/recipe-sysroot/usr/include/gstreamer-1.0 \
                $$PWD/oe-workdir/recipe-sysroot/usr/include/gstreamer-1.0/include \
                $$PWD/oe-workdir/recipe-sysroot/usr/lib/glib-2.0/include

SOURCES += \
    src/cameracenter.cpp \
    src/camerathread.cpp \
    src/checkwestonthread.cpp \
    src/colorchanger.c \
    src/cpuinfos.cpp \
    src/main.cpp \
    src/mainwindow.cpp \
    src/mcuservice.cpp \
    src/log.cpp \
    src/statusmanager.cpp \
    src/util.cpp \
    src/v4l2driver.c \
    src/windowcenter.cpp \
    src/writemylog.cpp \
    src/yuv2rgbconverter.cpp

HEADERS += \
    src/cameracenter.h \
    src/camerathread.h \
    src/checkwestonthread.h \
    src/colorchanger.h \
    src/cpuinfos.h \
    src/mainwindow.h \
    src/mcuservice.h \
    src/log.h \
    src/openglmainwindow.h \
    src/statusmanager.h \
    src/util.h \
    src/v4l2driver.h \
    src/windowcenter.h \
    src/writemylog.h \
    src/yuv2rgbconverter.h

FORMS += \
    mainwindow.ui

MOC_DIR = $$PWD/out
OBJECTS_DIR = $$PWD/out
RCC_DIR = $$PWD/out
DESTDIR = $$PWD/out/bin    

CONFIG += lrelease
CONFIG += embed_translations

LIBS += -L$$PWD/libs/ -lmcuclient -lprotobuf -lprotobuf-lite -lhwm-client

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

unix:!macx: LIBS += -L$$PWD/./ -lcamv4l2adapter
unix:!macx: LIBS += -L$$PWD/./ -lcamv4l2yuv2rgb
unix:!macx: LIBS += -L$$PWD/./ -lcamsensor
unix:!macx: LIBS += -L$$PWD/./ -lcamcommon
unix:!macx: LIBS += -L$$PWD/./ -lmemion
unix:!macx: LIBS += -L$$PWD/./ -lwatermark
# unix:!macx: LIBS += -L$$PWD/./ -lcam-ini-parser
unix:!macx: LIBS += -L$$PWD/./ -ljpeg_hw_sprd
unix:!macx: LIBS += -L$$PWD/./ -lgstreamer-1.0
unix:!macx: LIBS += -L$$PWD/./ -lglib-2.0
unix:!macx: LIBS += -L$$PWD/./ -lgobject-2.0
unix:!macx: LIBS += -L$$PWD/./ -lgio-2.0
unix:!macx: LIBS += -L$$PWD/./ -lgstapp-1.0

INCLUDEPATH += $$PWD/.
DEPENDPATH += $$PWD/.

RESOURCES += \
    res.qrc
