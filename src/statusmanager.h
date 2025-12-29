#ifndef STATUSMANAGER_H
#define STATUSMANAGER_H

#include <QObject>

class StatusManager:public QObject
{
    Q_OBJECT
public:
    StatusManager();
    ~StatusManager();

    static StatusManager& instance();

    void setBackcar(int onoff);
    void setSysAvmStatus(int status);
    void setCameraPlugStatus(int status);

    int getBackcar();
    int getSysAvmStatus();
    int getCameraPlugStatus();

    int mIsBackcar=0;//倒车状态 0 未倒车 1 倒车
    int mSysAvmStatus=0;//系统avm倒车状态 0 未启动 1 已启动
    int mCameraPlugStatus=1;//倒车摄像头状态 0 未插入 1 已插入
};

#endif // STATUSMANAGER_H
