#include "ns/core/log.hpp"

#include <cstdarg>
#include <cstdio>

#if defined(__ANDROID__)
#include <android/log.h>
#endif

namespace ns::core
{

namespace
{

#if defined(__ANDROID__)
int to_android_priority(LogLevel level)
{
    switch (level)
    {
        case LogLevel::Error:
            return ANDROID_LOG_ERROR;
        case LogLevel::Warning:
            return ANDROID_LOG_WARN;
        case LogLevel::Info:
            return ANDROID_LOG_INFO;
        case LogLevel::Debug:
            return ANDROID_LOG_DEBUG;
    }
    return ANDROID_LOG_INFO;
}
#else
const char* to_level_prefix(LogLevel level)
{
    switch (level)
    {
        case LogLevel::Error:
            return "E";
        case LogLevel::Warning:
            return "W";
        case LogLevel::Info:
            return "I";
        case LogLevel::Debug:
            return "D";
    }
    return "I";
}
#endif

} // namespace

void log_message(LogLevel level, const char* tag, const char* fmt, ...)
{
    if (tag == nullptr || fmt == nullptr)
    {
        return;
    }

    va_list args;
    va_start(args, fmt);

#if defined(__ANDROID__)
    __android_log_vprint(to_android_priority(level), tag, fmt, args);
#else
    std::fprintf(stderr, "[%s/%s] ", to_level_prefix(level), tag);
    std::vfprintf(stderr, fmt, args);
    std::fprintf(stderr, "\n");
#endif

    va_end(args);
}

} // namespace ns::core
