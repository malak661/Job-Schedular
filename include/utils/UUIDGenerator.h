#pragma once
#include <string>
#include <random>
#include <sstream>
#include <iomanip>

// Generates a simple random UUID v4-like string.
// No external dependencies needed.
inline std::string generateUUID() {
    static std::random_device rd;
    static std::mt19937_64    gen(rd());
    static std::uniform_int_distribution<uint64_t> dist;

    auto rand32 = [&]() -> uint32_t {
        return static_cast<uint32_t>(dist(gen) & 0xFFFFFFFF);
    };

    std::ostringstream oss;
    oss << std::hex << std::setfill('0')
        << std::setw(8) << rand32() << '-'
        << std::setw(4) << (rand32() & 0xFFFF) << '-'
        << std::setw(4) << ((rand32() & 0x0FFF) | 0x4000) << '-'   // version 4
        << std::setw(4) << ((rand32() & 0x3FFF) | 0x8000) << '-'   // variant
        << std::setw(8) << rand32()
        << std::setw(4) << (rand32() & 0xFFFF);
    return oss.str();
}