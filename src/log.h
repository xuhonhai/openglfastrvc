/**
* Copyright © 2025 Car-ocean Technologies Co.,Ltd
* All rights reserved.
* Name: log.h
* Author: xuhonghai
* Created: 2025-11-12
* -----------------   ----------------   ----------------
* Modified by: (Pls record Author, date and reason)
*/

#ifndef LOG_H
#define LOG_H
#include <stdio.h>
#include <stdarg.h>
#include <QObject>

#define LOG_TAG "FASTRVC"

#define SYS_LOG

class Log : public QObject{
    Q_OBJECT
public:
    Log(){};
    void init();
    static Log &instance();

    char mLogStr[256];

    void loge(const char* fmt, ...);
    void logw(const char* fmt, ...);
    void logi(const char* fmt, ...);
    void logd(const char* fmt, ...);

    Q_INVOKABLE void e(const QString &content){loge(content.toStdString().c_str());};
    Q_INVOKABLE void w(const QString &content){logw(content.toStdString().c_str());};
    Q_INVOKABLE void i(const QString &content){logi(content.toStdString().c_str());};
    Q_INVOKABLE void d(const QString &content){logd(content.toStdString().c_str());};
};

#define log_d(fmt, arg...) do{Log::instance().logd(LOG_TAG": " fmt,##arg);}while(0)
#define log_i(fmt, arg...) do{Log::instance().logi(LOG_TAG": " fmt,##arg);}while(0)
#define log_w(fmt, arg...) do{Log::instance().logw(LOG_TAG": " fmt,##arg);}while(0)
#define log_e(fmt, arg...) do{Log::instance().loge(LOG_TAG": " fmt,##arg);}while(0)

#define DBG(fmt, ...)    syslog(LOG_DEBUG, fmt, ##__VA_ARGS__)
#define INFO(fmt, ...)   syslog(LOG_INFO, fmt, ##__VA_ARGS__)
#define ERR(fmt, ...)    syslog(LOG_ERR, fmt, ##__VA_ARGS__)
#define WARN(fmt, ...)    syslog(LOG_WARNING, fmt, ##__VA_ARGS__)

#endif // LOG_H
