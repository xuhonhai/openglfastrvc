#ifndef CPUINFOS_H
#define CPUINFOS_H

#include <QObject>
#include <QTimer>

class CpuInfos:public QObject
{
    Q_OBJECT
public:
    CpuInfos();
    ~CpuInfos();

    QTimer *mTimer;

    static CpuInfos& instance();

    double getCpuIdle();
    void startCpuMeasure(int msec);

private slots:
    void onTimeout();
};

#endif // CPUINFOS_H
