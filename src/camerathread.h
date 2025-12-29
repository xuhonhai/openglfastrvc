#ifndef CAMERATHREAD_H
#define CAMERATHREAD_H

#include <QThread>
#include <QMutex>

class CameraThread : public QThread
{
    Q_OBJECT
public:
    CameraThread();

    bool mExitFlag=false;
protected:
    void run();
signals:
    void  updateCameraUI();

    //void showMainWindow(bool isShow);
};

#endif // CAMERATHREAD_H
