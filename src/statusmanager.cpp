#include "statusmanager.h"

//状态管理，主要是例如倒车状态， 中控启动完成状态， 中控倒车状态（这个看需求）

StatusManager::StatusManager() {

}

StatusManager::~StatusManager() {

}

StatusManager & StatusManager::instance() {
    static StatusManager statusManager;

    return statusManager;
}

void StatusManager::setBackcar(int onoff) {
    mIsBackcar = onoff;
}

void StatusManager::setSysAvmStatus(int status) {
    mSysAvmStatus = status;
}

int StatusManager::getBackcar() {
    return mIsBackcar;
}

int StatusManager::getSysAvmStatus() {
    return mSysAvmStatus;
}

void StatusManager::setCameraPlugStatus(int status) {
    mCameraPlugStatus = status;
}

int StatusManager::getCameraPlugStatus() {
    return mCameraPlugStatus;
}
