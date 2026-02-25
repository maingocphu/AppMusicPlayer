#ifndef LINUX_SYSTEM_IO_H
#define LINUX_SYSTEM_IO_H

#include "../../core/ISystemIO.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <termios.h>

namespace Service {

class LinuxSystemIO : public Core::ISystemIO {
public:
    int open(const char* pathname, int flags) override;
    int close(int fd) override;
    ssize_t read(int fd, void* buf, size_t count) override;
    ssize_t write(int fd, const void* buf, size_t count) override;
    int ioctl(int fd, unsigned long request, void* arg) override;
    int fcntl(int fd, int cmd, int arg) override;
    int access(const char* pathname, int mode) override;
    int tcgetattr(int fd, struct termios *termios_p) override;
    int tcsetattr(int fd, int optional_actions, const struct termios *termios_p) override;
    int cfsetispeed(struct termios *termios_p, speed_t speed) override;
    int cfsetospeed(struct termios *termios_p, speed_t speed) override;
    int tcflush(int fd, int queue_selector) override;
    int tcdrain(int fd) override;
};

} // namespace Service

#endif // LINUX_SYSTEM_IO_H
