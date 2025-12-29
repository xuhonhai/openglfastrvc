#ifndef CAMERACENTER_H
#define CAMERACENTER_H

#include <QObject>
#include <QWidget>
#include "v4l2driver.h"
#include "v4l2_client.h"
#include "yuv2rgbconverter.h"

class CameraCenter: public QObject
{
    Q_OBJECT
public:
    static const int cameraWidth = 1920;
    static const int cameraHeight = 1080;
    static const int lcd_width = 2560;//实际显示屏幕的大小
    static const int lcd_height = 1440;

    CameraCenter();
    ~CameraCenter();

    static CameraCenter& instance();

    int startPreview();//开始预览
    int catchCameraData();//拿摄像头数据，并重新把缓存入队
    int releaseCamera();//退出，释放摄像头数据，申请的内存

    V4l2AdapterInterface* mUnisocV4l2handle;
    bool isCameraInitOk=false;//是否初始化成功了。
    int cameraFd=-1;//open video节点返回的。
    v4l2_buf * pv4l2buf;
    struct v4l2_buf_unit* mV4l2_buf_unit_preview;//用于预览图的缓存地址指针
    //unsigned char* mImageBit;//指向Qimage的图像数据首地址
    //QImage* mRgbPreviewImage;//这个只是方便转化rgb数据，这个不是显示控件。

    //YUV2RGBConverter *m_converter = nullptr;
private:
    int unisoc_v4l2_open(const char* name, int flag);
    int unisoc_v4l2_close(int fd);
    int unisoc_v4l2_query_capability(int fd, struct v4l2_capability* cap);
    int unisoc_v4l2_set_fmt(int fd, int width, int height, unsigned int fmt, enum v4l2_buf_type type);
    int unisoc_v4l2_set_fmt_rgb32_video_cap(int fd, int width, int height);
    struct v4l2_buf* unisoc_v4l2_require_bufs(int fd, int number_of_buf);
    int unisoc_v4l2_query_buf_info(int fd, struct v4l2_buf* v4l2_buf);
    int unisoc_v4l2_mmap(struct v4l2_buf* v4l2_buf);
    int unisoc_v4l2_munmap(struct v4l2_buf* v4l2_buf);
    int unisoc_v4l2_release_bufs(struct v4l2_buf* v4l2_buf);
    int unisoc_v4l2_stream_on(int fd);
    int unisoc_v4l2_stream_off(int fd);
    int unisoc_v4l2_qbuf(int fd, struct v4l2_buf_unit* buf);
    int unisoc_v4l2_qbuf_all(int fd, struct v4l2_buf* v4l2_buf);
    struct v4l2_buf_unit* unisoc_v4l2_dqbuf(int fd, struct v4l2_buf* v4l2_buf);
    int unisoc_v4l2_wait_stream_ready(int fd, int pollType);

    void initColorConvert();
};

#endif // CAMERACENTER_H
