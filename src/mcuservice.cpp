#include "mcuservice.h"
#include "client.h"
#include "log.h"
#include "util.h"
#include "statusmanager.h"

const static int MCUDATA_INDEX_OFFSET=0;
const static int MCUDATA_SUBCMD_OFFSET=1;
const static int MCUDATA_DATA_OFFSET=2;

//mcu接收的数据
static void mcu_data_callbk(int cmdcode, const unsigned char *data, int len) {
    McuService::instance().handleCmd(cmdcode, data, len);
}

void McuService::handleCmd(int cmdcode, const unsigned char *data, int datalen) {
    //0x02 + 0x90 + CMD + Len +index+data1…..datan + check
    //data是从 0x0E开始到check结束
    //备注：mcu协议data3是对应实际的data2, 第一个数据他是从data1算起
    log_d("fastrvc---receive cmd=%d, data=%s.\n", cmdcode, bytesToHexString(data, 0, datalen));

    if (cmdcode == 0xDB) {
        int index = data[MCUDATA_INDEX_OFFSET];
        if (index == 0x01) {
            int subCmd = data[MCUDATA_SUBCMD_OFFSET];
            int status = data[MCUDATA_DATA_OFFSET];
            if (subCmd == 0x01) {
                //倒车摄像头插拔 0 未插入 1 插入 3 未检测到
                StatusManager::instance().setCameraPlugStatus(status);
                emit onCameraPlug(status);
            }else if (subCmd == 0x02) {
                //倒车状态 0 未倒车 1 倒车
                StatusManager::instance().setBackcar(status);
                emit onBackcar(status);
            }else if (subCmd == 0x03) {
                //avm初始化状态 0 未启动 1 启动完成
                StatusManager::instance().setSysAvmStatus(status);
                emit onAvmInit(status);
            }
        }
    }else if (cmdcode == 0xa6) {
        int backcarStatus = data[1]&0x01;
        StatusManager::instance().setBackcar(backcarStatus);
        emit onBackcar(backcarStatus);
    }
}

McuService & McuService::instance() {
    static McuService mcuService;

    return mcuService;
}

int McuService::init() {
    log_d("fastrvc---init mcu service.\n");

    bool ret = mcu_data_init(AVM_CLIENT_ID);
    if (ret) {
        log_d("fastrvc---init mcu data ok.\n");

        mcu_data_reg_callbk(mcu_data_callbk);

        log_d("fastrvc---reg mcu callback ok.\n");
    }else {
        log_d("fastrvc---init mcu failed.\n");
    }

    return 0;
}

McuService::McuService() {
    mIsBackcar = -1;
}

McuService::~McuService() {
    mcu_data_deinit();
}
