#ifndef OPENGLMAINWINDOW_H
#define OPENGLMAINWINDOW_H

#include <QObject>
#include <QOpenGLWidget>
#include <QOpenGLContext>
#include <QOpenGLFunctions_ES2>
#include "yuv2rgbconverter.h"
#include "log.h"
#include "cameracenter.h"
#include "util.h"
#include <QMutex>
#include "statusmanager.h"

extern QMutex g_mutexForCamera;

class OpenglMainWindow:public QOpenGLWidget,protected QOpenGLFunctions_ES2
{
    Q_OBJECT
public:
    OpenglMainWindow(QWidget *parent = nullptr) : QOpenGLWidget(parent) {
         m_converter = new YUV2RGBConverter();
    }

    ~OpenglMainWindow() {
        if (m_converter != nullptr) {
            log_d("fastrvc---delete m_converter start.\n");
            delete m_converter;
            m_converter = nullptr;
            log_d("fastrvc---delete m_converter end.\n");
        }
    }

    YUV2RGBConverter *m_converter = nullptr;
    bool mIsShow=false;

    void setOpenglWindowVisible(bool isShow) {
        mIsShow = isShow;
    }
protected:
    void initializeGL() override {
        //窗口第一次显示时（例如，通过调用show()方法），Qt的事件处理系统会触发一系列事件，最终导致initializeGL()方法被调用

        log_d("fastrvc---initializeGL start.\n");
        m_converter->initializeOpenGL();
        log_d("fastrvc---initializeGL end.\n");
    }
    void paintGL() override {
        if (mIsShow && StatusManager::instance().getBackcar() == 1 && StatusManager::instance().mCameraPlugStatus == 1) {
            log_d("fastrvc---opengl paint lock.\n");
            g_mutexForCamera.lock();

            m_converter->convertNV21ToRGBA((unsigned char*)CameraCenter::instance().mV4l2_buf_unit_preview->start,
                                       1920,1080,2560,1440, nullptr);

            g_mutexForCamera.unlock();
            log_d("fastrvc---opengl paint unlock.\n");
        }else {
            log_d("fastrvc---glclear start.\n");
            glClear(GL_COLOR_BUFFER_BIT);
            log_d("fastrvc---glclear end.\n");
        }
    }
    void resizeGL(int width, int height) override {
        log_d("fastrvc---resizeGL.\n");
        glViewport(0, 0, CameraCenter::lcd_width, CameraCenter::lcd_height);
    }

    void showEvent(QShowEvent* event) override {
        log_d("fastrvc---showEvent.\n");
        QOpenGLWidget::showEvent(event); // 调用基类实现
    }

    void hideEvent(QHideEvent* event) override {
        log_d("fastrvc---QOpenGLWidget::hideEvent.\n");
        QOpenGLWidget::hideEvent(event); // 调用基类实现
    }
};

#endif // OPENGLMAINWINDOW_H
