/**
* Copyright © 2022 Car-ocean Technologies Co.,Ltd
* All rights reserved.
* Name: util.cpp
* Author: chenwl
* Created: 2022-03-01
* -----------------   ----------------   ----------------
* Modified by: (Pls record Author, date and reason)
*/
#include "util.h"
#include <time.h>
#include "log.h"
#include <sys/stat.h>
#include <ctype.h>

static unsigned char hexCharToByte(char c1, char c2) {
    unsigned char byte = 0;
    // 转换第一个字符
    if (isdigit(c1)) {
        byte = (c1 - '0') << 4; // 高4位
    } else if (isxdigit(c1)) {
        byte = (tolower(c1) - 'a' + 10) << 4;
    } else {
        log_e("Error: Invalid hex character '%c'\n", c1);
        return 0;
    }
    // 转换第二个字符
    if (isdigit(c2)) {
        byte |= (c2 - '0'); // 低4位
    } else if (isxdigit(c2)) {
        byte |= (tolower(c2) - 'a' + 10);
    } else {
        log_e("Error: Invalid hex character '%c'\n", c2);
        return 0;
    }
    return byte;
}

int hexStringToByteArray(const char* hexStr, unsigned char* byteArray, int byteArraySize) {
    int len = strlen(hexStr);
    int outLen = 0;
    if (len % 2 != 0) {
        log_e( "Warning: Hex string length is odd, padding with '0'\n");
        return -1;
    }
    outLen = len / 2;

    for (int i = 0; i < outLen && i< byteArraySize; i++) {
        byteArray[i] = hexCharToByte(hexStr[2 * i], hexStr[2 * i + 1]);
    }

    return outLen;
}

static char hex_buffer[2][128 * 3];
static int hex_buffer_index = 0;
/**
* Convert byte buffer to hex string. It's not task safe, but it works well.
*/
const char* bytesToHexString(const unsigned char *src, int pos, int length)
{
    if (src == NULL)
    {
        return "";
    }
    hex_buffer_index++;
    hex_buffer_index = hex_buffer_index % 2;
    if (length >= 127)
    {
        log_w("coutil: too many bytes need to convert to HEX, ignore some data.\n");
        length = 126;
    }

    for (int i = 0; i < length; i++)
    {
        sprintf(hex_buffer[hex_buffer_index] + 3 * i, "%02X ", src[i+pos]);
    }

    return hex_buffer[hex_buffer_index];
}

const char* bytesToHexString(char *dst, int dstSize, const unsigned char *src, int pos, int length)
{
    if (src == NULL || dst==NULL)
    {
        return "";
    }

    memset(dst, 0, dstSize);
    for (int i = 0; i < length && (2*i)<dstSize; i++)
    {
        sprintf(dst + 2*i, "%02X ", src[i+pos]);
    }

    return dst;
}

int bits2Bytes(int bits) {
    return (bits+7)/8;
}

uint32_t wrap_uint32_be(const uint8_t *data, const uint8_t bytes){
    if(bytes<2){
        return (uint32_t)data[0];
    } else if(bytes<3){
        return (uint32_t)(data[0]<<8)|data[1];
    } else if(bytes<4){
        return (uint32_t)(data[0]<<16)|(data[1]<<8)|data[2];
    } else if(bytes<5){
        return (uint32_t)(data[0]<<24)|(data[1]<<16)|(data[1]<<8)|data[3];
    } else {
        log_e("not support bytes %d", bytes);
        return -1;
    }
}

uint32_t wrap_uint32_le(const uint8_t *data, const uint8_t bytes){
    if(bytes<2){
        return (uint32_t)data[0];
    } else if(bytes<3){
        return (uint32_t)(data[1]<<8)|data[0];
    } else if(bytes<4){
        return (uint32_t)(data[2]<<16)|(data[1]<<8)|data[0];
    } else if(bytes<5){
        return (uint32_t)(data[3]<<24)|(data[2]<<16)|(data[1]<<8)|data[0];
    } else {
        log_e("not support bytes %d", bytes);
        return -1;
    }
}

void uint32_to_bytes_le(uint32_t value, uint8_t *data, const uint8_t bytes){
    if(bytes<2){
        data[0] = (uint8_t)(value&0xff);
    } else if(bytes<3){
        data[0] = (uint8_t)(value&0xff);
        data[1] = (uint8_t)((value>>8)&0xff);
    } else if(bytes<4){
        data[0] = (uint8_t)(value&0xff);
        data[1] = (uint8_t)((value>>8)&0xff);
        data[2] = (uint8_t)((value>>16)&0xff);
    } else if(bytes<5){
        data[0] = (uint8_t)(value&0xff);
        data[1] = (uint8_t)((value>>8)&0xff);
        data[2] = (uint8_t)((value>>16)&0xff);
        data[3] = (uint8_t)((value>>24)&0xff);
    } else {
        log_e("not support bytes %d", bytes);
    }
}

void uint32_to_bytes_be(uint32_t value, uint8_t *data, const uint8_t bytes){
    if(bytes<2){
        data[0] = (uint8_t)(value&0xff);
    } else if(bytes<3){
        data[1] = (uint8_t)(value&0xff);
        data[0] = (uint8_t)((value>>8)&0xff);
    } else if(bytes<4){
        data[2] = (uint8_t)(value&0xff);
        data[1] = (uint8_t)((value>>8)&0xff);
        data[0] = (uint8_t)((value>>16)&0xff);
    } else if(bytes<5){
        data[3] = (uint8_t)(value&0xff);
        data[2] = (uint8_t)((value>>8)&0xff);
        data[1] = (uint8_t)((value>>16)&0xff);
        data[0] = (uint8_t)((value>>24)&0xff);
    } else {
        log_e("not support bytes %d", bytes);
    }
}

unsigned long GetTickCount()
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

bool is_file(const char *path)
{
    struct stat statbuf;
    if(lstat(path, &statbuf) ==0)
        return S_ISREG(statbuf.st_mode) != 0;
    return false;
}

int getLogLevelFromEnv(int *loglevel)
{
    const char *cmd = "fw_printenv loglevel 2>/dev/null";
    char buf[64]={0};
    char *data = NULL;

    FILE *p = popen(cmd, "r");
    if (p == NULL) {
        log_e("getLogLevelFromEnv error!\n");
        return -1;
    }

    fgets(buf, sizeof(buf), p);
    log_d("getLogLevelFromEnv buf = %s\n", buf);
    pclose(p);

    char *find = strstr(buf, "loglevel=");
    if(NULL!=find) {
        data = buf + strlen("loglevel=");
    }
    if(NULL!=data && strlen(data)>0) {
        char t[4] = {0};
        memcpy(t, data, 1);
        int value = atoi(t);
        if(value>=0) {
            *loglevel = value;
        }
        return 0;
    }

    log_d("getLogLevelFromEnv failed!\n");
    return -1;
}

int stopBootAnimation()
{
    //const char *cmd = "ps -ef | grep bootanimation | grep -v grep | awk '{print $1}' | xargs kill -9";
    const char *cmd = "echo \"1\" > /sys/devices/platform/soc/e0900000.vdec/bootanimation_status";
    FILE *p = popen(cmd, "r");
    if (p == NULL) return -1;
    pclose(p);
    return 0;
}

time_t GetFileTime(const char *pName)
{
    struct stat filetime;
    int ret=stat(pName, &filetime);
    if(-1==ret)
    {
        log_w("get file time failed\n");
        return 0;
    }
    return filetime.st_mtime;
}

int reset_os() {
    FILE *p = popen("reboot", "r");
    if (p == NULL) {
        log_e("reset_os error!\n");
        return -1;
    }
    pclose(p);
    return 0;
}

// 四舍五入个位数到十位的函数
uint32_t roundToTensDigit(uint32_t num) {
    uint32_t onesDigit = num % 10;
    if (onesDigit >= 5) {
        return num + (10 - onesDigit);
    } else {
        return num - onesDigit;
    }
}

// 函数定义：计算数组的平均值
uint32_t calculateAverage(uint32_t arr[], int size) {
    uint32_t sum = 0;
    for (int i = 0; i < size; i++) {
        sum += arr[i];
    }
    return (uint32_t)sum /size;
}

int ecode_check(pid_t status) {
    if (-1 == status) {
        return -1;
    } else {
        if (WIFEXITED(status)) {
            if (0 != WEXITSTATUS(status)) {
                return -1;
            }
        } else {
            return -1;
        }
    }
    return 0;
}

int exec_cmd(const char * cmd_fmt, ...) {
    char cmd[128];
    va_list va;
    int ecode;

    va_start(va, cmd_fmt);
    vsnprintf(cmd, sizeof cmd, cmd_fmt, va);
    va_end(va);

    ecode = system(cmd);
    return ecode_check(ecode);
}

std::string getFormattedDate() {
    std::stringstream ss;
    const char* date = __DATE__;

    // 直接构建格式
    ss << date[7] << date[8] << date[9] << date[10]; // 年份
    // 月份处理
    const char* months[] = {"Jan","Feb","Mar","Apr","May","Jun",
                              "Jul","Aug","Sep","Oct","Nov","Dec"};
    for (int i = 0; i < 12; ++i) {
        if (date[0] == months[i][0] && date[1] == months[i][1] && date[2] == months[i][2]) {
            ss << (i < 9 ? "0" : "") << (i + 1);
        }
    }

    // 日期处理
    ss << (date[4] == ' ' ? "0" : std::string(1, date[4])) << date[5];
    return ss.str();
}
