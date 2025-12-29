#ifndef WINDOWCENTER_H
#define WINDOWCENTER_H

#include <QObject>
#include <QApplication>
#include "mainwindow.h"
#include "openglmainwindow.h"
#include "camerathread.h"
#include "cameracenter.h"
#include <QMutex>

class WindowCenter:public QObject
{
    Q_OBJECT
public:
    WindowCenter();
    ~WindowCenter();

    QMutex mMutex;

    const int lcd_width = 2560;//实际显示屏幕的大小
    const int lcd_height = 1440;

    static WindowCenter& instance();

    int init(int argc, char *argv[]);
    QApplication* getApp();
    MainWindow* getWindow();

    QApplication *pApp;
    MainWindow *pMainWindow;
    qint64 mPid;

    CameraThread *pCameraThread;

    void notifyRvcShow();
    void notifyRvcHide();
    int showAndroidUI(int isShow);
    void exitApp();

public slots:
    void onCameraDataUpdate();//处理图像刷新

    int onShowWindow(int isShow);//处理显示隐藏
    int onDestroyApp(int status);//处理直接退出
};

#endif // WINDOWCENTER_H
