#ifndef COLORCHANGER_H
#define COLORCHANGER_H

#ifdef __cplusplus
extern "C"{
#endif

void Yuv420ToRgb32(int width, int height, unsigned char *src, unsigned int *dst, unsigned int format);
void YUY2_RGB(int i_width, int i_height, unsigned char* YUY2buff, unsigned char* RGBbuff);
void ConvertYUY2toRGB32(int tInputWidth, int tInputHeight, unsigned char *pInputBuffer, unsigned char *pOutputRgb);

#ifdef __cplusplus
}
#endif

#endif // COLORCHANGER_H
