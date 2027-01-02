#include "store_resident_client.hpp"

#include <cstdint>
#include <sys/socket.h>
#include <sys/time.h>

extern "C" {
int sceNetSocket(const char *, int, int, int);
int sceNetConnect(int, const void *, unsigned int);
int sceNetSend(int, const void *, std::size_t, int);
int sceNetRecv(int, void *, std::size_t, int);
int sceNetSocketClose(int);
int sceNetSetsockopt(int, int, int, const void *, unsigned int);
int sceNetInetPton(int, const char *, void *);
int sceNetHtons(int);
}

namespace homebrew_tab {
namespace {

struct SceAddress {
  std::uint8_t length = 16;
  std::uint8_t family = 2;
  std::uint16_t port = 0;
  std::uint32_t address = 0;
  std::uint16_t virtual_port = 0;
  char padding[6]{};
};

} // namespace

int Ps5StoreResidentIo::connect_loopback() {
  constexpr int port = 19179;
  const int fd = sceNetSocket("KFC Store visual", 2, 1, 6);
  if (fd < 0) return -1;
  const timeval timeout{static_cast<time_t>(timeout_seconds_), 0};
  if (sceNetSetsockopt(fd, SOL_SOCKET, SO_RCVTIMEO,
                       &timeout, sizeof(timeout)) < 0 ||
      sceNetSetsockopt(fd, SOL_SOCKET, SO_SNDTIMEO,
                       &timeout, sizeof(timeout)) < 0) {
    (void)sceNetSocketClose(fd);
    return -1;
  }
  SceAddress target;
  target.port = static_cast<std::uint16_t>(sceNetHtons(port));
  if (sceNetInetPton(2, "127.0.0.1", &target.address) < 0 ||
      sceNetConnect(fd, &target, sizeof(target)) < 0) {
    (void)sceNetSocketClose(fd);
    return -1;
  }
  return fd;
}

int Ps5StoreResidentIo::send_bytes(int fd, const void *data, std::size_t size) {
  return sceNetSend(fd, data, size, 0);
}

int Ps5StoreResidentIo::recv_bytes(int fd, void *data, std::size_t size) {
  return sceNetRecv(fd, data, size, 0);
}

void Ps5StoreResidentIo::close_socket(int fd) {
  (void)sceNetSocketClose(fd);
}

bool Ps5StoreResidentIo::set_install_reply_timeout(int fd,
                                                    unsigned seconds) {
  if (fd < 0 || seconds == 0 || seconds > 60) return false;
  const timeval timeout{static_cast<time_t>(seconds), 0};
  return sceNetSetsockopt(fd, SOL_SOCKET, SO_RCVTIMEO,
                          &timeout, sizeof(timeout)) >= 0;
}

} // namespace homebrew_tab
