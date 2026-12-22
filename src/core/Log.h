#pragma once
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <string>

namespace c18 {

inline void LogMsg(const char* fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    std::time_t t = std::time(nullptr);
    std::tm lt;
    localtime_s(&lt, &t);
    char ts[32];
    std::strftime(ts, sizeof(ts), "%H:%M:%S", &lt);

    std::printf("[%s] %s\n", ts, buf);
    static FILE* f = nullptr;
    if (!f) f = std::fopen("city18.log", "a");
    if (f) { std::fprintf(f, "[%s] %s\n", ts, buf); std::fflush(f); }
}

} // namespace c18
