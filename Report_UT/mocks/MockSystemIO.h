#ifndef MOCK_SYSTEM_IO_H
#define MOCK_SYSTEM_IO_H

#include "core/ISystemIO.h"
#include <gmock/gmock.h>

class MockSystemIO : public Core::ISystemIO {
public:
    MOCK_METHOD(int, open, (const char* pathname, int flags), (override));
    MOCK_METHOD(int, close, (int fd), (override));
    MOCK_METHOD(ssize_t, read, (int fd, void* buf, size_t count), (override));
    MOCK_METHOD(ssize_t, write, (int fd, const void* buf, size_t count), (override));
    MOCK_METHOD(int, ioctl, (int fd, unsigned long request, void* arg), (override));
    MOCK_METHOD(int, fcntl, (int fd, int cmd, int arg), (override));
    MOCK_METHOD(int, access, (const char* pathname, int mode), (override));
    
    MOCK_METHOD(int, tcgetattr, (int fd, struct termios *termios_p), (override));
    MOCK_METHOD(int, tcsetattr, (int fd, int optional_actions, const struct termios *termios_p), (override));
    MOCK_METHOD(int, cfsetispeed, (struct termios *termios_p, speed_t speed), (override));
    MOCK_METHOD(int, cfsetospeed, (struct termios *termios_p, speed_t speed), (override));
    MOCK_METHOD(int, tcflush, (int fd, int queue_selector), (override));
    MOCK_METHOD(int, tcdrain, (int fd), (override));
};

#endif // MOCK_SYSTEM_IO_H
