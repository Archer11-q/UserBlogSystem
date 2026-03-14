#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <sstream>

enum LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

class Logger {
public:
    static Logger& getInstance();
    void init(const std::string& filename = "server.log");
    void log(LogLevel level, const std::string& message);
    void setLogLevel(LogLevel level);

private:
    Logger() = default;
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::ofstream logFile;
    std::mutex logMutex;
    LogLevel currentLevel = INFO;
    
    std::string getCurrentTime();
    std::string levelToString(LogLevel level);
};

#define LOG_DEBUG(msg) Logger::getInstance().log(DEBUG, msg)
#define LOG_INFO(msg) Logger::getInstance().log(INFO, msg)
#define LOG_WARNING(msg) Logger::getInstance().log(WARNING, msg)
#define LOG_ERROR(msg) Logger::getInstance().log(ERROR, msg)

#endif