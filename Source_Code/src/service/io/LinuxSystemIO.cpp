#include "service/io/LinuxSystemIO.h"

namespace Service {

/**
 * @brief Open a file or device.
 * @param pathname Path to the file.
 * @param flags Open flags (O_RDONLY, O_WRONLY, etc.).
 * @return File descriptor or -1 on error.
 */
int LinuxSystemIO::open(const char* pathname, int flags) {
    return ::open(pathname, flags);
}

int LinuxSystemIO::close(int fd) {
    return ::close(fd);
}

ssize_t LinuxSystemIO::read(int fd, void* buf, size_t count) {
    return ::read(fd, buf, count);
}

ssize_t LinuxSystemIO::write(int fd, const void* buf, size_t count) {
    return ::write(fd, buf, count);
}

int LinuxSystemIO::ioctl(int fd, unsigned long request, void* arg) {
    return ::ioctl(fd, request, arg);
}

int LinuxSystemIO::fcntl(int fd, int cmd, int arg) {
    return ::fcntl(fd, cmd, arg);
}

int LinuxSystemIO::access(const char* pathname, int mode) {
    return ::access(pathname, mode);
}

int LinuxSystemIO::tcgetattr(int fd, struct termios *termios_p) {
    return ::tcgetattr(fd, termios_p);
}

int LinuxSystemIO::tcsetattr(int fd, int optional_actions, const struct termios *termios_p) {
    return ::tcsetattr(fd, optional_actions, termios_p);
}

int LinuxSystemIO::cfsetispeed(struct termios *termios_p, speed_t speed) {
    return ::cfsetispeed(termios_p, speed);
}

int LinuxSystemIO::cfsetospeed(struct termios *termios_p, speed_t speed) {
    return ::cfsetospeed(termios_p, speed);
}

int LinuxSystemIO::tcflush(int fd, int queue_selector) {
    return ::tcflush(fd, queue_selector);
}

int LinuxSystemIO::tcdrain(int fd) {
    return ::tcdrain(fd);
}

} // namespace Service
