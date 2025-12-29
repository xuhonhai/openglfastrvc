#ifndef CLIENT_H
#define CLIENT_H
#include <stdbool.h>

#ifdef __cplusplus
extern "C"
{
#endif

    #define CLUSTER_CLIENT_ID 1
    #define AVM_CLIENT_ID 2

    // 初始化客户端 成功返回true, 如果连接失败，返回false
    // client_id: 客户端ID，1~表示cluster客户端，2~表示AVM客户端
    // 该函数会连接到MCU服务端，注册回调接口
    // 注意：该函数需要在其他函数之前调用
    bool mcu_data_init(int client_id);

    // 资源释放
    void mcu_data_deinit();
    
    // 定义消息回调类型
    // cmdcode： 对应协议中的command code
    // data： 数据起始地址(数据具体含义根据协议来解析)
    // len： 数据项长度
    typedef void (*onSub)(int cmdcode, const unsigned char *data, int len);

    // 注册消息的回调接口
    // 注册回调接口后，如CAN总线有消息更新，底层会调用已注册的回调接口，向应用回调总线数据
    bool mcu_data_reg_callbk(onSub callback);

    // 发布消息, 模块向MCU、或Android系统发送消息，
    // cmdcode: 对应协议中的command code(由cmdcode决定数据接收方，请参考协议说明)
    //          0xD8 send to IVI(Android), 0xD9 send to MCU
    // index: 对应协议中的index
    // data： 数据起始地址(数据具体含义根据协议来解析)
    // len： 数据项长度(由于协议限制，len不能超过254)
    void mcu_data_send(int cmdcode, int index, const unsigned char *data, int len);

#ifdef __cplusplus
}
#endif

#endif
