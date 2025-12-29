#include "writemylog.h"

WriteMyLog::WriteMyLog() {
    mLogFile.setFileName("/mnt/userdata/data/log/fastrvc.log");
    if (mLogFile.open(QIODevice::Append)) {
        printf("fastrvc---open fastrvc.log file ok.\n");
    }
}

WriteMyLog::~WriteMyLog() {
    if (mLogFile.isOpen()) {
        mLogFile.close();
        printf("fastrvc---close fastrvc.log file ok.\n");
    }
}

WriteMyLog & WriteMyLog::instance() {
    static WriteMyLog writeMyLog;

    return writeMyLog;
}

int WriteMyLog::writeLog(char *str) {
    if (mLogFile.isOpen() && str) {
        //printf("fastrvc---writeLog %s.\n", str);
        mLogFile.write(str);
        mLogFile.flush();
    }

    return 0;
}
