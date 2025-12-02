#pragma once

#include "types.hpp"
#include <chrono>

namespace nanoex {

class TimestampUtil {
public:
    // Get current timestamp in nanoseconds since epoch
    static TimestampNs now_ns() {
        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();
        return std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count();
    }

    // Get steady clock timestamp for latency measurements
    static Timestamp steady_now() {
        return std::chrono::steady_clock::now();
    }

    // Calculate duration in nanoseconds between two steady timestamps
    static uint64_t duration_ns(Timestamp start, Timestamp end) {
        auto duration = end - start;
        return std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count();
    }

    // Calculate duration in microseconds
    static uint64_t duration_us(Timestamp start, Timestamp end) {
        auto duration = end - start;
        return std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
    }

    // Convert system timestamp to ISO string
    static std::string to_iso_string(TimestampNs ts_ns) {
        auto duration = std::chrono::nanoseconds(ts_ns);
        auto tp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            std::chrono::time_point<std::chrono::system_clock>(
                std::chrono::duration_cast<std::chrono::system_clock::duration>(duration)));
        auto time_t = std::chrono::system_clock::to_time_t(tp);

        std::tm tm;
        gmtime_r(&time_t, &tm);

        char buffer[32];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &tm);

        auto nanos = ts_ns % 1'000'000'000;
        return std::string(buffer) + "." +
               std::to_string(nanos).substr(0, 6) + "Z";
    }
};

} // namespace nanoex
