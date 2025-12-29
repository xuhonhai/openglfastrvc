/**
* Copyright © 2022 Car-ocean Technologies Co.,Ltd
* All rights reserved.
* Name: util.h
* Author: chenwl
* Created: 2022-03-01
* -----------------   ----------------   ----------------
* Modified by: (Pls record Author, date and reason)
*/
#ifndef UTIL_H
#define UTIL_H
#include <stdint.h>
#include <time.h>
#include <string>
#include <sstream>

int hexStringToByteArray(const char* hexStr, unsigned char* byteArray, int byteArraySize);
const char* bytesToHexString(const unsigned char *src, int pos, int length);
const char* bytesToHexString(char *dst, int dstSize, const unsigned char *src, int pos, int length);
unsigned long GetTickCount();
uint32_t wrap_uint32_be(const uint8_t *data, const uint8_t bytes);
uint32_t wrap_uint32_le(const uint8_t *data, const uint8_t bytes);
void uint32_to_bytes_le(uint32_t value, uint8_t *data, const uint8_t bytes);
void uint32_to_bytes_be(uint32_t value, uint8_t *data, const uint8_t bytes);
int bits2Bytes(int bits);
bool is_file(const char *path);
int stopBootAnimation();
int getLogLevelFromEnv(int *loglevel);
time_t GetFileTime(const char *pName);
int reset_os();
uint32_t roundToTensDigit(uint32_t num);
uint32_t calculateAverage(uint32_t arr[], int size);
std::string getFormattedDate();
int exec_cmd(const char * cmd_fmt, ...);

#endif // UTIL_H
