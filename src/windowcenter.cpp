#include "windowcenter.h"
#include "log.h"
#include <QScreen>
#include <QList>
#include "mcuservice.h"
#include "util.h"
#include "statusmanager.h"
#include <QSettings>
#include "hwm-client.h"
#include <signal.h>
#include <execinfo.h>

extern bool g_enableNotifyAnimation;
extern bool g_enableNotifyLauncher;
extern bool g_autoExitWhenBootover;

extern QMutex g_mutexForCamera;

static void handleSignal(int signum) {
    void *callstack[100];  // 存储调用栈地址
    int frame_count = backtrace(callstack, 100);  // 获取调用栈，最多100帧
    char **frame_strs = backtrace_symbols(callstack, frame_count);  // 转换为字符串

    log_d("fastrvc---崩溃信号: %d (通常是段错误)\n", signum);
    log_d("fastrvc---调用栈信息:\n");
    for (int i = 0; i < frame_count; i++) {
        log_d("  %d: %s\n", i, frame_strs[i]);
    }

    free(frame_strs);  // 释放内存
    exit(1);  // 退出程序
}

WindowCenter::WindowCenter() {
}

WindowCenter::~WindowCenter() {

}

WindowCenter & WindowCenter::instance() {
    static WindowCenter windowCenter;

    return windowCenter;
}

/**
 * 初始化app 窗口，线程
 * @brief WindowCenter::init
 * @param argc
 * @param argv
 * @return
 */
int WindowCenter::init(int argc, char *argv[]) {

    exec_cmd("echo 1 > /sys/class/display/dispc1/display_switch");

    log_d("fastrvc---new application.\n");
    pApp = new QApplication(argc, argv);
    mPid = pApp->applicationPid();
    log_d("fastrvc---pid=%llu.\n", mPid);

    signal(SIGSEGV, handleSignal);  // 段错误（最常见，如访问空指针）
    signal(SIGBUS, handleSignal);   // 总线错误（如内存对齐错误）
    signal(SIGABRT, handleSignal);  // 异常终止（如调用 abort()）
    signal(SIGFPE, handleSignal);   // 浮点数异常（如除零）
    signal(SIGILL, handleSignal);   // 非法指令

    log_d("fastrvc---new window.\n");
    pMainWindow = new MainWindow();
    pMainWindow->setWindowFlags(pMainWindow->windowFlags() | Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint);//置顶，无标题栏
    pMainWindow->setAttribute(Qt::WA_TranslucentBackground, true);

    //list screen 列出全部支持的屏幕
    //根据打印，发现是2个屏幕
    //screen[0] name=DSI-1.  0 0 1920 720
    //screen[1] name=DP-1.   1920 0 2560 1440
    pMainWindow->setGeometry(1920, 0, 2560, 1440);

    log_d("fastrvc---new thread.\n");
    pCameraThread = new CameraThread();
    pCameraThread->start();

    log_d("fastrvc---connect update.\n");
    connect(pCameraThread, SIGNAL(updateCameraUI()), this, SLOT(onCameraDataUpdate()));

    connect(&McuService::instance(), SIGNAL(onBackcar(int)), this, SLOT(onShowWindow(int)));
    connect(&McuService::instance(), SIGNAL(onAvmInit(int)), this, SLOT(onDestroyApp(int)));

    log_d("fastrvc---windowcenter init end.\n");

    //因为怕那个ini改变，所以每次上电检测不在倒车，则写一次0
    if (StatusManager::instance().getBackcar() == 0) {
        notifyRvcHide();
    }

    return 0;
}

QApplication* WindowCenter::getApp() {
    return pApp;
}

MainWindow* WindowCenter::getWindow() {
    return pMainWindow;
}

/**
 * 刷新摄像头显示
 * @brief WindowCenter::onCameraDataUpdate
 */
void WindowCenter::onCameraDataUpdate() {
    int backcarStatus = StatusManager::instance().getBackcar();
    bool isHide = pMainWindow->glWidget->isHidden();
    //log_d("fastrvc---onCameraDataUpdate,backcarStatus=%d, isHide=%d.\n", backcarStatus, isHide);

    if (backcarStatus==1 && !isHide) {
        //log_d("fastrvc---pMainWindow->glWidget->update() start.\n");
        pMainWindow->glWidget->update();
        //log_d("fastrvc---pMainWindow->glWidget->update() end.\n");
    }else {
        log_d("fastrvc---onCameraDataUpdate, not in backcar or window is hide.\n");
    }
}

/**
 * 显示或者隐藏窗口
 * @brief WindowCenter::onShowWindow
 * @param isShow
 * @return
 */
int WindowCenter::onShowWindow(int isShow) {
    if (pMainWindow) {
        if (isShow && StatusManager::instance().getCameraPlugStatus() == 1) {
            notifyRvcShow();
            showAndroidUI(0);

            pMainWindow->glWidget->setOpenglWindowVisible(true);
            pMainWindow->glWidget->show();
            //pMainWindow->show();

            log_d("fastrvc---onShowWindow show end.\n");
        }else {
            log_d("fastrvc---onShowWindow hide lock.\n");
            g_mutexForCamera.lock();

            log_d("fastrvc---onShowWindow setOpenglWindowVisible false.\n");
            pMainWindow->glWidget->setOpenglWindowVisible(false);
            log_d("fastrvc---onShowWindow set pMainwindow hide.\n");
            pMainWindow->glWidget->hide();
            //pMainWindow->hide();

            log_d("fastrvc---onShowWindow hide doneCurrent end.\n");

            //如果安卓没启动完成，才写0，让开机动画出来，目前开机动画进入主界面不会退出进程还在跑
            if (StatusManager::instance().getSysAvmStatus() == 0) {
                notifyRvcHide();
            }

            showAndroidUI(1);

            g_mutexForCamera.unlock();
            log_d("fastrvc---onShowWindow hide unlock.\n");

            int avmStatus = StatusManager::instance().getSysAvmStatus();
            log_d("fastrvc---onShowWindow,avmStatus=%d.\n", avmStatus);
            //退出倒车的时候发现avm init=1,则退出进程
            if (avmStatus == 1 && g_autoExitWhenBootover) {
                exitApp();
            }

            log_d("fastrvc---onShowWindow end.\n");
        }
    }

    return 0;
}

void WindowCenter::exitApp() {
    //如果安卓那边avm初始化完成， 并且当前不在倒车界面，则整个软件退出
    log_d("fastrvc---exitApp.\n");

    if (pApp && StatusManager::instance().getBackcar() == 0) {
        pCameraThread->mExitFlag = true;
        pCameraThread->wait();//等待线程退出

        log_d("fastrvc---pCameraThread has exit.\n");

        CameraCenter::instance().releaseCamera();

        pApp->exit();
    }
}

/**
 * app退出
 * @brief WindowCenter::onDestroyApp
 * @return
 */
int WindowCenter::onDestroyApp(int status) {
    if (status == 1) {
        exitApp();
    }

    return 0;
}

/**
 * @brief WindowCenter::notifyRvcShow 通知开机动画，rvc要显示， 开机动画会不送显
 */
void WindowCenter::notifyRvcShow() {
    log_d("fastrvc---notifyRvcShow1.\n");

    if (g_enableNotifyAnimation) {
        QSettings settings("/mnt/data/unisoccameraapp.ini", QSettings::IniFormat);
        settings.setValue("rvc", "1");
        settings.sync();

        log_d("fastrvc---notifyRvcShow2.\n");
    }else {
        log_d("fastrvc---g_enableNotifyAnimation=false.\n");
    }
}

/**
 * @brief WindowCenter::notifyRvcHide 通知开机动画，rvc退出了，开机动画会恢复送显
 */
void WindowCenter::notifyRvcHide() {
    log_d("fastrvc---notifyRvcHide.\n");

    if (g_enableNotifyAnimation) {
        QSettings settings("/mnt/data/unisoccameraapp.ini", QSettings::IniFormat);
        settings.setValue("rvc", "0");
        settings.sync();

        log_d("fastrvc---notifyRvcHide.\n");
    }else {
        log_d("fastrvc---g_enableNotifyAnimation=false.\n");
    }
}

/**
 * @brief WindowCenter::showAndroidUI 通知安卓界面是否显示， 如果倒车界面，则不显示，不然会覆盖倒车
 * @param isShow
 * @return
 */
int WindowCenter::showAndroidUI(int isShow) {
    if (g_enableNotifyLauncher) {
        struct hwm_client *client;
        int ret = 0, gvmid = 1, wid = 0;

        log_d("fastrvc---showAndroidUI=%d.\n", isShow);

        client = hwm_client_init("virtio-display");
        if (!client) {
            log_d("fastrvc---error to init client\n");
            return -1;
        } else {
            log_d("fastrvc---Please input visibility:");
        }

        ret = hwm_set_window_visibility(client, gvmid, wid, isShow);
        if (!ret) {
            log_d("fastrvc--[PASS]: set %d window %d invsibility %d okay\n", gvmid, wid, isShow);
        } else {
            log_d("fastrvc--[FAILED]: set %d window %d invsibility %d error, ret = %d\n",gvmid,wid,isShow,ret);
        }

        hwm_client_deinit(client);
    }else {
        log_d("fastrvc---g_enableNotifyLauncher=false.\n");
    }

    return 0;
}
