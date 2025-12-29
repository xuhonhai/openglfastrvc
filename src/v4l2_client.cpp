#include "v4l2_client.h"
#include <stdlib.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

#include <list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <iostream>
#include <stdio.h>
#include <poll.h>

#include <dlfcn.h>
#include "cmr_log.h"
#include "cmr_types.h"
#include "cmr_common.h"

#include <pthread.h>
#include <dlfcn.h>

using namespace std;
//#include "v4l2_subdevice.h"
static V4l2Client *client_;

class V4l2Adapter : public V4l2AdapterInterface {
public:
  V4l2Adapter() { std::cout << "constructor V4l2Adapter" << std::endl; }
  ~V4l2Adapter() { std::cout << "deconstructor  ~V4l2Adapter" << std::endl; }
  int open(const char *__path, int __flags) { return ::open(__path, __flags); }
  long ioctl(int fd_, unsigned long request, void *argp) {
    return ::ioctl(fd_, request, argp);
  }
  void *mmap(void *addr, size_t length, int prot, int flags, int fd,
             off_t offset) {
    return mmap(addr, length, prot, flags, fd, offset);
  }

  int munmap(void *addr, size_t length) {
      return munmap(addr, length);
  }

  int poll(struct pollfd *fds, nfds_t nfds, int timeout) {
    return poll(fds, nfds, timeout);
  }

  int close(int __flags) {
    return close(__flags);
  }
};

V4l2Client::V4l2Client(const char *name) : name_(name) { registerType(this); }

V4l2AdapterInterface *V4l2Client::createInstance() { return new V4l2Adapter(); }

V4l2AdapterInterface *V4l2Client::create() {
  if (!client_)
    client_ = new V4l2Client("V4l2Adapter");

  V4l2AdapterInterface *handler = client_->createInstance();
  handler->name_ = client_->name_.c_str();
  return handler;
}

void V4l2Client::registerType(V4l2Client *client) { client_ = client; }
