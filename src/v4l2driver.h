#ifndef V4L2DRIVER_H
#define V4L2DRIVER_H

#ifdef __cplusplus
extern "C"{
#endif

#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <linux/videodev2.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <poll.h>
#include <fcntl.h>

struct v4l2_buf_unit {
    int           index;
    void*         start;
    int           length;
    int           offset;
    int           req_fd;
    enum v4l2_buf_type type;
};

struct v4l2_buf {
    int camera_fd;
    int number_of_buf;
    enum v4l2_buf_type type;
    struct v4l2_buf_unit* buf;
};

int v4l2_open(const char* name, int flag);
int v4l2_close(int fd);
int v4l2_query_capability(int fd, struct v4l2_capability* cap);
int v4l2_set_fmt(int fd, int width, int height, unsigned int fmt, enum v4l2_buf_type type);
int v4l2_set_fmt_rgb32_video_cap(int fd, int width, int height);
struct v4l2_buf* v4l2_require_bufs(int fd, int number_of_buf);
int v4l2_query_buf_info(int fd, struct v4l2_buf* v4l2_buf);
int v4l2_mmap(int fd, struct v4l2_buf* v4l2_buf);
int v4l2_munmap(int fd, struct v4l2_buf* v4l2_buf);
int v4l2_release_bufs(struct v4l2_buf* v4l2_buf);
int v4l2_stream_on(int fd);
int v4l2_stream_off(int fd);
int v4l2_qbuf(int fd, struct v4l2_buf_unit* buf);
int v4l2_qbuf_all(int fd, struct v4l2_buf* v4l2_buf);
struct v4l2_buf_unit* v4l2_dqbuf(int fd, struct v4l2_buf* v4l2_buf);
int v4l2_wait_stream_ready(int fd, int pollType);

#ifdef __cplusplus
}
#endif

#endif // V4L2DRIVER
