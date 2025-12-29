#include "cpuinfos.h"
#include <QProcess>
#include <QFile>
#include <QTextStream>
#include "log.h"

// proc/stat cpu开头后的解析
// ‌user‌：进程在用户态消耗的 CPU 时间。
// ‌nice‌：低优先级进程（nice 值调整）在用户态消耗的时间。
// ‌system‌：进程在内核态（系统调用）消耗的时间。
// ‌idle‌：CPU 空闲时间。
// ‌iowait‌：等待 I/O 操作完成的时间（在多核系统中可能不准确）。
// ‌irq‌：处理硬件中断消耗的时间。
// ‌softirq‌：处理软中断消耗的时间。
// ‌steal‌：在虚拟化环境中，其他虚拟机占用的 CPU 时间。
// ‌guest‌：运行虚拟机消耗的时间。
// ‌guest_nice‌：运行低优先级虚拟机消耗的时间。‌

CpuInfos::CpuInfos() {
    mTimer = new QTimer();
    connect(mTimer, SIGNAL(timeout()), this, SLOT(onTimeout()));

    printf("fastrvc---connect timer function.\n");
}

CpuInfos::~CpuInfos() {

}

void CpuInfos::startCpuMeasure(int msec) {
    mTimer->start(msec);
}

void CpuInfos::onTimeout() {
    printf("fastrvc---onTimeout.\n");

    double cpuIdle = getCpuIdle();
    log_d("fastrvc---cpu idle=%lf.\n", cpuIdle);
}

CpuInfos & CpuInfos::instance() {
    static CpuInfos cpuInfos;

    return cpuInfos;
}

double CpuInfos::getCpuIdle() {
    static long long preTotalCpu=0;
    static long long preIdleCpu=0;
    double cpuIdle=0.0f;

    QFile file("/proc/stat");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        QString line = in.readLine(); // 读取第一行，通常是CPU统计信息

        //log_d("fastrvc---line=%s.\n", line.toLocal8Bit().constData());

        QStringList values = line.split(' ');
        file.close();

        //for (int i=0; i<values.size(); i++) {
        //    log_d("fastrvc---list[%d]=%s.\n", i, values[i].toLocal8Bit().constData());
        //}

        if (values.size() >= 5) { // 确保有足够的值
            bool ok;
            long long user = values[2].toLongLong(&ok); // 注意：索引1是user，2是nice，3是system，4是idle
            long long nice = values[3].toLongLong(&ok);
            long long system = values[4].toLongLong(&ok);
            long long idle = values[5].toLongLong(&ok);
            long long iowait = values[6].toLongLong(&ok);
            long long irq = values[7].toLongLong(&ok);
            long long softirq = values[8].toLongLong(&ok);

            //log_d("fastrvc---user=%llu, nice=%llu, system=%llu, idle=%llu, iowait=%llu, irq=%llu, softirq=%llu.\n", user, nice, system, idle, iowait, irq, softirq);

            if (preTotalCpu == 0 && preIdleCpu == 0) {
                //first measure
                preTotalCpu = user+nice+system+idle+iowait+irq+softirq;
                preIdleCpu = idle;
            }else {
                //当前总cpu时间， idle时间
                long long curTotalCpu = (user+nice+system+idle+iowait+irq+softirq);
                long long curIdleCpu = idle;
                //当前总cpu时间-上次总cpu时间
                long long calcCpu = curTotalCpu - preTotalCpu;
                long long calcIdle = curIdleCpu - preIdleCpu;

                //log_d("fastrvc---preTotalCpu=%llu, preIdleCpu=%llu, curTotalCpu=%llu, curIdleCpu=%llu, calcCpu=%llu, calcIdle=%llu.\n", preTotalCpu, preIdleCpu, curTotalCpu, curIdleCpu, calcCpu, calcIdle);

                cpuIdle = (calcIdle*1.0f/calcCpu)*100.0f;
                //log_d("fastrvc---cpu idle=%lf.\n", cpuIdle);
                preTotalCpu = curTotalCpu;
                preIdleCpu = curIdleCpu;
            }
        }
    } else {
        log_d("Failed to open /proc/stat.\n");
    }

    return cpuIdle;
}
