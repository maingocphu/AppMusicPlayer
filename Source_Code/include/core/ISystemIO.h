#ifndef I_SYSTEM_IO_H
#define I_SYSTEM_IO_H

#include <cstddef>
#include <sys/types.h>
#include <termios.h>

namespace Core {

/**
 * @brief Interface for system I/O operations (open, read, write, ioctl, etc.)
 * allows mocking for unit tests.
 */
class ISystemIO {
public:
    virtual ~ISystemIO() = default;

    virtual int open(const char* pathname, int flags) = 0;
    virtual int close(int fd) = 0;
    virtual ssize_t read(int fd, void* buf, size_t count) = 0;
    virtual ssize_t write(int fd, const void* buf, size_t count) = 0;
    virtual int ioctl(int fd, unsigned long request, void* arg) = 0;
    virtual int fcntl(int fd, int cmd, int arg) = 0;
    virtual int access(const char* pathname, int mode) = 0;
    
    // Termios specific
    virtual int tcgetattr(int fd, struct termios *termios_p) = 0;
    virtual int tcsetattr(int fd, int optional_actions, const struct termios *termios_p) = 0;
    virtual int cfsetispeed(struct termios *termios_p, speed_t speed) = 0;
    virtual int cfsetospeed(struct termios *termios_p, speed_t speed) = 0;
    virtual int tcflush(int fd, int queue_selector) = 0;
    virtual int tcdrain(int fd) = 0;
};

} // namespace Core

#endif // I_SYSTEM_IO_H
