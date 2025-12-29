#include "camerathread.h"
#include "log.h"
#include "cameracenter.h"
#include "windowcenter.h"
#include "util.h"
#include "statusmanager.h"


//不倒车状态 5%
//采集摄像头数据 2%
//采集摄像头数据+yuv转rgb 20% cpu占用率
//采集摄像头数据+yuv转rgb+getpixmal 25-28 cpu占用率

extern bool g_enableGetPixmap;//是否取pixmap数据
extern bool g_enableDraw;//是否draw
extern int g_threadSleepTime;

extern QMutex g_mutexForCamera;
//负责不停的收集摄像头数据，并通知更新ui
CameraThread::CameraThread() {
}

void CameraThread::run() {
    static bool isShow = false;
    //循环读取摄像头数据，通知刷新Ui
    while (!mExitFlag) {
        if (StatusManager::instance().getBackcar()) {//如果检测到倒车，才需要去采集摄像头数据并且显示

            //log_d("fastrvc---thread lock.\n");
            g_mutexForCamera.lock();
            int ret = CameraCenter::instance().catchCameraData();
            g_mutexForCamera.unlock();
            //log_d("fastrvc---thread unlock.\n");

            //log_d("fastrvc---catchCameraData ret=%d\n.", ret);
            if (ret >= 0) {
                emit updateCameraUI();
            }
        }

        if (g_threadSleepTime > 0) {
            QThread::usleep(g_threadSleepTime);
        }
    }

    log_d("fastrvc---camera thread exit.\n.");
}
