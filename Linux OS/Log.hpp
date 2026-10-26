#pragma once

#include <iostream>
#include <string>
#include <ctime>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include "Lock.hpp"
namespace LogModule
{
    // ================================
    // 日志等级
    // ================================

    enum class LogLevel
    {
        DEBUG,
        INFO,
        WARNING,
        ERROR,
        FATAL
    };

    // ================================
    // 日志等级转换
    // ================================

    inline std::string LogLevelToString(LogLevel level)
    {

        switch (level)
        {
        case LogLevel::DEBUG:
            return "DEBUG";
        case LogLevel::INFO:
            return "INFO";
        case LogLevel::WARNING:
            return "WARNING";
        case LogLevel::ERROR:
            return "ERROR";
        case LogLevel::FATAL:
            return "FATAL";
        default:
            return "UNKNOWN";
        }
    }

    // ================================
    // 当前时间格式化
    // ================================

    inline std::string GetCurrTime()
    {
        // TODO 4：
        // 使用time(nullptr)获取当前时间戳
        time_t t = time(nullptr);
        struct tm curr;
        if (localtime_r(&t, &curr) == nullptr)
        {
            throw std::runtime_error("获取本地时间失败");
        }
        char buffer[1024];
        std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
            curr.tm_year + 1900, curr.tm_mon + 1, curr.tm_mday, curr.tm_hour, curr.tm_min, curr.tm_sec);

        return buffer;
    }
    class LogStrategy
    {
    public:
        virtual ~LogStrategy() = default;

        virtual void SyncLog(const std::string& message) = 0;
    };
    class ConsoleLogStrategy : public LogStrategy
    {
    public:
        void SyncLog(const std::string& message) override
        {

            LockModule::LockGuard guard(_mutex);
            std::cerr << message << std::endl;
        }

    private:
        LockModule::Mutex _mutex;
    };
    class FileLogStrategy : public LogStrategy
    {
    public:
        explicit FileLogStrategy(
            const std::string& logpath = "./log/",
            const std::string& logfilename = "log.txt")
            : _logpath(logpath),
            _logfilename(logfilename)
        {

            if (!std::filesystem::exists(_logpath))
            {
                if (!std::filesystem::create_directories(_logpath))
                {
                    throw std::runtime_error("创建文件失败");
                }
            }
        }

        void SyncLog(const std::string& message) override
        {

            LockModule::LockGuard guard(_mutex);
            std::filesystem::path filepath =
                std::filesystem::path(_logpath) / _logfilename;
            std::ofstream out(filepath, std::ios::app);
            if (out.is_open())
            {
                out << message << std::endl;
                if (!out)
                {
                    throw std::runtime_error("写入文件失败");
                }
            }
            else
            {
                throw std::runtime_error("打开文件失败");
            }
        }

    private:
        std::string _logpath;
        std::string _logfilename;

        LockModule::Mutex _mutex;
    };
    class Logger
    {
    public:
        Logger()
        {
            UseConsoleStrategy();
        }

        void UseConsoleStrategy()
        {

            _strategy = std::make_unique<ConsoleLogStrategy>();
        }

        void UseFileStrategy()
        {

            _strategy = std::make_unique<FileLogStrategy>();
        }
        class LogMessage
        {
        public:
            LogMessage(
                LogLevel type,
                const std::string& filename,
                int line,
                Logger& logger) : _type(type),
                _curr_time(GetCurrTime()),
                _pid(getpid()),
                _filename(filename),
                _line(line),
                _logger(logger)
            {

                std::stringstream ss;

                ss << "[" << _curr_time << "]" << "[" << LogLevelToString(_type) << "]" << "[" << _pid << "]" << "[" << _filename << "]" << "[" << _line << "]" << " - ";

                _loginfo = ss.str();
            }
            template <class T>
            LogMessage& operator<<(const T& info)
            {

                std::stringstream ss;
                ss << info;
                _loginfo += ss.str();

                return *this;
            }
            ~LogMessage() noexcept
            {
                try
                {
                    if (_logger._strategy)
                    {
                        _logger._strategy->SyncLog(_loginfo);
                    }
                }
                catch (const std::exception& e)
                {
                    std::fprintf(stderr,
                        "[LOGGER ERROR] %s\n",
                        e.what());
                }
                catch (...)
                {
                    std::fputs(
                        "[LOGGER ERROR] Unknown exception\n",
                        stderr);
                }
            }

        private:
            // TODO 7：
            // 按照上表声明7个成员变量
            LogLevel _type;
            std::string _curr_time;
            pid_t _pid;
            std::string _filename;
            int _line;
            Logger& _logger;
            std::string _loginfo;
        };
        LogMessage operator()(
            LogLevel type,
            const std::string& filename,
            int line)
        {
            return LogMessage(type, filename, line, *this);
        }

    private:
        std::unique_ptr<LogStrategy> _strategy;
    };

}
namespace LogModule
{
    inline Logger logger;
}

#define LOG(type) LogModule::logger(type, __FILE__, __LINE__)