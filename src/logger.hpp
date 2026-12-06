#pragma once

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string_view>
#include <thread>



enum class LogLevel 
{
    Info,
    Warn,
    Error
};


//inline, damit in hpp datei stehen kann und von cpp dateien eingebunden werden kann
inline void log_msg(LogLevel level, std::string_view message)
{
    //timestamp
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);

    std::tm local_tm{};

    #ifdef _WIN32
        localtime_s(&local_tm, &now_time); //Windows, DataRace safe function, because multi threads
    #else
        localtime_r(&now_time, &local_tm); //Linux, macOS
    #endif

    std::string_view level_str = "INFO ";
    if (level == LogLevel::Warn) level_str = "Warn ";
    if (level == LogLevel::Error) level_str = "Error ";

    std::ostringstream oss;
    oss << '[' << std::put_time(&local_tm, "%H:%M:%S") << "] "
        << '[' << level_str << "] "
        << "[Thread " << std::this_thread::get_id() << "] "
        << message << '\n';


    std::string formatted = oss.str();

    //mutex only for output
    static std::mutex log_mutex;
    std::lock_guard<std::mutex> lock(log_mutex);

    if (level == LogLevel::Error)
    {
        std::cerr << formatted;
    }
    else
    {
        std::cout << formatted;
    }
}


//short form
inline void log_info(std::string_view msg) { log_msg(LogLevel::Info, msg); }
inline void log_warn(std::string_view msg) { log_msg(LogLevel::Warn, msg); }
inline void log_error(std::string_view msg) { log_msg(LogLevel::Error, msg); }