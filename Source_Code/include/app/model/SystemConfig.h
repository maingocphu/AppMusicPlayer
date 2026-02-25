#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

#include <string>
#include <mutex>
#include <vector>

namespace App {

/**
 * @brief Singleton class managing system and hardware configuration.
 *
 * Unlike AppConfig (user preferences), SystemConfig stores settings
 * related to the runtime environment and hardware that are rarely
 * changed by end users.
 */
class SystemConfig {
public:
    static SystemConfig& getInstance();

    SystemConfig(const SystemConfig&) = delete;
    SystemConfig& operator=(const SystemConfig&) = delete;

    // ===========================================
    // SERIAL PORT SETTINGS
    // ===========================================
    class SerialSettings {
    public:
        SerialSettings() : portPath_("/dev/ttyUSB0"), baudRate_(115200) {}
        SerialSettings(const std::string& port, int baud) : portPath_(port), baudRate_(baud) {}
        
        std::string getPortPath() const { return portPath_; }
        void setPortPath(const std::string& port) { portPath_ = port; }
        
        int getBaudRate() const { return baudRate_; }
        void setBaudRate(int baud) { baudRate_ = baud; }
        
    private:
        std::string portPath_;
        int baudRate_;
    };
    
    /**
     * @brief Update the serial port configuration.
     * @param settings New SerialSettings object.
     */
    void setSerialSettings(const SerialSettings& settings);

    /**
     * @brief Get the current serial port configuration.
     * @return Current SerialSettings object.
     */
    SerialSettings getSerialSettings() const;

    // ===========================================
    // AUDIO SETTINGS
    // ===========================================
    class AudioSettings {
    public:
        AudioSettings() : sampleRate_(44100), channels_(2), bufferSize_(2048), deviceName_("default") {}
        AudioSettings(int rate, int ch, int buf, const std::string& dev)
            : sampleRate_(rate), channels_(ch), bufferSize_(buf), deviceName_(dev) {}
        
        int getSampleRate() const { return sampleRate_; }
        void setSampleRate(int rate) { sampleRate_ = rate; }
        
        int getChannels() const { return channels_; }
        void setChannels(int ch) { channels_ = ch; }
        
        int getBufferSize() const { return bufferSize_; }
        void setBufferSize(int buf) { bufferSize_ = buf; }
        
        std::string getDeviceName() const { return deviceName_; }
        void setDeviceName(const std::string& dev) { deviceName_ = dev; }
        
    private:
        int sampleRate_;
        int channels_;
        int bufferSize_;
        std::string deviceName_;
    };

    /**
     * @brief Update the audio configuration.
     * @param settings New AudioSettings object.
     */
    void setAudioSettings(const AudioSettings& settings);

    /**
     * @brief Get the current audio configuration.
     * @return Current AudioSettings object.
     */
    AudioSettings getAudioSettings() const;

    // ===========================================
    // PERSISTENCE
    // ===========================================
    /**
     * @brief Load system configuration from file.
     */
    void load();

    /**
     * @brief Save system configuration to file.
     */
    void save();

private:
    SystemConfig();
    ~SystemConfig() = default;

    SerialSettings serialSettings_;
    AudioSettings audioSettings_;

    mutable std::mutex mutex_;
    std::string configFilePath_;
};

} // namespace App

#endif // SYSTEM_CONFIG_H
