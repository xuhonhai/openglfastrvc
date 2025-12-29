/**
* Copyright © 2025 Car-ocean Technologies Co.,Ltd
* All rights reserved.
* Name: log.cpp
* Author: xuhonghai
* Created: 2025-11-12
* -----------------   ----------------   ----------------
* Modified by: (Pls record Author, date and reason)
*/

#include "log.h"
#include <syslog.h>
#include "writemylog.h"

//0 loge
//1 loge logw
//2 loge logw logi
//3 loge logw logi logd
#define LOG_SERIAL_ENABLE   //是否写入串口
#define LOG_WRITE_TO_FILE   //是否写入单独的文件

extern bool g_enableWriteLogSerial;
extern bool g_enableWriteLogFile;

void Log::init() {
}

Log & Log::instance() {
    static Log log;
    return log;
}

void Log::loge(const char* fmt, ...){
    va_list ap;
    va_start(ap, (const char*)fmt);  
    vsyslog(LOG_ERR, fmt,  ap);

    if (g_enableWriteLogSerial) {
        vprintf(fmt, ap);
    }

    if (g_enableWriteLogFile) {
        int count = vsprintf(mLogStr, fmt, ap);
        if (count > 0) {
            mLogStr[count++] = 0;
            mLogStr[count++] = 0;
            WriteMyLog::instance().writeLog(mLogStr);
        }
    }

    va_end(ap);
}

void Log::logw(const char* fmt, ...){
    va_list ap;
    va_start(ap, (const char*)fmt);
    vsyslog(LOG_WARNING, fmt,  ap);

    if (g_enableWriteLogSerial) {
        vprintf(fmt, ap);
    }

    if (g_enableWriteLogFile) {
        int count = vsprintf(mLogStr, fmt, ap);
        if (count > 0) {
            mLogStr[count++] = 0;
            mLogStr[count++] = 0;
            WriteMyLog::instance().writeLog(mLogStr);
        }
    }

    va_end(ap);
}

void Log::logi(const char* fmt, ...){
    va_list ap;
    va_start(ap, (const char*)fmt);
    vsyslog(LOG_INFO, fmt,  ap);

    if (g_enableWriteLogSerial) {
        vprintf(fmt, ap);
    }

    if (g_enableWriteLogFile) {
        int count = vsprintf(mLogStr, fmt, ap);
        if (count > 0) {
            mLogStr[count++] = 0;
            mLogStr[count++] = 0;
            WriteMyLog::instance().writeLog(mLogStr);
        }
    }

    va_end(ap);
}

void Log::logd(const char* fmt, ...){
    va_list ap;
    va_start(ap, (const char*)fmt);
    vsyslog(LOG_DEBUG, fmt,  ap);

    if (g_enableWriteLogSerial) {
        vprintf(fmt, ap);
    }

    if (g_enableWriteLogFile) {
        int count = vsprintf(mLogStr, fmt, ap);
        if (count > 0) {
            mLogStr[count++] = 0;
            mLogStr[count++] = 0;
            WriteMyLog::instance().writeLog(mLogStr);
        }
    }

    va_end(ap);
}

