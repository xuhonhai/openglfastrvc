#ifndef MCUSERVICE_H
#define MCUSERVICE_H

#include <QObject>

class McuService : public QObject
{
    Q_OBJECT

Q_SIGNALS:
    void onBackcar(int status);
    void onAvmInit(int status);
    void onCameraPlug(int status);
public:
    const static int AVM_CLIENT_ID=2;

    McuService();
    ~McuService();

    int init();

    void handleCmd(int cmdcode, const unsigned char *data, int len);

    static McuService& instance();

    int mIsBackcar;
};

#endif // MCUSERVICE_H
