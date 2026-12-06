#pragma once

#include <chrono>
#include <cstdint>
#include <ctime>
#include <string>

namespace Common {

using Nanos = int64_t;

constexpr Nanos NANOS_TO_MICROS = 1'000;
constexpr Nanos NANOS_TO_MILLIS = 1'000'000;
constexpr Nanos NANOS_TO_SECS = 1'000'000'000;

// Wandklok in nanoseconden sinds epoch. Goed genoeg voor logging en ruwe metingen;
// voor echte latency-metingen gebruiken we later rdtsc (hoofdstuk 11).
inline Nanos getCurrentNanos() noexcept {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

inline std::string getCurrentTimeStr() {
    const std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    return buf;
}

}  // namespace Common
