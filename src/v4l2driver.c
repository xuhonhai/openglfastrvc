#include "v4l2driver.h"

//负责摄像头v4l2的相关接口

static int get_pixel_depth(unsigned int fmt)
{
    int depth = 0;

    switch (fmt)
    {
    case V4L2_PIX_FMT_NV12:
    case V4L2_PIX_FMT_NV21:
    case V4L2_PIX_FMT_YUV420:
    case V4L2_PIX_FMT_YVU420:
        depth = 12;
        break;

    case V4L2_PIX_FMT_RGB565:
    case V4L2_PIX_FMT_YUYV:
    case V4L2_PIX_FMT_YVYU:
    case V4L2_PIX_FMT_UYVY:
    case V4L2_PIX_FMT_VYUY:
    case V4L2_PIX_FMT_NV16:
    case V4L2_PIX_FMT_NV61:
    case V4L2_PIX_FMT_YUV422P:
        depth = 16;
        break;

    case V4L2_PIX_FMT_RGB32:
        depth = 32;
        break;
    }

    return depth;
}

int v4l2_open(const char* name, int flag)
{
    int fd = 0;

    if(!name){
        printf("ERR(%s):v4l2_open check parm name is null point,failed\n", __func__);
        return -1;
    }

    fd = open(name, flag);
    if(fd < 0)
    {
        printf("ERR(%s):failed to open %s\n", __func__, name);
        return -1;
    }

    printf("info v4l2_open(%s,%d) got fd:%d \n",name,flag,fd);
    return fd;
}

int v4l2_close(int fd)
{
    if(fd <= 0){
        printf("ERR(%s):failed to close v4l2 dev, cause fd <= 0\n", __func__);
        return -1;
    }

    if(close(fd))
    {
        printf("ERR(%s):failed to close v4l2 dev\n", __func__);
        return -1;
    }

    printf("info v4l2_close(%d) success \n",fd);
    return 0;
}

/**
 * @brief v4l2_query_capability 查询设备驱动的功能
 * @param fd
 * @param cap 支持视频捕获功能V4L2_CAP_VIDEO_CAPTURE、 V4L2_CAP_STREAMING
 * @return
 */
int v4l2_query_capability(int fd, struct v4l2_capability* cap)
{
    if(fd <= 0){
        printf("ERR(%s):v4l2_query_capability check parm fd <= 0\n", __func__);
        return -1;
    }

    if(!cap){
        printf("ERR(%s):v4l2_query_capability check parm cap is null point,failed\n", __func__);
        return -1;
    }

    if (ioctl(fd, VIDIOC_QUERYCAP, cap) < 0)
    {
        printf("ERR(%s):VIDIOC_QUERYCAP failed\n", __func__);
        return -1;
    }

    printf("info v4l2_query_capability(fd:%d) success \n",fd);
    return 0;
}

/**
 * @brief v4l2_mmap 映射缓存
 * @param fd
 * @param v4l2_buf
 * @return
 */
int v4l2_mmap(int fd, struct v4l2_buf* v4l2_buf)
{
    int i;
    struct v4l2_buf_unit* buf_unit;

    if(fd <= 0){
        printf("ERR(%s):v4l2_mmap check parm fd <= 0\n", __func__);
        return -1;
    }

    if(!v4l2_buf){
        printf("ERR(%s):v4l2_mmap check parm v4l2_buf is null point,failed\n", __func__);
        return -1;
    }

    for(i = 0; i < v4l2_buf->number_of_buf; ++i)
    {
        buf_unit = &v4l2_buf->buf[i];
        buf_unit->start = mmap(0, buf_unit->length, PROT_READ | PROT_WRITE, MAP_SHARED,fd, buf_unit->offset);

        if(buf_unit->start == MAP_FAILED)
        {
            printf("ERR(%s):v4l2_mmap failed when in for i:%d\n", __func__,i);
            goto err;
        }
    }

    printf("info v4l2_mmap(fd:%d) success \n",fd);
    return 0;

err:
    while(--i >= 0)
    {
        buf_unit = &v4l2_buf->buf[i];
        munmap(buf_unit->start, buf_unit->length);
        buf_unit->start = NULL;
    }

    return -1;
}



int v4l2_munmap(int fd, struct v4l2_buf* v4l2_buf)
{
    int i;
    struct v4l2_buf_unit* buf_unit;

    if(fd <= 0){
        printf("ERR(%s):v4l2_munmap check parm fd <= 0\n", __func__);
        return -1;
    }

    if(!v4l2_buf){
        printf("ERR(%s):v4l2_munmap check parm v4l2_buf is null pointer,failed\n", __func__);
        return -1;
    }
    printf("info v4l2_munmap %d buffer num:%d \n",fd,v4l2_buf->number_of_buf);
    for(i = 0; i < v4l2_buf->number_of_buf; ++i)
    {
        buf_unit = &v4l2_buf->buf[i];
        if(!buf_unit){
            printf("ERR(%s):v4l2_munmap check i:%d buf_unit is null pointer\n", __func__,i);
            continue;
        }
        munmap(buf_unit->start, buf_unit->length);
        buf_unit->start = NULL;
    }

    printf("info v4l2_munmap(fd:%d) success \n",fd);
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
int v4l2_set_fmt(int fd, int width, int height, unsigned int fmt, enum v4l2_buf_type type)
{
    struct v4l2_format v4l2_fmt;
    struct v4l2_pix_format pixfmt;

    if(fd <= 0){
        printf("ERR(%s):v4l2_set_fmt check parm fd <= 0\n", __func__);
        return -1;
    }
    printf("info v4l2_set_fmt(fd:%d) begin, width:%d height:%d type:%d \n",fd, width,height,type);

    memset(&v4l2_fmt, 0, sizeof(struct v4l2_format));
    v4l2_fmt.type = type;//type一般是 V4L2_BUF_TYPE_VIDEO_CAPTURE

    memset(&pixfmt, 0, sizeof(pixfmt));
    pixfmt.width = width;
    pixfmt.height = height;
    pixfmt.pixelformat = fmt;//CAM_IMG_FMT_YUV420_NV21
    pixfmt.sizeimage = (width * height * get_pixel_depth(fmt)) / 8;
    pixfmt.field = V4L2_FIELD_INTERLACED;
    //V4L2_FIELD_INTERLACED是LinuxVideo4Linux2（V4L2）接口中用于描述视频帧传输方式的字段，表示‌交错式传输‌（Interlaced），即视频帧由两个场（Top Field和Bottom Field）交替组成，按标准顺序传输（如NTSC标准中Bottom Field先传，其他标准Top Field先传）

    v4l2_fmt.fmt.pix = pixfmt;

    if (ioctl(fd, VIDIOC_S_FMT, &v4l2_fmt) < 0)
    {
        printf("ERR(%s):VIDIOC_S_FMT failed\n", __func__);
        return -1;
    }

    if(width != v4l2_fmt.fmt.pix.width){
        printf("ERR(%s):v4l2_set_fmt width failed \n", __func__);
    }
    if(height != v4l2_fmt.fmt.pix.height){
        printf("ERR(%s):v4l2_set_fmt width failed \n", __func__);
    }

    printf("info v4l2_set_fmt(fd:%d) ok, width:%d height:%d\n",fd, v4l2_fmt.fmt.pix.width,v4l2_fmt.fmt.pix.height);
    return 0;
}

/**
 * @brief v4l2_set_fmt_rgb32_video_cap 设置视频格式rgb32
 * @param fd
 * @param width
 * @param height
 * @return
 */
int v4l2_set_fmt_rgb32_video_cap(int fd, int width, int height)
{
    return v4l2_set_fmt(fd, width, height, V4L2_PIX_FMT_RGB32, V4L2_BUF_TYPE_VIDEO_CAPTURE);
}

/**
 * @brief v4l2_require_bufs 申请缓存
 * @param fd
 * @param number_of_buf
 * @return
 */
struct v4l2_buf* v4l2_require_bufs(int fd, int number_of_buf)
{
    struct v4l2_requestbuffers req;
    struct v4l2_buf* v4l2_buf;
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    int i;

    if(fd <= 0){
        printf("ERR(%s):v4l2_require_bufs check parm fd <= 0\n", __func__);
        return NULL;
    }

    printf("info v4l2_require_bufs(fd:%d) begin,  number_of_buf:%d\n",fd, number_of_buf);

    memset(&req, 0, sizeof(struct v4l2_requestbuffers));
    req.count = number_of_buf;
    req.type = type;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_REQBUFS, &req) < 0)
    {
        printf("ERR(%s):VIDIOC_REQBUFS failed\n", __func__);
        goto error_ioctl_vidioc_reufs;
    }

    //动态分配内存，注意这里分配的结构体本身的内存，不是摄像头数据内存
    v4l2_buf = (struct v4l2_buf*)malloc(sizeof(struct v4l2_buf));
    if(!v4l2_buf)
    {
        printf("ERR(%s):after VIDIOC_REQBUFS , malloc user memory failed\n", __func__);
        goto error_malloc_v4l2_buf;
    }

    memset(v4l2_buf, 0, sizeof(struct v4l2_buf));
    v4l2_buf->camera_fd = fd;
    v4l2_buf->number_of_buf = req.count;
    v4l2_buf->buf = (struct v4l2_buf_unit*)malloc(sizeof(struct v4l2_buf_unit) * v4l2_buf->number_of_buf);
    if(!v4l2_buf->buf)
    {
        printf("ERR(%s):after VIDIOC_REQBUFS , malloc %d v4l2_buf_unit memory failed\n", __func__,v4l2_buf->number_of_buf);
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
int v4l2_query_buf_info(int fd, struct v4l2_buf* v4l2_buf)
{
    //使用VIDIOC_REQBUFS，我们获取了req.count个缓存，下一步通过调用VIDIOC_QUERYBUF命令来获取这些缓存的地址，
    //然后使用mmap函数转换成应用程序中的绝对地址，最后把这段缓存放入缓存队列

    struct v4l2_buffer buf;
    struct v4l2_buf_unit* buf_unit;
    int i;

    if(fd <= 0){
        printf("ERR(%s):v4l2_query_buf_info check parm fd <= 0\n", __func__);
        return -1;
    }

    if(!v4l2_buf){
        printf("ERR(%s):v4l2_query_buf_info check parm v4l2_buf is null pointer,failed\n", __func__);
        return -1;
    }

    for(i = 0; i < v4l2_buf->number_of_buf; ++i)
    {
        memset(&buf, 0, sizeof(struct v4l2_buffer));
        buf.type = v4l2_buf->type;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;

        if (ioctl(fd , VIDIOC_QUERYBUF, &buf) < 0)
        {
            printf("ERR(%s):VIDIOC_QUERYBUF failed at i:%d\n", __func__,i);
            return -1;
        }

        buf_unit = &v4l2_buf->buf[i];
        buf_unit->index  = i;
        buf_unit->offset = buf.m.offset;//物理开始地址
        buf_unit->length = buf.length;//长度
        buf_unit->start = NULL;
    }

    printf("info v4l2_query_buf_info(fd:%d) success \n",fd);

    return 0;
}

int v4l2_release_bufs(struct v4l2_buf* v4l2_buf)
{
    if(!v4l2_buf){
        printf("ERR(%s):v4l2_release_bufs check parm v4l2_buf is null pointer,failed\n", __func__);
        return -1;
    }

    free(v4l2_buf->buf);
    free(v4l2_buf);

    return 0;
}

int v4l2_stream_on(int fd)
{
    if(fd <= 0){
        printf("ERR(%s):v4l2_stream_on check parm fd <= 0\n", __func__);
        return -1;
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (ioctl(fd, VIDIOC_STREAMON, &type) < 0)
    {
        printf("ERR(%s):VIDIOC_STREAMON failed\n", __func__);
        return -1;
    }

    printf("info v4l2_stream_on(fd:%d) success \n",fd);
    return 0;
}


int v4l2_stream_off(int fd)
{
    if(fd <= 0){
        printf("ERR(%s):v4l2_stream_on check parm fd <= 0\n", __func__);
        return -1;
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (ioctl(fd, VIDIOC_STREAMOFF, &type) < 0)
    {
        printf("ERR(%s):VIDIOC_STREAMOFF failed\n", __func__);
        return -1;
    }
    printf("info v4l2_stream_off(fd:%d) success \n",fd);
    return 0;
}

/**
 * @brief v4l2_qbuf 将空闲缓冲区加入可捕获视频的队列（IN队列），等待设备填充数据
 * @param fd
 * @param buf
 * @return
 */
int v4l2_qbuf(int fd, struct v4l2_buf_unit* buf)
{
    struct v4l2_buffer v4l2_buf;

    if(!buf){
        printf("ERR(%s):v4l2_qbuf check parm buf is null pointer,failed\n", __func__);
        return -1;
    }

    memset(&v4l2_buf, 0, sizeof(struct v4l2_buffer));
    v4l2_buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    v4l2_buf.memory = V4L2_MEMORY_MMAP;
    v4l2_buf.index = buf->index;//index：缓冲区索引（需提前通过VIDIOC_QUERYBUF获取）

    //将之前申请的缓冲区放入队列
    if (ioctl(fd, VIDIOC_QBUF, &v4l2_buf) < 0)
    {
        printf("ERR(%s):VIDIOC_QBUF failed\n", __func__);
        return -1;
    }

    return 0;
}

int v4l2_qbuf_all(int fd, struct v4l2_buf* v4l2_buf)
{
    int i;

    if(fd <= 0){
        printf("ERR(%s):v4l2_qbuf_all check parm fd <= 0\n", __func__);
        return -1;
    }

    if(!v4l2_buf){
        printf("ERR(%s):v4l2_qbuf_all check parm v4l2_buf is null pointer,failed\n", __func__);
        return -1;
    }

    for(i = 0; i < v4l2_buf->number_of_buf; ++i)
    {
        if(v4l2_qbuf(fd, &v4l2_buf->buf[i])){
            printf("ERR(%s):v4l2_qbuf failed at i:%d\n", __func__,i);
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
struct v4l2_buf_unit* v4l2_dqbuf(int fd, struct v4l2_buf* v4l2_buf)
{
    struct v4l2_buffer buffer;

    if(fd <= 0){
        printf("ERR(%s):v4l2_dqbuf check parm fd <= 0\n", __func__);
        return NULL;
    }

    if(!v4l2_buf){
        printf("ERR(%s):v4l2_dqbuf check parm v4l2_buf is null pointer,failed\n", __func__);
        return NULL;
    }

    memset(&buffer, 0, sizeof(struct v4l2_buffer));
    buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buffer.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_DQBUF, &buffer) < 0)
    {
        printf("ERR(%s):VIDIOC_DQBUF failed, dropped frame\n", __func__);
        return NULL;
    }

    return &v4l2_buf->buf[buffer.index];
}

int v4l2_wait_stream_ready(int fd, int pollType) {
  struct pollfd tFds[1];
  int ret = 0;

  if (fd <= 0) {
    return -1;
  }

  tFds[0].fd = fd;
  tFds[0].events = POLLIN;
  ret = poll(tFds, pollType, 5000);
  if (ret <= 0) {
    return -2;
  }

  return 0;
}


