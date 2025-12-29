#include "cameracenter.h"
#include "log.h"
#include "colorchanger.h"
#include "v4l2_client.h"
#include "windowcenter.h"
#include "util.h"

extern QString g_cameraPath;
extern bool g_enableYuv2Rgb;//是否允许yuv转rgb32

typedef enum {
    CAM_IMG_FMT_NONE = 0,
    // planar yuv formats
    CAM_IMG_FMT_YUV420_NV21 = 0x10,
    CAM_IMG_FMT_YUV420_NV12,
    CAM_IMG_FMT_YUV420_YV12,
    CAM_IMG_FMT_YUV420_I420,
    CAM_IMG_FMT_Y8,
    CAM_IMG_FMT_YUV422P,
    // packed yuv formats
    CAM_IMG_FMT_YUYV = 0x20,
    CAM_IMG_FMT_YVYU,
    CAM_IMG_FMT_UYVY,
    CAM_IMG_FMT_VYUY,
    // raw
    CAM_IMG_FMT_BAYER_MIPI_RAW = 0x30,
    CAM_IMG_FMT_BAYER_SPRD_DCAM_RAW,
    CAM_IMG_FMT_RAW14BIT,
    CAM_IMG_FMT_DCAM_RAW14BIT,
    REMOSAIC_CAM_IMG_FMT_BAYER_MIPI_RAW,
    REMOSAIC_CAM_IMG_FMT_RAW14BIT,
    // jpeg
    CAM_IMG_FMT_JPEG = 0x40,

    CAM_IMG_FMT_MAX
} cam_img_format_t;
//调用v4l2driver.h函数实现数据获取，封装，转换
CameraCenter::CameraCenter() {
    //mRgbPreviewImage = new QImage(lcd_width, lcd_height, QImage::Format_ARGB32);

    //mImageBit = mRgbPreviewImage->bits();

    unsigned long starttime = GetTickCount();

    mUnisocV4l2handle = V4l2Client::create();

    unsigned long endtime = GetTickCount();

    log_d("fastrvc---V4l2Client::create last time=%lu.\n", (endtime-starttime));

    if (NULL == mUnisocV4l2handle) {
        log_d("fastrvc---Error,UnisocCameraDev mUnisocV4l2handle null!");
    }

    initColorConvert();
}

CameraCenter::~CameraCenter() {
    if (mUnisocV4l2handle) {
        delete mUnisocV4l2handle;
    }

    //delete mRgbPreviewImage;
}

void CameraCenter::initColorConvert() {
    //m_converter = new YUV2RGBConverter();
}

CameraCenter & CameraCenter::instance() {
    static CameraCenter cameraCenter;

    return cameraCenter;
}

/**
 * 开始预览，初始化摄像头各种
 * @brief CameraCenter::startPreview
 * @return
 */
int CameraCenter::startPreview() {
    unsigned long starttime = GetTickCount();

    isCameraInitOk = false;

    cameraFd = unisoc_v4l2_open(g_cameraPath.toLocal8Bit().constData(), 3);
    if (cameraFd < 0) {
        return -1;
    }

    struct v4l2_capability mycap;
    int ret = unisoc_v4l2_query_capability(cameraFd, &mycap);
    if (ret < 0) {
        log_d("fastrvc---v4l2_capability fail.\n");
        return -2;
    }

    if ((mycap.capabilities & V4L2_CAP_VIDEO_CAPTURE) == V4L2_CAP_VIDEO_CAPTURE) {
        log_d("fastrvc---Device supports capture.\n");
    }

    if ((mycap.capabilities & V4L2_CAP_STREAMING) == V4L2_CAP_STREAMING) {
        log_d("fastrvc---Device supports streaming.\n");
    }

    //设置摄像头宽度，高度， 输出格式等。
    ret = unisoc_v4l2_set_fmt(cameraFd,cameraWidth,cameraHeight,CAM_IMG_FMT_YUV420_NV21,V4L2_BUF_TYPE_VIDEO_CAPTURE);
    if (ret < 0) {
        log_d("fastrvc---v4l2_set_fmt fail.\n");
        return -3;
    }

    //申请缓存
    pv4l2buf = unisoc_v4l2_require_bufs(cameraFd, 4);
    if (pv4l2buf == NULL) {
        log_d("fastrvc---v4l2_require_bufs fail.\n");
        return -4;
    }

    //查询缓存
    ret = unisoc_v4l2_query_buf_info(cameraFd, pv4l2buf);
    if (ret < 0) {
        log_d("fastrvc---v4l2_query_buf_info fail.\n");
        return -5;
    }

    //内存映射
    ret = unisoc_v4l2_mmap(pv4l2buf);
    if (ret < 0) {
        log_d("fastrvc---v4l2_mmap fail.\n");
        return -6;
    }

    //开始捕获
    ret = unisoc_v4l2_stream_on(cameraFd);
    if (ret < 0) {
        log_d("fastrvc---v4l2_stream_on fail.\n");
        return -7;
    }

    //缓存加入队列
    unisoc_v4l2_qbuf_all(cameraFd, pv4l2buf);
    if (ret < 0) {
        log_d("fastrvc---v4l2_qbuf_all fail.\n");
        return -8;
    }

    unsigned long endtime = GetTickCount();

    log_d("fastrvc---startPreview last time=%lu.\n", (endtime-starttime));

    isCameraInitOk = true;


    return 0;
}

/**
 * @brief CameraCenter::catchCameraData
 * @param fd
 * @param v4l2_buf
 * @return
 */
int CameraCenter::catchCameraData() {
    if (cameraFd < 0) {
        log_d("fastrvc---catchCameraData, cameraFd<0.\n");
        return -1;
    }

    if (!pv4l2buf) {
        log_d("fastrvc---catchCameraData, pv4l2buf=null.\n");
        return -2;
    }

    if (pv4l2buf->number_of_buf <= 0) {
        log_d("fastrvc---catchCameraData, pv4l2buf->number_of_buf<=0.\n");
        return -3;
    }

    //等待数据准备好
    int ret = unisoc_v4l2_wait_stream_ready(cameraFd, 1);
    if (ret < 0) {
        log_d("fastrvc---catchCameraData, unisoc_v4l2_wait_stream_ready <0.\n");
        return -4;
    }

    //开始读数据
    mV4l2_buf_unit_preview = unisoc_v4l2_dqbuf(cameraFd, pv4l2buf);
    if (!mV4l2_buf_unit_preview) {
        log_d("fastrvc---catchCameraData, unisoc_v4l2_dqbuf,mV4l2_buf_unit_preview=null.\n");
        return -5;
    }

    //转化为rgb32
    //unsigned long starttime = GetTickCount();
    //if (g_enableYuv2Rgb) {
    //    m_converter->convertNV21ToRGBA((unsigned char*)mV4l2_buf_unit_preview->start, cameraWidth, cameraHeight, lcd_width, lcd_height, mImageBit);
    //}

    //unsigned long endttime = GetTickCount();
    //log_d("fastrvc---catchCameraData, nv21 to rgb, last time=%lu.\n", (endttime-starttime));

    //重新把出队列的缓存加入队列
    unisoc_v4l2_qbuf(cameraFd, mV4l2_buf_unit_preview);

    return 0;
}

/**
 * @brief CameraCenter::releaseCamera
 * @return
 */
int CameraCenter::releaseCamera() {
    log_d("fastrvc---releaseCamera start.\n");

    if (isCameraInitOk && cameraFd >= 0) {
        unisoc_v4l2_stream_off(cameraFd);
        unisoc_v4l2_munmap(pv4l2buf);
        unisoc_v4l2_release_bufs(pv4l2buf);
        unisoc_v4l2_close(cameraFd);

        isCameraInitOk = false;

        log_d("fastrvc---releaseCamera v4l2 end.\n");
    }

    if (mUnisocV4l2handle) {
        delete mUnisocV4l2handle;
        log_d("fastrvc---releaseCamera has delete mUnisocV4l2handle.\n");
    }

    // if (mRgbPreviewImage) {
    //     delete mRgbPreviewImage;
    //     log_d("fastrvc---releaseCamera has delete mRgbPreviewImage.\n");
    // }

    return 0;
}
//------------------------------------------------------------------------------------------------------------------------------------------
int CameraCenter::unisoc_v4l2_open(const char* name, int flag)
{
    int fd = 0;

    if(!name){
        log_d("ERR(%s):v4l2_open check parm name is null point,failed\n", __func__);
        return -1;
    }

    fd = mUnisocV4l2handle->open(name, flag);
    if(fd < 0)
    {
        log_d("ERR(%s):failed to open %s\n", __func__, name);
        return -1;
    }

    log_d("info v4l2_open(%s,%d) got fd:%d \n",name,flag,fd);
    return fd;
}

int CameraCenter::unisoc_v4l2_close(int fd)
{
    if(fd <= 0){
        log_d("ERR(%s):failed to close v4l2 dev, cause fd <= 0\n", __func__);
        return -1;
    }

    if(mUnisocV4l2handle->close(fd))
    {
        log_d("ERR(%s):failed to close v4l2 dev\n", __func__);
        return -1;
    }

    log_d("info v4l2_close(%d) success \n",fd);
    return 0;
}

/**
 * @brief v4l2_query_capability 查询设备驱动的功能
 * @param fd
 * @param cap 支持视频捕获功能V4L2_CAP_VIDEO_CAPTURE、 V4L2_CAP_STREAMING
 * @return
 */
int CameraCenter::unisoc_v4l2_query_capability(int fd, struct v4l2_capability* cap)
{
    if(fd <= 0){
        log_d("ERR(%s):v4l2_query_capability check parm fd <= 0\n", __func__);
        return -1;
    }

    if(!cap){
        log_d("ERR(%s):v4l2_query_capability check parm cap is null point,failed\n", __func__);
        return -1;
    }

    if (mUnisocV4l2handle->ioctl(fd, VIDIOC_QUERYCAP, cap) < 0)
    {
        log_d("ERR(%s):VIDIOC_QUERYCAP failed\n", __func__);
        return -1;
    }

    log_d("info v4l2_query_capability(fd:%d) success \n",fd);
    return 0;
}

/**
 * @brief v4l2_mmap 映射缓存
 * @param fd
 * @param v4l2_buf
 * @return
 */
int CameraCenter::unisoc_v4l2_mmap(struct v4l2_buf* v4l2_buf)
{
    int i;
    struct v4l2_buf_unit* buf_unit;

    if(!v4l2_buf){
        log_d("ERR(%s):v4l2_mmap check parm v4l2_buf is null point,failed\n", __func__);
        return -1;
    }

    for(i = 0; i < v4l2_buf->number_of_buf; ++i)
    {
        buf_unit = &v4l2_buf->buf[i];

        //buf_unit->start = mUnisocV4l2handle->mmap(0, buf_unit->length, PROT_READ | PROT_WRITE, MAP_SHARED,fd, buf_unit->offset);
        buf_unit->start = mmap(0, buf_unit->length, PROT_READ | PROT_WRITE, MAP_SHARED,buf_unit->req_fd, buf_unit->offset);

        if(buf_unit->start == MAP_FAILED)
        {
            log_d("ERR(%s):v4l2_mmap failed when in for i:%d\n", __func__,i);
            goto err;
        }
    }

    log_d("info v4l2_mmap success \n");
    return 0;

err:
    while(--i >= 0)
    {
        buf_unit = &v4l2_buf->buf[i];
		
		//mUnisocV4l2handle->munmap(buf_unit->start, buf_unit->length);
        munmap(buf_unit->start, buf_unit->length);
		
        buf_unit->start = NULL;
        close(buf_unit->req_fd);
    }

    return -1;
}



int CameraCenter::unisoc_v4l2_munmap(struct v4l2_buf* v4l2_buf)
{
    int i;
    struct v4l2_buf_unit* buf_unit;

    if(!v4l2_buf){
        log_d("ERR(%s):v4l2_munmap check parm v4l2_buf is null pointer,failed\n", __func__);
        return -1;
    }
    log_d("info v4l2_munmap,buffer num:%d \n",v4l2_buf->number_of_buf);
    for(i = 0; i < v4l2_buf->number_of_buf; ++i)
    {
        buf_unit = &v4l2_buf->buf[i];
        if(!buf_unit){
            log_d("ERR(%s):v4l2_munmap check i:%d buf_unit is null pointer\n", __func__,i);
            continue;
        }

        //mUnisocV4l2handle->munmap(buf_unit->start, buf_unit->length);
        munmap(buf_unit->start, buf_unit->length);

        close(buf_unit->req_fd);
        buf_unit->start = NULL;
    }

    log_d("info v4l2_munmap success \n");
    return 0;
}

/**
 * @brief v4l2_set_fmt 设置视频设备的图像格式如分辨率，像素格式
 * @param fd
 * @param width
 * @param height
 * @param fmt
 * @param type
 * @return
 */
int CameraCenter::unisoc_v4l2_set_fmt(int fd, int width, int height, unsigned int fmt, enum v4l2_buf_type type)
{
    struct v4l2_format v4l2_fmt;

    if(fd <= 0){
        log_d("ERR(%s):v4l2_set_fmt check parm fd <= 0\n", __func__);
        return -1;
    }
    log_d("info v4l2_set_fmt(fd:%d) begin, width:%d height:%d type:%d \n",fd, width,height,type);

    memset(&v4l2_fmt, 0, sizeof(struct v4l2_format));
    v4l2_fmt.type = type;//type一般是 V4L2_BUF_TYPE_VIDEO_CAPTURE

    v4l2_fmt.fmt.pix.pixelformat = fmt;
    v4l2_fmt.fmt.pix.width = width;
    v4l2_fmt.fmt.pix.height = height;
    v4l2_fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;

    if (mUnisocV4l2handle->ioctl(fd, VIDIOC_S_FMT, &v4l2_fmt) < 0)
    {
        log_d("ERR(%s):VIDIOC_S_FMT failed\n", __func__);
        return -1;
    }

    log_d("info v4l2_set_fmt(fd:%d) ok, width:%d height:%d\n",fd, v4l2_fmt.fmt.pix.width,v4l2_fmt.fmt.pix.height);

    return 0;
}

/**
 * @brief v4l2_set_fmt_rgb32_video_cap 设置视频格式rgb32
 * @param fd
 * @param width
 * @param height
 * @return
 */
int CameraCenter::unisoc_v4l2_set_fmt_rgb32_video_cap(int fd, int width, int height)
{
    return unisoc_v4l2_set_fmt(fd, width, height, CAM_IMG_FMT_YUV420_NV21, V4L2_BUF_TYPE_VIDEO_CAPTURE);
}

/**
 * @brief v4l2_require_bufs 申请缓存
 * @param fd
 * @param number_of_buf
 * @return
 */
struct v4l2_buf* CameraCenter::unisoc_v4l2_require_bufs(int fd, int number_of_buf)
{
    struct v4l2_requestbuffers req;
    struct v4l2_buf* v4l2_buf;
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    int i;

    if(fd <= 0){
        log_d("ERR(%s):v4l2_require_bufs check parm fd <= 0\n", __func__);
        return NULL;
    }

    log_d("info v4l2_require_bufs(fd:%d) begin,  number_of_buf:%d\n",fd, number_of_buf);

    memset(&req, 0, sizeof(struct v4l2_requestbuffers));
    req.count = number_of_buf;
    req.type = type;
    req.memory = V4L2_MEMORY_MMAP;

    if (mUnisocV4l2handle->ioctl(fd, VIDIOC_REQBUFS, &req) < 0)
    {
        log_d("ERR(%s):VIDIOC_REQBUFS failed\n", __func__);
        goto error_ioctl_vidioc_reufs;
    }

    //动态分配内存，注意这里分配的结构体本身的内存，不是摄像头数据内存
    v4l2_buf = (struct v4l2_buf*)malloc(sizeof(struct v4l2_buf));
    if(!v4l2_buf)
    {
        log_d("ERR(%s):after VIDIOC_REQBUFS , malloc user memory failed\n", __func__);
        goto error_malloc_v4l2_buf;
    }

    memset(v4l2_buf, 0, sizeof(struct v4l2_buf));
    v4l2_buf->camera_fd = fd;
    v4l2_buf->number_of_buf = req.count;
    v4l2_buf->buf = (struct v4l2_buf_unit*)malloc(sizeof(struct v4l2_buf_unit) * v4l2_buf->number_of_buf);
    if(!v4l2_buf->buf)
    {
        log_d("ERR(%s):after VIDIOC_REQBUFS , malloc %d v4l2_buf_unit memory failed\n", __func__,v4l2_buf->number_of_buf);
        goto error_malloc_some_v4l2_buf_unit;
    }
    v4l2_buf->type = type;

    memset(v4l2_buf->buf, 0, sizeof(struct v4l2_buf_unit) * v4l2_buf->number_of_buf);
    //正常结束
    return v4l2_buf;

error_malloc_some_v4l2_buf_unit:
    free(v4l2_buf);
error_malloc_v4l2_buf:

error_ioctl_vidioc_reufs:

    return NULL;
}

/**
 * @brief v4l2_query_buf_info
 * @param fd
 * @param v4l2_buf
 * @return
 */
int CameraCenter::unisoc_v4l2_query_buf_info(int fd, struct v4l2_buf* v4l2_buf)
{
    //使用VIDIOC_REQBUFS，我们获取了req.count个缓存，下一步通过调用VIDIOC_QUERYBUF命令来获取这些缓存的地址，
    //然后使用mmap函数转换成应用程序中的绝对地址，最后把这段缓存放入缓存队列

    struct v4l2_buffer buf;
    struct v4l2_buf_unit* buf_unit;
    int i;

    if(fd <= 0){
        log_d("ERR(%s):v4l2_query_buf_info check parm fd <= 0\n", __func__);
        return -1;
    }

    if(!v4l2_buf){
        log_d("ERR(%s):v4l2_query_buf_info check parm v4l2_buf is null pointer,failed\n", __func__);
        return -1;
    }

    for(i = 0; i < v4l2_buf->number_of_buf; ++i)
    {
        memset(&buf, 0, sizeof(struct v4l2_buffer));
        buf.type = v4l2_buf->type;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;

        if (mUnisocV4l2handle->ioctl(fd , VIDIOC_QUERYBUF, &buf) < 0)
        {
            log_d("ERR(%s):VIDIOC_QUERYBUF failed at i:%d\n", __func__,i);
            return -1;
        }

        buf_unit = &v4l2_buf->buf[i];
        buf_unit->index  = i;
        buf_unit->offset = buf.m.offset;//物理开始地址
        buf_unit->length = buf.length;//长度
        buf_unit->start = NULL;
        buf_unit->req_fd = buf.request_fd;//fd
    }

    log_d("info v4l2_query_buf_info(fd:%d) success \n",fd);

    return 0;
}

int CameraCenter::unisoc_v4l2_release_bufs(struct v4l2_buf* v4l2_buf)
{
    if(!v4l2_buf){
        log_d("ERR(%s):v4l2_release_bufs check parm v4l2_buf is null pointer,failed\n", __func__);
        return -1;
    }

    free(v4l2_buf->buf);
    free(v4l2_buf);

    return 0;
}

int CameraCenter::unisoc_v4l2_stream_on(int fd)
{
    if(fd <= 0){
        log_d("ERR(%s):v4l2_stream_on check parm fd <= 0\n", __func__);
        return -1;
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (mUnisocV4l2handle->ioctl(fd, VIDIOC_STREAMON, &type) < 0)
    {
        log_d("ERR(%s):VIDIOC_STREAMON failed\n", __func__);
        return -1;
    }

    log_d("info v4l2_stream_on(fd:%d) success \n",fd);
    return 0;
}


int CameraCenter::unisoc_v4l2_stream_off(int fd)
{
    if(fd <= 0){
        log_d("ERR(%s):v4l2_stream_on check parm fd <= 0\n", __func__);
        return -1;
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (mUnisocV4l2handle->ioctl(fd, VIDIOC_STREAMOFF, &type) < 0)
    {
        log_d("ERR(%s):VIDIOC_STREAMOFF failed\n", __func__);
        return -1;
    }
    log_d("info v4l2_stream_off(fd:%d) success \n",fd);
    return 0;
}

/**
 * @brief v4l2_qbuf 将空闲缓冲区加入可捕获视频的队列（IN队列），等待设备填充数据
 * @param fd
 * @param buf
 * @return
 */
int CameraCenter::unisoc_v4l2_qbuf(int fd, struct v4l2_buf_unit* buf)
{
    struct v4l2_buffer v4l2_buf;

    if(!buf){
        log_d("ERR(%s):v4l2_qbuf check parm buf is null pointer,failed\n", __func__);
        return -1;
    }

    memset(&v4l2_buf, 0, sizeof(struct v4l2_buffer));
    v4l2_buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    v4l2_buf.memory = V4L2_MEMORY_MMAP;
    v4l2_buf.index = buf->index;//index：缓冲区索引（需提前通过VIDIOC_QUERYBUF获取）

    //将之前申请的缓冲区放入队列
    if (mUnisocV4l2handle->ioctl(fd, VIDIOC_QBUF, &v4l2_buf) < 0)
    {
        log_d("ERR(%s):VIDIOC_QBUF failed\n", __func__);
        return -1;
    }

    return 0;
}

int CameraCenter::unisoc_v4l2_qbuf_all(int fd, struct v4l2_buf* v4l2_buf)
{
    int i;

    if(fd <= 0){
        log_d("ERR(%s):v4l2_qbuf_all check parm fd <= 0\n", __func__);
        return -1;
    }

    if(!v4l2_buf){
        log_d("ERR(%s):v4l2_qbuf_all check parm v4l2_buf is null pointer,failed\n", __func__);
        return -1;
    }

    for(i = 0; i < v4l2_buf->number_of_buf; ++i)
    {
        if(unisoc_v4l2_qbuf(fd, &v4l2_buf->buf[i])){
            log_d("ERR(%s):v4l2_qbuf failed at i:%d\n", __func__,i);
            return -1;
        }
    }

    return 0;
}

/**
 * @brief v4l2_dqbuf 用于从视频缓冲区队列中取出已捕获的视频帧
 * @param fd
 * @param v4l2_buf
 * @return
 */
struct v4l2_buf_unit* CameraCenter::unisoc_v4l2_dqbuf(int fd, struct v4l2_buf* v4l2_buf)
{
    struct v4l2_buffer buffer;

    if(fd <= 0){
        log_d("ERR(%s):v4l2_dqbuf check parm fd <= 0\n", __func__);
        return NULL;
    }

    if(!v4l2_buf){
        log_d("ERR(%s):v4l2_dqbuf check parm v4l2_buf is null pointer,failed\n", __func__);
        return NULL;
    }

    memset(&buffer, 0, sizeof(struct v4l2_buffer));
    buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buffer.memory = V4L2_MEMORY_MMAP;

    if (mUnisocV4l2handle->ioctl(fd, VIDIOC_DQBUF, &buffer) < 0)
    {
        log_d("ERR(%s):VIDIOC_DQBUF failed, dropped frame\n", __func__);
        return NULL;
    }

    return &v4l2_buf->buf[buffer.index];
}

int CameraCenter::unisoc_v4l2_wait_stream_ready(int fd, int pollType) {
    struct pollfd tFds[1];
    int ret = 0;

    if (fd <= 0) {
        return -1;
    }

    tFds[0].fd = fd;
    tFds[0].events = POLLIN;
    ret = mUnisocV4l2handle->poll(tFds, pollType, 5000);
    if (ret <= 0) {
        return -2;
    }

    return 0;
}










