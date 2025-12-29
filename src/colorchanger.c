#include "colorchanger.h"

#define TUNE(r) (r < 0 ? 0 : (r > 255 ? 255 : r))

void Yuv420ToRgb32(int width, int height, unsigned char *src,
                          unsigned int *dst, unsigned int format) {
    int frameSize = width * height;
    int j = 0, yp = 0, i = 0;
    unsigned short *dst16 = (unsigned short *)dst;
    unsigned char *yuv420sp = src;

    for (j = 0, yp = 0; j < height; j++) {
        int uvp = frameSize + (j >> 1) * width, u = 0, v = 0;

        for (i = 0; i < width; i++, yp++) {
            int y = (0xff & ((int)yuv420sp[yp])) - 16;

            if (y < 0)
                y = 0;
            if (format == 0) {
                if ((i & 1) == 0) {
                    u = (0xff & yuv420sp[uvp++]) - 128;
                    v = (0xff & yuv420sp[uvp++]) - 128;
                }
            } else {
                if ((i & 1) == 0) {
                    v = (0xff & yuv420sp[uvp++]) - 128;
                    u = (0xff & yuv420sp[uvp++]) - 128;
                }
            }

            int y1192 = 1192 * y;
            int r = (y1192 + 1634 * v);
            int g = (y1192 - 833 * v - 400 * u);
            int b = (y1192 + 2066 * u);

            if (r < 0)
                r = 0;
            else if (r > 262143)
                r = 262143;
            if (g < 0)
                g = 0;
            else if (g > 262143)
                g = 262143;
            if (b < 0)
                b = 0;
            else if (b > 262143)
                b = 262143;

                dst[yp] = ((((r << 6) & 0xff0000) >> 16) << 16) |
                          (((((g >> 2) & 0xff00) >> 8)) << 8) |
                          ((((b >> 10) & 0xff)) << 0);

                dst[yp] |= 0xff000000;
        }
    }
}

void YUY2_RGB(int i_width, int i_height, unsigned char* YUY2buff, unsigned char* RGBbuff)
{

    //B = 1.164(Y - 16)        + 2.018(U - 128)
    //G = 1.164(Y - 16) - 0.813(V - 128) - 0.391(U - 128)
    //R = 1.164(Y - 16) + 1.596(V - 128)
    unsigned char Y0, U, Y1, V;
    int r, g, b;
    int dwSize = i_width * i_height;
    unsigned int loop = dwSize>>1;
    //unsigned char* orgRGBbuff = RGBbuff;
    while(loop-- > 0)
    //for(int count=0;count<dwSize;count+=4)
    {
        //Y0 U0 Y1 V0
        Y0 = *YUY2buff; YUY2buff++;
        U = *YUY2buff; YUY2buff++;
        Y1 = *YUY2buff; YUY2buff++;
        V = *YUY2buff; YUY2buff++;

        r = 1.164*(Y0-16) + 1.596*(V-128);
        g = 1.164*(Y0-16) - 0.813*(V-128) - 0.392*(U-128);
        b = 1.164*(Y0-16) + 2.017*(U-128);

        *RGBbuff = TUNE(b);RGBbuff++;
        *RGBbuff = TUNE(g);RGBbuff++;
        *RGBbuff = TUNE(r);RGBbuff++;
        *RGBbuff = 0xff;RGBbuff++;


        r = 1.164*(Y1-16) + 1.596*(V-128);
        g = 1.164*(Y1-16) - 0.813*(V-128) - 0.392*(U-128);
        b = 1.164*(Y1-16) + 2.017*(U-128);

        *RGBbuff = TUNE(b);RGBbuff++;
        *RGBbuff = TUNE(g);RGBbuff++;
        *RGBbuff = TUNE(r);RGBbuff++;
        *RGBbuff = 0xff;RGBbuff++;
    }
}

void ConvertYUY2toRGB32(int tInputWidth, int tInputHeight,
                        unsigned char *pInputBuffer, unsigned char *pOutputRgb){

    if (!pInputBuffer|| !pOutputRgb) {
        return;
    }

    unsigned char *yuyv = pInputBuffer;
    int z = 0 , i = 0, j = 0;

    for(i = 0 ; i < tInputHeight; i++) //宽度的像素点数
    {
        for (j = 0; j < tInputWidth; j++) //长度的像素点数
        {
            int r, g, b;
            int y, u, v;
            //short rgb;

            if (!z)
                    y = yuyv[0] << 8;
            else
                    y = yuyv[2] << 8;
            u = yuyv[1] - 128;
            v = yuyv[3] - 128;

            r = (y + (359 * v)) >> 8;
            g = (y - (88 * u) - (183 * v)) >> 8;
            b = (y + (454 * u)) >> 8;

            r = (r > 255) ? 255 : ((r < 0) ? 0 : r); // RGB的范围为0~255，0为最弱，255为最亮
            g = (g > 255) ? 255 : ((g < 0) ? 0 : g);
            b = (b > 255) ? 255 : ((b < 0) ? 0 : b);

            *pOutputRgb++=b;
            *pOutputRgb++=g;
            *pOutputRgb++=r;
            *pOutputRgb++=0xff;


            if (z++)
            {
                z = 0;
                yuyv += 4;
            }

        }
    }
}
