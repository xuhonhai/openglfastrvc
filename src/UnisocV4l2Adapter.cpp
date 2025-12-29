#define LOG_TAG "UnisocV4l2Adapter"
#include "v4l2_client.h"
#include "UnisocV4l2Adapter.h"

#define MAX_CAMERA_NUM 3
typedef struct {
    void *start;
    int fd;
    UnisocV4l2AdapterImpl *AdapterImpl;
} device_info;

class UnisocV4l2Adapter : public V4l2AdapterInterface {
public:
    UnisocV4l2Adapter():oem_dev(NULL) {
      int i = 0;
      device_info dev;
      std::cout << "\n constructor UnisocV4l2Adapter" << std::endl;
      camera_num = sensorGetPhysicalSnsNum();
      if (v4l2camera_load_lib()) {
          CMR_LOGE("err to load lib");
      }

      std::cout << "\n constructor UnisocV4l2Adapter " << __FUNCTION__ << " " << __LINE__ << std::endl;
      device.clear();

#ifdef CAMERA_START_FAST
      dev.AdapterImpl = new UnisocV4l2AdapterImpl(DEFAULT_SCAN_CAMERA_ID, oem_dev);
      CMR_LOGI("AdapterImpl id %d, %p", DEFAULT_SCAN_CAMERA_ID, dev.AdapterImpl);
      device.push_back(dev);
#endif
    }

  ~UnisocV4l2Adapter() {
    std::cout << "\n deconstructor ~UnisocV4l2Adapter" << std::endl;
    for (std::list<device_info>::iterator i =
         device.begin();
         i != device.end();) {
      if (i->AdapterImpl) {
          CMR_LOGI("AdapterImpl %p", i->AdapterImpl);
          delete i->AdapterImpl;
          i->AdapterImpl = NULL;
      }
      i = device.erase(i);
    }
    if (oem_dev) {
      if (NULL != oem_dev->dso) {
        dlclose(oem_dev->dso);
      }
      free((void *)oem_dev);
      oem_dev = NULL;
    }
  }

  int open(const char *__path, int __flags) {
    int len = 0;
    int fd = -1;
    device_info dev;
    int tmpfd = 0;
    len = strlen(__path);
    const char *id = &__path[len - 1];
    UnisocV4l2AdapterImpl *Impl = NULL;
    std::list<device_info>::iterator i =
       device.begin();

    CMR_LOGI("E, open id %d", atoi(id));
#ifdef CAMERA_START_FAST
    for (;i != device.end(); i++) {
      if (atoi(id) != DEFAULT_SCAN_CAMERA_ID &&
          i->AdapterImpl->cameraId == DEFAULT_SCAN_CAMERA_ID &&
          i->AdapterImpl->statusInit) {
        CMR_LOGD("start switch stream %d",i->AdapterImpl->getfd());
        if(i->AdapterImpl->close(i->AdapterImpl->getfd())) {
          CMR_LOGE("switch stream fail");
        } else {
          delete i->AdapterImpl;
          i->AdapterImpl = NULL;
          device.erase(i);
        }
        break;
      }
    }
#endif

    i = device.begin();
    for (;i != device.end(); i++) {
      if (atoi(id) == i->AdapterImpl->cameraId) {
        Impl = i->AdapterImpl;
        tmpfd = Impl->open(__path, __flags);
        i->fd = tmpfd;
        CMR_LOGI("AdapterImpl id %d, AdapterImpl %p, fd %d",
          atoi(id), Impl, tmpfd);
        //break;
      }
    }

    if (!Impl) {
      dev.AdapterImpl = new UnisocV4l2AdapterImpl(atoi(id), oem_dev);
      tmpfd = dev.AdapterImpl->open(__path, __flags);
      dev.fd = tmpfd;
      CMR_LOGI("AdapterImpl id %d, AdapterImpl %p, fd %d",
          atoi(id), dev.AdapterImpl, tmpfd);
      device.push_back(dev);
    }

    return tmpfd;
  }

  long ioctl(int fd_, unsigned long request, void *argp) {
    UnisocV4l2AdapterImpl *Impl = getAdapterImpl(fd_);
    CMR_LOGV("AdapterImpl %p",Impl);
    if(Impl)
        return Impl->ioctl(fd_, request, argp);
    return -1;
  }
  void *mmap(void *addr, size_t length, int prot, int flags, int fd,
             off_t offset) {
    UnisocV4l2AdapterImpl *Impl = getAdapterImpl(fd);
    CMR_LOGD("AdapterImpl %p fd %d",Impl, fd);
    if(Impl)
        return Impl->mmap(addr, length, prot, flags, fd, offset);
    return NULL;
  }

  int munmap(void *addr, size_t length) {
    UnisocV4l2AdapterImpl *Impl = NULL;
    for (std::list<device_info>::iterator i =
         device.begin();
     i != device.end(); i++) {
      if (addr == i->start) {
          Impl = i->AdapterImpl;
          break;
      }
    }
    CMR_LOGV("AdapterImpl %p",Impl);
    if(Impl)
        return Impl->munmap(addr, length);
    return -1;
  }

  int poll(struct pollfd *fds, nfds_t nfds, int timeout) {
    UnisocV4l2AdapterImpl *Impl = getAdapterImpl(fds->fd);
    CMR_LOGV("AdapterImpl %p",Impl);
    if(Impl)
        return Impl->poll(fds, nfds, timeout);
    return -1;
  }

  int close(int __flags) {
    int ret = -1;
    std::list<device_info>::iterator i = device.begin();
    for (;i != device.end(); i++) {
      if (__flags == i->fd) {
        CMR_LOGI("E, close camera id", i->AdapterImpl->cameraId);
        ret = i->AdapterImpl->close(__flags);
        delete i->AdapterImpl;
        i->AdapterImpl = NULL;
        device.erase(i);
        break;
      }
    }

#ifdef CAMERA_START_FAST
    device_info dev;
    dev.AdapterImpl = new UnisocV4l2AdapterImpl(DEFAULT_SCAN_CAMERA_ID, oem_dev);
    CMR_LOGI("AdapterImpl id %d, %p", DEFAULT_SCAN_CAMERA_ID, dev.AdapterImpl);
    device.push_back(dev);
#endif

    return ret;
  }

  int write_i2c_t(int fd_, void *reg, int count) {
    UnisocV4l2AdapterImpl *Impl = getAdapterImpl(fd_);
    CMR_LOGV("AdapterImpl %p",Impl);
    if(Impl)
        return Impl->write_i2c_t(fd_, reg, count);
    return -1;
 };

  int read_i2c(int fd_, cmr_u16 reg_addr) {
    UnisocV4l2AdapterImpl *Impl = getAdapterImpl(fd_);
    CMR_LOGV("AdapterImpl %p",Impl);
    if(Impl)
        return Impl->read_i2c(fd_, reg_addr);
    return -1;
  }

  int v4l2camera_load_lib() {
    void *handle = NULL;
    oem_module_t *omi = NULL;
    const char *sym = OEM_MODULE_INFO_SYM_AS_STR;

    if (!oem_dev) {
      oem_dev = (oem_module_t *)malloc(sizeof(oem_module_t));
      handle = dlopen(OEM_LIBRARY_PATH, RTLD_NOW);
      oem_dev->dso = handle;
      if (handle == NULL) {
        CMR_LOGE("open libcamoem failed %s",dlerror());
        goto loaderror;
      }
      /* Get the address of the struct hal_module_info. */
      omi = (oem_module_t *)dlsym(handle, sym);
      if (omi == NULL) {
        CMR_LOGE("symbol failed");
        goto loaderror;
      }
      oem_dev->ops = omi->ops;
      CMR_LOGD("loaded libcamoem handle=%p camera_init %p", handle, oem_dev->ops->camera_init);
    }
    CMR_LOGD("cxt->oem_devops %p  cxt->oem_dev->ops %p", oem_dev->ops, oem_dev->ops);
    return 0;
  loaderror:
    if (oem_dev->dso != NULL) {
      dlclose(oem_dev->dso);
    }
    free((void *)oem_dev);
    oem_dev = NULL;
    return -1;
  }

public:
  oem_module_t *oem_dev;

private:
  std::list<device_info> device;
  int camera_num;

protected:
  UnisocV4l2AdapterImpl *getAdapterImpl(int fd){
    for (std::list<device_info>::iterator i =
         device.begin();
     i != device.end(); i++) {
      if (fd == i->fd) {
        return i->AdapterImpl;
      }
    }
    return NULL;
  }
};
REGISTER_V4L2_HANDLER(UnisocV4l2Adapter);
