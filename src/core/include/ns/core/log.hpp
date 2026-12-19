#pragma once

namespace ns::core
{

enum class LogLevel
{
    Error,
    Warning,
    Info,
    Debug
};

void log_message(LogLevel level, const char* tag, const char* fmt, ...);

} // namespace ns::core

#define NS_LOG_E(tag, ...) ::ns::core::log_message(::ns::core::LogLevel::Error, (tag), __VA_ARGS__)
#define NS_LOG_W(tag, ...) ::ns::core::log_message(::ns::core::LogLevel::Warning, (tag), __VA_ARGS__)
#define NS_LOG_I(tag, ...) ::ns::core::log_message(::ns::core::LogLevel::Info, (tag), __VA_ARGS__)
#define NS_LOG_D(tag, ...) ::ns::core::log_message(::ns::core::LogLevel::Debug, (tag), __VA_ARGS__)
