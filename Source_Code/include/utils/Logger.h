#ifndef LOGGER_H
#define LOGGER_H

#include <fstream>
#include <string>
#include <mutex>

class Logger {
public:
	enum class Level {
		INFO,
		WARNING,
		ERROR,
		DEBUG
	};

	// Ensure Singleton (non-copyable)
	Logger(const Logger&) = delete;
	void operator = (const Logger&) = delete;

	static Logger& getInstance(); // Returns the single Logger instance

	void log(Level level, const std::string& message);

private:
	Logger();
	~Logger();

	std::ofstream logFile;
	std::mutex logMutex;

    std::string getLevelString(Level level);
    std::string getCurrentTime();
};

#endif // LOGGER_H