#include "checkwestonthread.h"
#include <QFile>
#include <QProcessEnvironment>
#include "log.h"

extern QWaitCondition condition;
extern QMutex g_mutexForWeston;

CheckWestonThread::CheckWestonThread() {

}

bool CheckWestonThread::isWestonRunning()
{
    QString socketPath = QString("/run/user/0/wayland-0");

    return QFile::exists(socketPath);
}

void CheckWestonThread::run() {
    while (1) {
        bool ret = isWestonRunning();
        if (ret) {
            log_d("fastrvc---checkWestonEnvironment=true.\n");
            //weston可用，唤醒等待主线程
            g_mutexForWeston.lock();
            condition.wakeAll();
            g_mutexForWeston.unlock();
			
            return;
        }

        QThread::usleep(500);//0.5秒测一次
    }
}
