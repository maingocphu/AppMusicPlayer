#include "include/service/io/UARTSerialManager.h"
#include "include/utils/Logger.h"

#include <fcntl.h>      // open(), O_RDWR, O_NOCTTY
#include <unistd.h>     // read(), write(), close()
#include <termios.h>    // termios struct, cfsetispeed(), etc.
#include <cstring>      // memset()
#include <chrono>
#include <sstream>
#include <algorithm>

#include "include/service/io/LinuxSystemIO.h"

namespace Service {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

UARTSerialManager::UARTSerialManager(std::shared_ptr<Core::ISystemIO> systemIO)
    : serialFd_(-1)
    , baudRate_(Config::SERIAL_BAUD_RATE)
    , connected_(false)
    , listening_(false)
    , stopThread_(true)
    , systemIO_(systemIO ? systemIO : std::make_shared<LinuxSystemIO>())
{
    Logger::getInstance().log(Logger::Level::INFO, "UARTSerialManager created (Text Protocol)");
}

UARTSerialManager::~UARTSerialManager() {
    disconnect();
    Logger::getInstance().log(Logger::Level::INFO, "UARTSerialManager destroyed");
}

// ============================================================================
// CONNECTION MANAGEMENT
// ============================================================================

/**
 * @brief Connect to a serial port.
 * 
 * Opens the specified serial device in non-blocking mode initially,
 * then configures it to blocking read mode with timeout.
 * 
 * @param portPath Path to the serial device (e.g., "/dev/ttyUSB0").
 * @param baudRate Baud rate (default: 115200).
 * @return true if connection was successful.
 */
bool UARTSerialManager::connect(const std::string& portPath, int baudRate) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (connected_) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Already connected to: " + portPath_);
        return true;
    }

    portPath_ = portPath;
    baudRate_ = baudRate;

    // Quick check if port exists
    if (systemIO_->access(portPath.c_str(), F_OK) != 0) {
        setError("Serial port does not exist: " + portPath);
        return false;
    }

    // Open the serial port
    // O_RDWR: read/write
    // O_NOCTTY: do not become the controlling terminal
    // O_NDELAY: initial non-blocking mode
    serialFd_ = systemIO_->open(portPath.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);

    if (serialFd_ < 0) {
        setError("Cannot open serial port: " + portPath + 
                 " (errno: " + std::to_string(errno) + ")");
        return false;
    }

    // Switch to blocking mode for read()
    systemIO_->fcntl(serialFd_, F_SETFL, 0);

    // Configure the port
    if (!configurePort(baudRate)) {
        systemIO_->close(serialFd_);
        serialFd_ = -1;
        return false;
    }

    connected_ = true;
    Logger::getInstance().log(Logger::Level::INFO, 
        "Connected to " + portPath + " at " + std::to_string(baudRate) + " baud");

    return true;
}

void UARTSerialManager::disconnect() {
    // Stop the listening thread first
    stopListening();

    std::lock_guard<std::mutex> lock(mutex_);

    if (serialFd_ >= 0) {
        systemIO_->close(serialFd_);
        serialFd_ = -1;
    }

    connected_ = false;
    Logger::getInstance().log(Logger::Level::INFO, "Disconnected from serial port");
}

bool UARTSerialManager::isConnected() const {
    return connected_.load();
}

// ============================================================================
// RECEIVING [HI-01] - TEXT PROTOCOL
// ============================================================================

void UARTSerialManager::startListening() {
    if (!connected_) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Cannot start listening: not connected");
        return;
    }

    if (listening_) {
        return;
    }

    stopThread_ = false;
    listening_ = true;
    rxLineBuffer_.clear();

    // Start the data-reading thread
    listenThread_ = std::thread(&UARTSerialManager::listenLoop, this);

    Logger::getInstance().log(Logger::Level::INFO, "Started listening on serial port (Text Mode)");
}

void UARTSerialManager::stopListening() {
    stopThread_ = true;
    
    if (listenThread_.joinable()) {
        listenThread_.join();
    }

    listening_ = false;
    Logger::getInstance().log(Logger::Level::INFO, "Stopped listening on serial port");
}

void UARTSerialManager::registerCommandCallback(Core::HardwareCommandCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    commandCallback_ = std::move(callback);
    Logger::getInstance().log(Logger::Level::DEBUG, "Command callback registered");
}

// ============================================================================
// SENDING [HI-02] - TEXT PROTOCOL
// ============================================================================

bool UARTSerialManager::sendSongInfo(const std::string& title,
                                      const std::string& artist,
                                      const std::string& durationFormatted) {
    if (!connected_) {
        setError("Not connected");
        return false;
    }

    // The S32K144 board doesn't display song info — only LED status is needed
    // Keeping interface compatibility
    std::string truncTitle = truncateForLCD(title);
    std::string truncArtist = truncateForLCD(artist);
    
    // Log the info (not sent to the board under the current text protocol)
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Song info: " + truncTitle + " - " + truncArtist + " [" + durationFormatted + "]");
    
    return true;
}

bool UARTSerialManager::sendPlaybackState(Core::PlayerState state,
                                           const std::string& currentTimeFormatted) {
    if (!connected_) {
        setError("Not connected");
        return false;
    }

    // Text protocol matching S32K144 firmware
    // Board expects: STAT:PLAY, STAT:PAUSE, or STAT:STOP
    std::string stateStr;
    switch (state) {
        case Core::PlayerState::PLAYING: stateStr = "STAT:PLAY\n"; break;
        case Core::PlayerState::PAUSED:  stateStr = "STAT:PAUSE\n"; break;
        case Core::PlayerState::STOPPED: stateStr = "STAT:STOP\n"; break;
    }

    return writeString(stateStr);
}

bool UARTSerialManager::sendVolumeLevel(int volumePercent) {
    if (!connected_) {
        setError("Not connected");
        return false;
    }

    // The board doesn't need volume from Linux (volume is from the potentiometer)
    // But we can log or send if synchronization is needed
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Volume level: " + std::to_string(volumePercent) + "%");
    
    return true;
}

// ============================================================================
// ERROR HANDLING
// ============================================================================

std::string UARTSerialManager::getLastError() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return lastError_;
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================

bool UARTSerialManager::configurePort(int baudRate) {
    struct termios tty;
    memset(&tty, 0, sizeof(tty));

    // Get current terminal attributes
    if (systemIO_->tcgetattr(serialFd_, &tty) != 0) {
        setError("tcgetattr failed");
        return false;
    }

    // Set baud rate
    speed_t speed = baudRateToTermios(baudRate);
    systemIO_->cfsetospeed(&tty, speed);
    systemIO_->cfsetispeed(&tty, speed);

    // Control flags
    tty.c_cflag &= ~PARENB;         // No parity
    tty.c_cflag &= ~CSTOPB;         // 1 stop bit
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;             // 8 data bits
    tty.c_cflag &= ~CRTSCTS;        // No hardware flow control
    tty.c_cflag |= CREAD | CLOCAL;  // Enable receiver, ignore modem control

    // Local flags
    tty.c_lflag &= ~ICANON;         // Raw mode (no line buffering)
    tty.c_lflag &= ~ECHO;           // No echo
    tty.c_lflag &= ~ECHOE;
    tty.c_lflag &= ~ECHONL;
    tty.c_lflag &= ~ISIG;           // Do not process signal characters

    // Input flags
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);  // No software flow control
    tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL);

    // Output flags
    tty.c_oflag &= ~OPOST;          // Raw output
    tty.c_oflag &= ~ONLCR;

    // VMIN and VTIME for blocking read
    tty.c_cc[VMIN] = 1;             // Wait for at least 1 byte
    tty.c_cc[VTIME] = 1;            // Inter-byte timeout of 0.1s

    // Apply configuration
    if (systemIO_->tcsetattr(serialFd_, TCSANOW, &tty) != 0) {
        setError("tcsetattr failed");
        return false;
    }

    // Flush buffer
    systemIO_->tcflush(serialFd_, TCIOFLUSH);

    Logger::getInstance().log(Logger::Level::DEBUG, "Serial port configured: 8N1");
    return true;
}

int UARTSerialManager::baudRateToTermios(int baudRate) {
    switch (baudRate) {
        case 9600:   return B9600;
        case 19200:  return B19200;
        case 38400:  return B38400;
        case 57600:  return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
        case 460800: return B460800;
        default:     return B115200;
    }
}

void UARTSerialManager::listenLoop() {
    Logger::getInstance().log(Logger::Level::DEBUG, "Serial listen thread started (Text Mode)");
    
    char buffer[256];

    while (!stopThread_ && connected_) {
        // Read data from serial (blocking with timeout)
        int bytesRead = systemIO_->read(serialFd_, buffer, sizeof(buffer) - 1);

        if (bytesRead > 0) {
            // Append to the line buffer and parse complete lines
            for (int i = 0; i < bytesRead; i++) {
                char c = buffer[i];
                if (c == '\n' || c == '\r') {
                    if (!rxLineBuffer_.empty()) {
                        processTextCommand(rxLineBuffer_);
                        rxLineBuffer_.clear();
                    }
                } else if (rxLineBuffer_.size() < 63) {
                    rxLineBuffer_ += c;
                }
            }
        } else if (bytesRead < 0 && errno != EAGAIN) {
            // Read error (not a timeout)
            setError("Read error: " + std::to_string(errno));
            break;
        }

        // Yield CPU to avoid a busy loop
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    Logger::getInstance().log(Logger::Level::DEBUG, "Serial listen thread stopped");
}

void UARTSerialManager::processTextCommand(const std::string& line) {
    // Parse text commands from S32K144 board
    // Protocol:
    // CMD:NEXT      -> HardwareCommand::NEXT
    // CMD:PREV      -> HardwareCommand::PREVIOUS  
    // CMD:PLAYPAUSE -> HardwareCommand::PLAY (toggle)
    // MODE:SWITCH   -> Mode switch event
    // VOL:50        -> Set volume to 50%

    Core::HardwareCommand cmd = Core::HardwareCommand::NONE;
    int value = 0;

    Logger::getInstance().log(Logger::Level::DEBUG, "Received: " + line);

    if (line.find("CMD:NEXT") != std::string::npos) {
        cmd = Core::HardwareCommand::NEXT;
    }
    else if (line.find("CMD:PREV") != std::string::npos) {
        cmd = Core::HardwareCommand::PREVIOUS;
    }
    else if (line.find("CMD:PLAYPAUSE") != std::string::npos) {
        cmd = Core::HardwareCommand::PLAY_PAUSE;  // Toggle play/pause
    }
    else if (line.find("MODE:SWITCH") != std::string::npos) {
        // Mode switch — handle separately if needed
        Logger::getInstance().log(Logger::Level::INFO, "Mode switch requested");
        return;
    }
    else if (line.find("VOL:") != std::string::npos) {
        // Parse volume value: "VOL:50"
        size_t pos = line.find("VOL:");
        if (pos != std::string::npos) {
            try {
                value = std::stoi(line.substr(pos + 4));
                value = std::max(0, std::min(100, value));  // Clamp 0-100
                cmd = Core::HardwareCommand::VOLUME_UP;  // Re-use for set volume
            } catch (...) {
                Logger::getInstance().log(Logger::Level::WARNING, 
                    "Invalid volume format: " + line);
                return;
            }
        }
    }
    else {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Unknown command: " + line);
        return;
    }

    // Invoke the command callback
    if (commandCallback_ && cmd != Core::HardwareCommand::NONE) {
        Logger::getInstance().log(Logger::Level::INFO, 
            "Hardware command: " + line + " -> " + std::to_string(static_cast<int>(cmd)));
        commandCallback_(cmd, value);
    }
}

bool UARTSerialManager::writeString(const std::string& str) {
    std::lock_guard<std::mutex> lock(writeMutex_);

    if (serialFd_ < 0) {
        setError("Serial port not open");
        return false;
    }

    ssize_t written = systemIO_->write(serialFd_, str.c_str(), str.length());

    if (written < 0) {
        setError("Write failed: " + std::to_string(errno));
        return false;
    }

    if (static_cast<size_t>(written) != str.length()) {
        setError("Partial write: " + std::to_string(written) + "/" + 
                 std::to_string(str.length()));
        return false;
    }

    // Ensure data is flushed to the device
    systemIO_->tcdrain(serialFd_);

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Sent: " + str.substr(0, str.length() - 1));  // Remove \n for log
    return true;
}

bool UARTSerialManager::writeBytes(const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lock(writeMutex_);

    if (serialFd_ < 0) {
        setError("Serial port not open");
        return false;
    }

    ssize_t written = systemIO_->write(serialFd_, data.data(), data.size());

    if (written < 0) {
        setError("Write failed: " + std::to_string(errno));
        return false;
    }

    if (static_cast<size_t>(written) != data.size()) {
        setError("Partial write: " + std::to_string(written) + "/" + 
                 std::to_string(data.size()));
        return false;
    }

    // Ensure data is flushed to the device
    systemIO_->tcdrain(serialFd_);

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Sent " + std::to_string(data.size()) + " bytes");
    return true;
}

std::string UARTSerialManager::truncateForLCD(const std::string& text, int maxLen) {
    if (text.length() <= static_cast<size_t>(maxLen)) {
        return text;
    }
    // Truncate and append "..." [UC 6.2 A1]
    return text.substr(0, maxLen - 3) + "...";
}

void UARTSerialManager::setError(const std::string& error) {
    // Note: Do NOT lock mutex_ here - caller may already hold it
    lastError_ = error;
    Logger::getInstance().log(Logger::Level::ERROR, error);
}

} // namespace Service
