#ifndef __SPRDCAMERA_SPRD_ADAPTER_HANDLER_H__
#define __SPRDCAMERA_SPRD_ADAPTER_HANDLER_H__

#include <dlfcn.h>
#include "cmr_log.h"
#include "cmr_types.h"
#include "cmr_common.h"
#include "sprd_ion.h"
#include "MemIon.h"
#include <pthread.h>
#include "sensor_drv_u.h"
#include <queue> // std::queue
#include <linux/videodev2.h>
#include <stdlib.h>
#include <time.h> // ctime
#include <stdio.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#ifdef CONFIG_CAMERA_ZOOM_FACTOR_SUPPORT_4X
#define MAX_DIGITAL_ZOOM_RATIO (4.0f)
#else
#define MAX_DIGITAL_ZOOM_RATIO (2.0f)
#endif

#define PREVIEW_BUFF_NUM 32
#define CAMERA_MIN_FPS 5
#define CAMERA_MAX_FPS 120

#define SET_PARM(h, x, y, z)                                                   \
  do {                                                                         \
    if (NULL != h && NULL != h->ops)                                           \
      h->ops->camera_set_param(x, y, z);                                       \
  } while (0)


typedef enum Camerrcode{
  CAMPARAMERR = EINVAL + 0xff,
  FMTYPERR, //set fmt type error, not support
  PIXFMTERR,    //set pix format error,not support
  PIXSIZERR,    //set pix size error, out of rang
  PIXFIELDERR,  //set pix field error, not support
  BUFFEREMPTY,
} Camerrcode_t;

typedef struct V4l2_fmt {
  char *description;
  uint32_t fmt;
} AdapterV4l2fmt;

enum preview_frame_type {
  PREVIEW_FRAME = 0,
  PREVIEW_VIDEO_FRAME,
  PREVIEW_ZSL_FRAME,
  PREVIEW_CANCELED_FRAME,
  PREVIEW_VIDEO_CANCELED_FRAME,
  PREVIEW_ZSL_CANCELED_FRAME,
  CHANNEL0_FRAME,
  CHANNEL1_FRAME,
  CHANNEL2_FRAME,
  CHANNEL3_FRAME,
  CHANNEL4_FRAME,
  PREVIEW_FRAME_TYPE_MAX
};

typedef int (*func)(void *argp, void *private_data);
struct map_io_cmd {
  unsigned int ioctl;
  func spd_do_ioctr;
};


typedef struct v4l2_camera_context {
  oem_module_t *oem_dev;
  cmr_handle oem_handle;
  unsigned int camera_id;
  unsigned int fps;
  unsigned int numerator;
  unsigned int denominator;
  unsigned int loop;
  struct v4l2_format fmt;
  double zoom_ratio;
  struct img_rect cropRegion;
  void *client_data;
  struct phySensorInfo *phyPtr;
} sprd_v4l2camera_context;

typedef struct sprd_camera_memory {
  MemIon *ion_heap;
  cmr_uint phys_addr;
  cmr_uint phys_size;
  cmr_s32 fd;
  cmr_s32 dev_fd;
  void *handle;
  void *data;
  bool busy_flag;
  bool usefully;
  cmr_int64 monoboottime;
} sprd_camera_memory_t;

struct dcam_format {
  char *name;
  uint32_t fourcc;
  int depth;
};

class UnisocV4l2AdapterImpl {
public:
  UnisocV4l2AdapterImpl(int cameraid, oem_module_t *oem_dev);
  ~UnisocV4l2AdapterImpl();
  int v4l2camera_load_lib();
  int v4l2camera_init();

  static cmr_int callback_malloc(enum camera_mem_cb_type type,
                                 cmr_u32 *size_ptr, cmr_u32 *sum_ptr,
                                 cmr_uint *phy_addr, cmr_uint *vir_addr,
                                 cmr_s32 *fd, void *private_data);

  static void v4l2camera_cb(enum camera_cb_type cb, const void *client_data,
                            enum camera_func_type func, void *parm4);

  static cmr_int callback_free(enum camera_mem_cb_type type, cmr_uint *phy_addr,
                               cmr_uint *vir_addr, cmr_s32 *fd, cmr_u32 sum,
                               void *private_data);

  int iommu_is_enabled();
  int get_preview_buffer_id_for_fd(cmr_s32 fd);
  int callback_preview_malloc(cmr_u32 size, cmr_u32 sum, cmr_uint *phy_addr,
                              cmr_uint *vir_addr, cmr_s32 *fd);
  int callback_other_malloc(enum camera_mem_cb_type type, cmr_u32 size,
                            cmr_u32 sum, cmr_uint *phy_addr, cmr_uint *vir_addr,
                            cmr_s32 *fd);
  int callback_other_free(enum camera_mem_cb_type type, cmr_uint *phy_addr,
                          cmr_uint *vir_addr, cmr_s32 *fd, cmr_u32 sum);
  int callback_previewfree(cmr_uint *phy_addr, cmr_uint *vir_addr, cmr_s32 *fd,
                           cmr_u32 sum);
  sprd_camera_memory_t *alloc_camera_mem(int buf_size, int num_bufs,
                                         uint32_t is_cache);
  void free_camera_mem(sprd_camera_memory_t *memory);
  long sprd_video_do_ioctl(int fd_, unsigned long request, void *argp);
  cmr_u32 cmr_grab_get_img_type(cmr_u32 fourcc);

  int adjust_performance_max(int *fd1, int *fd2);
  int close_adjust_performance(int *fd1, int *fd2);
  void set_high_fps_mode(void *private_data);

  static int querycap(void *argp, void *private_data);
  static int reqbufs(void *argp, void *private_data);
  static int querybuf(void *argp, void *private_data);
  static int qbuf(void *argp, void *private_data);
  static int streamon(void *argp, void *private_data);
  static int dqbuffer(void *argp, void *private_data);
  static int enumfmt(void *argp, void *private_data);
  static int getformat(void *argp, void *private_data);
  static int setformat(void *argp, void *private_data);
  static int tryformat(void *argp, void *private_data);
  static int streamoff(void *argp, void *private_data);
  static int getstandard(void *argp, void *private_data);
  static int setstandard(void *argp, void *private_data);
  static int enuminput(void *argp, void *private_data);
  static int getctrl(void *argp, void *private_data);
  static int setctrl(void *argp, void *private_data);
  static int queryctrl(void *argp, void *private_data);
  static int querymenu(void *argp, void *private_data);
  static int getoutput(void *argp, void *private_data);
  static int cropcap(void *argp, void *private_data);
  static int setcrop(void *argp, void *private_data);
  static int getcrop(void *argp, void *private_data);
  static int enumframesize(void *argp, void *private_data);
  static int enumframeintervals(void *argp, void *private_data);
  static int setparm(void *argp, void *private_data);
  static int getparm(void *argp, void *private_data);
  static int setoutput(void *argp, void *private_data);
  static int enumstandard(void *argp, void *private_data);
  static int getinput(void *argp, void *private_data);
  static int setinput(void *argp, void *private_data);
  static int setselection(void *argp, void *private_data);

  virtual int open(const char *__path, int __flags);
  virtual long ioctl(int fd_, unsigned long request, void *argp);
  virtual void *mmap(void *addr, size_t length, int prot, int flags, int fd,
                     off_t offset);
  virtual int poll(struct pollfd *fds, nfds_t nfds, int timeout);
  virtual int munmap(void *addr, size_t length);
  virtual int close(int __flags);
  int write_i2c_t(int fd_, void *reg, int count);
  int read_i2c(int fd_, cmr_u16 reg_addr);
  int getfd() {return sprdV4l2_fd;};

  struct sprd_img_get_fmt adapter_dcam_img_fmt[16];
  sprd_camera_memory_t *mFullPathDataHeap[PREVIEW_BUFF_NUM];
  sprd_camera_memory_t *mBinPathDataHeap[PREVIEW_BUFF_NUM];
  sprd_camera_memory_t *mCaptureHeap[PREVIEW_BUFF_NUM];
  sprd_camera_memory_t *mPreviewHeapReserved = NULL;
  sprd_camera_memory_t *mIspLscHeapReserved = NULL;
  sprd_camera_memory_t *mIspStatisHeapReserved = NULL;
  sprd_camera_memory_t *mIspAemHeapReserved[ISP_STATS_MAX];
  sprd_camera_memory_t *mIspAfmHeapReserved[ISP_STATS_MAX];
  sprd_camera_memory_t *mIspAflHeapReserved[ISP_STATS_MAX];
  sprd_camera_memory_t *mIspPdafHeapReserved[ISP_STATS_MAX];
  sprd_camera_memory_t *mIspBayerhistHeapReserved[ISP_STATS_MAX];
  sprd_camera_memory_t *mIspLscmHeapReserved[ISP_STATS_MAX];
  sprd_camera_memory_t *mIspYuvhistHeapReserved[ISP_STATS_MAX];
  sprd_camera_memory_t *mIsp3dnrHeapReserved[ISP_STATS_MAX];
  sprd_camera_memory_t *mIspEbdHeapReserved[ISP_STATS_MAX];
  sprd_camera_memory_t *mIspAFLHeapReserved = NULL;
  sprd_camera_memory_t *mIspFirmwareReserved = NULL;
  sprd_camera_memory_t *mIspB4awbHeapReserved[16];
  sprd_camera_memory_t *mIspRawAemHeapReserved[16];
  unsigned int v4l2camera_dump_cnt;
  int previewvalid;
  unsigned int mPreviewHeapNum;
  unsigned int mPreviewDoneqNum;
  unsigned int mBinPathDataHeapNum;
  unsigned int mCaptureHeapNum;
  int camera_num;
//  struct sensor_trim_tag *sensor_trim_info;
  struct sensor_trim_tag sort_sensor_trim_info[SENSOR_MODE_MAX];

  pthread_mutex_t mThreadLock;
  //pthread_cond_t mWakeSignal;
  sem_t mWakeSignal;
  sem_t mBufferUseSem;

  std::queue<cmr_u32> mBufferId;
  const int kISPB4awbCount;
  uint32_t mIspFirmwareReserved_cnt;
  bool ABufferReady;
  int cameraId;

private:
  int BufferCount;
  pthread_mutex_t previewlock;
  int is_iommu_enabled;
  int sprdV4l2_fd;
  cmr_int64 frame_index;

  unsigned int dump_total_count;
  bool mIsPrev;
  sprd_v4l2camera_context *cxt;
  bool mHighFpsMode;
  nsecs_t ftimestamp;
  int AvailableFistStreamIdx;

  int cpu_fd_max;
  int cpu_fd_min;

public:
  bool statusInit;

protected:
  void update_stream_info();
};
#endif
