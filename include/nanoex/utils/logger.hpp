#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <memory>
#include <string>
#include <iostream>

namespace nanoex {

class Logger {
public:
    static Logger& instance() {
        static Logger logger;
        return logger;
    }

    // Initialize logger with file and console output
    void init(const std::string& log_file = "nanoex.log",
              spdlog::level::level_enum level = spdlog::level::info) {
        try {
            // Console sink with colors
            auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            console_sink->set_level(level);
            console_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%n] %v");

            // Rotating file sink (10 MB max, 3 files)
            auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                log_file, 1024 * 1024 * 10, 3);
            file_sink->set_level(spdlog::level::trace);
            file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%n] %v");

            // Create multi-sink logger
            std::vector<spdlog::sink_ptr> sinks{console_sink, file_sink};
            logger_ = std::make_shared<spdlog::logger>("nanoex", sinks.begin(), sinks.end());
            logger_->set_level(spdlog::level::trace);
            logger_->flush_on(spdlog::level::err);

            spdlog::register_logger(logger_);
            spdlog::set_default_logger(logger_);

        } catch (const spdlog::spdlog_ex& ex) {
            std::cerr << "Log initialization failed: " << ex.what() << std::endl;
        }
    }

    std::shared_ptr<spdlog::logger> get() {
        ensure_initialized();
        return logger_;
    }

    // Convenience methods
    template<typename... Args>
    void trace(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        ensure_initialized();
        logger_->trace(fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void debug(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        ensure_initialized();
        logger_->debug(fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void info(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        ensure_initialized();
        logger_->info(fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void warn(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        ensure_initialized();
        logger_->warn(fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void error(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        ensure_initialized();
        logger_->error(fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void critical(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        ensure_initialized();
        logger_->critical(fmt, std::forward<Args>(args)...);
    }

private:
    Logger() = default;

    void ensure_initialized() {
        if (!logger_) {
            // Create a default console-only logger
            auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            console_sink->set_level(spdlog::level::warn);  // Default to warn level for tests
            console_sink->set_pattern("[%^%l%$] %v");

            logger_ = std::make_shared<spdlog::logger>("nanoex", console_sink);
            logger_->set_level(spdlog::level::warn);
            spdlog::set_default_logger(logger_);
        }
    }

    std::shared_ptr<spdlog::logger> logger_;
};

// Global convenience macros
#define LOG_TRACE(...) nanoex::Logger::instance().trace(__VA_ARGS__)
#define LOG_DEBUG(...) nanoex::Logger::instance().debug(__VA_ARGS__)
#define LOG_INFO(...)  nanoex::Logger::instance().info(__VA_ARGS__)
#define LOG_WARN(...)  nanoex::Logger::instance().warn(__VA_ARGS__)
#define LOG_ERROR(...) nanoex::Logger::instance().error(__VA_ARGS__)
#define LOG_CRITICAL(...) nanoex::Logger::instance().critical(__VA_ARGS__)

} // namespace nanoex
