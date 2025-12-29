#ifndef WRITEMYLOG_H
#define WRITEMYLOG_H

#include <QObject>
#include <QFile>

class WriteMyLog:public QObject
{
    Q_OBJECT
public:
    WriteMyLog();
    ~WriteMyLog();

    static WriteMyLog& instance();

    int writeLog(char *str);

    QFile mLogFile;
};

#endif // WRITEMYLOG_H
