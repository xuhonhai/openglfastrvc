#include "mainwindow.h"

#include <QApplication>
#include <QWaitCondition>
#include "mcuservice.h"
#include "log.h"
#include "camerathread.h"
#include "cameracenter.h"
#include "windowcenter.h"
#include "util.h"
#include "checkwestonthread.h"
#include <QSettings>
#include "cpuinfos.h"

QWaitCondition condition;
QMutex g_mutexForCamera;
QMutex g_mutexForWeston;

QString g_cameraPath;
bool g_enableNotifyAnimation;
bool g_enableNotifyLauncher;
bool g_autoExitWhenBootover;
bool g_enableMeasureCpu;
//因为编译很慢，通过这个来判断cpu占用率高的场景
bool g_enableYuv2Rgb;//是否允许yuv转rgb32
bool g_enableGlReadPix;//是否调用opengl readpix  如果不调用glreadpixel, CPU占用才多了3, 大概是8%， 如果多了glreadpixel，cpu占用到18-20%
bool g_enableGetPixmap;//是否取pixmap数据,调用这个，cpu占用到26%最多，增加了4%-5%， 整体cpu占用25%左右
bool g_enableDraw;//是否draw,这个cpu最多到26%-29%
int g_threadSleepTime;

bool g_enableWriteLogSerial;
bool g_enableWriteLogFile;

void loadConfigs() {
    QSettings settings("/mnt/data/ckxfastrvc.ini", QSettings::IniFormat);

    g_cameraPath = settings.value("camera_path", "/dev/video12").toString();
    g_enableNotifyAnimation = settings.value("enable_notify_animation", true).toBool();
    g_enableNotifyLauncher = settings.value("enable_notify_launcher", true).toBool();
    g_autoExitWhenBootover = settings.value("auto_exit_when_bootover", true).toBool();
    g_enableMeasureCpu = settings.value("enable_measure_cpu", false).toBool();

    g_enableYuv2Rgb = settings.value("enable_yuv2rgb", true).toBool();
    g_enableGlReadPix = settings.value("enable_glreadpixel", true).toBool();
    g_enableGetPixmap = settings.value("enable_getpixmap", true).toBool();
    g_enableDraw = settings.value("enable_draw", true).toBool();

    g_threadSleepTime = settings.value("sleep_time", 5).toInt();

    g_enableWriteLogSerial = settings.value("enable_write_log_serial", true).toBool();
    g_enableWriteLogFile = settings.value("enable_write_log_file", true).toBool();

    log_d("fastrvc---g_cameraPath=%s, g_enableNotifyAnimation=%d, g_enableNotifyLauncher=%d, g_autoExitWhenBootover=%d,g_enableMeasureCpu=%d.\n",
           g_cameraPath.toLocal8Bit().constData(), g_enableNotifyAnimation, g_enableNotifyLauncher, g_autoExitWhenBootover,g_enableMeasureCpu);

    log_d("fastrvc---g_enableYuv2Rgb=%d, g_enableGlReadPix=%d, g_enableGetPixmap=%d, g_enableDraw=%d, g_threadSleepTime=%d, g_enableWriteLogSerial=%d, g_enableWriteLogFile=%d.\n",
          g_enableYuv2Rgb, g_enableGlReadPix, g_enableGetPixmap, g_enableDraw, g_threadSleepTime, g_enableWriteLogSerial, g_enableWriteLogFile);
}

int main(int argc, char *argv[])
{
    unsigned long curtime = GetTickCount();

    loadConfigs();

    int ret = CameraCenter::instance().startPreview();
    if (ret < 0) {
        log_d("fastrvc---startPreview fail, exit app.\n");
        exit(0);
    }

#ifdef NEED_WAIT_WESTON
    CheckWestonThread *pwestonThread = new CheckWestonThread();
    //等待weston，才能显示
    unsigned long weston_starttime = GetTickCount();
    g_mutexForWeston.lock();
    pwestonThread->start();
    condition.wait(&g_mutexForWeston);//wait会先释放锁， 等那边wake后，又会尝试获取锁，如果获取到了，才会返回
    g_mutexForWeston.unlock();
    unsigned long weston_endtime = GetTickCount();
    log_d("fastrvc---check weston time=%lu.\n", (weston_endtime-weston_starttime));
#endif

    log_d("fastrvc---init start.\n");
    WindowCenter::instance().init(argc, argv);
    log_d("fastrvc---init end.\n");

    log_d("fastrvc---show window.\n");
    WindowCenter::instance().getWindow()->show();


    log_d("fastrvc---mcu init start.\n");
    McuService::instance().init();
    log_d("fastrvc---mcu init end.\n");

    unsigned long endtime = GetTickCount();

    log_d("fastrvc---main init last %lu.\n", (endtime-curtime));

    if (g_enableMeasureCpu) {
        CpuInfos::instance().startCpuMeasure(1000);
    }

    return WindowCenter::instance().getApp()->exec();
}
