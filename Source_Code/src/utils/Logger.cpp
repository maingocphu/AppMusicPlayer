/**
 * @file Logger.cpp
 * @brief Singleton logger implementation — thread-safe file and console output.
 */

#include "include/utils/Logger.h"
#include "include/core/Constants.h"

#include <iostream>
#include <ctime>
#include <vector>

Logger& Logger::getInstance(){
	// Thread-safe via C++11 static initialization guarantees
	static Logger instance;
	return instance;
}

Logger::Logger(){
	// Open the log file in append mode
	// NOTE: Config::LOG_FILE_PATH must be defined in Constants.h (e.g. "app_log.txt")
	logFile.open(Config::LOG_FILE_PATH, std::ios::out | std::ios::app);

	if(!logFile.is_open()){
		std::cerr << "[Logger] Failed to open log file: " << Config::LOG_FILE_PATH << std::endl;
	}
}

Logger::~Logger(){
	if(logFile.is_open()){
		logFile.close();
	}
}


void Logger::log(Level level, const std::string& message) {
	// Critical section: lock mutex to ensure only one thread writes at a time [NFR-05]
	std::lock_guard<std::mutex> lock(logMutex);

	std::string timestamp = getCurrentTime();
	std::string levelStr = getLevelString(level);
	std::string finalMsg = "[" + timestamp + "]" "[" + levelStr + "]" + message;

	// Write to the log file
	if (logFile.is_open()){
		logFile << finalMsg << std::endl;
	}
}

std::string Logger::getLevelString(Level Level){
	switch (Level)
	{
	case Level::INFO:		return "INFO";
	case Level::WARNING:	return "WARNING";
	case Level::ERROR:		return "ERROR";
	case Level::DEBUG:		return "DEBUG";
	default:				return "UNKNOWN";
	}
}


std::string Logger::getCurrentTime(){
	std::time_t now = std::time(nullptr);
	struct tm timeInfo;

	// Use POSIX localtime_r instead of std::localtime for thread safety on Linux
	localtime_r(&now, &timeInfo);

	char buf[20];
	std::strftime(buf, sizeof(buf),"%Y-%m-%d %H:%M:%S", &timeInfo);
	return std::string(buf);

}
