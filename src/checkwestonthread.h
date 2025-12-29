#ifndef CHECKWESTONTHREAD_H
#define CHECKWESTONTHREAD_H

#include <QThread>
#include <QWaitCondition>
#include <QMutex>

class CheckWestonThread : public QThread
{
    Q_OBJECT
public:
    CheckWestonThread();
    bool isWestonRunning();
protected:
    void run();
};

#endif // CHECKWESTONTHREAD_H
