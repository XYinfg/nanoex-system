#pragma once

#include <cstdint>
#include <string>
#include <chrono>

namespace nanoex {

// Type aliases for clarity and performance
using Timestamp = std::chrono::time_point<std::chrono::steady_clock>;
using TimestampNs = uint64_t;  // nanoseconds since epoch
using Price = double;
using Quantity = double;
using OrderId = uint64_t;

// Fixed-size symbol for zero-allocation performance
// Uses SSO-like optimization: stores up to 15 chars inline
struct Symbol {
    static constexpr size_t MAX_LEN = 15;
    char data[MAX_LEN + 1];  // +1 for null terminator

    constexpr Symbol() noexcept : data{} {}

    constexpr Symbol(const char* str) noexcept : data{} {
        size_t len = 0;
        while (str[len] && len < MAX_LEN) {
            data[len] = str[len];
            ++len;
        }
        data[len] = '\0';
    }

    Symbol(const std::string& str) noexcept : data{} {
        size_t len = std::min(str.length(), MAX_LEN);
        std::memcpy(data, str.c_str(), len);
        data[len] = '\0';
    }

    constexpr const char* c_str() const noexcept { return data; }
    constexpr operator const char*() const noexcept { return data; }

    std::string to_string() const { return std::string(data); }

    constexpr size_t size() const noexcept {
        size_t len = 0;
        while (len < MAX_LEN && data[len] != '\0') ++len;
        return len;
    }

    constexpr size_t length() const noexcept { return size(); }

    constexpr bool operator==(const Symbol& other) const noexcept {
        for (size_t i = 0; i <= MAX_LEN; ++i) {
            if (data[i] != other.data[i]) return false;
            if (data[i] == '\0') return true;
        }
        return true;
    }

    constexpr bool operator!=(const Symbol& other) const noexcept {
        return !(*this == other);
    }

    constexpr bool operator<(const Symbol& other) const noexcept {
        for (size_t i = 0; i <= MAX_LEN; ++i) {
            if (data[i] < other.data[i]) return true;
            if (data[i] > other.data[i]) return false;
            if (data[i] == '\0') return false;
        }
        return false;
    }

    // Comparison with const char* for convenience
    constexpr bool operator==(const char* str) const noexcept {
        size_t i = 0;
        while (i < MAX_LEN && data[i] && str[i]) {
            if (data[i] != str[i]) return false;
            ++i;
        }
        return data[i] == str[i];
    }

    constexpr bool operator!=(const char* str) const noexcept {
        return !(*this == str);
    }

    friend constexpr bool operator==(const char* str, const Symbol& sym) noexcept {
        return sym == str;
    }

    friend constexpr bool operator!=(const char* str, const Symbol& sym) noexcept {
        return sym != str;
    }
};

// Hash support for Symbol (for unordered_map if needed)
struct SymbolHash {
    constexpr size_t operator()(const Symbol& s) const noexcept {
        // FNV-1a hash
        size_t hash = 14695981039346656037ULL;
        for (size_t i = 0; i < Symbol::MAX_LEN && s.data[i]; ++i) {
            hash ^= static_cast<size_t>(s.data[i]);
            hash *= 1099511628211ULL;
        }
        return hash;
    }
};

// Side of an order/trade
enum class Side : uint8_t {
    BUY = 0,
    SELL = 1
};

// Order type
enum class OrderType : uint8_t {
    LIMIT = 0,
    MARKET = 1
};

// Order status
enum class OrderStatus : uint8_t {
    PENDING = 0,
    ACCEPTED = 1,
    PARTIAL_FILL = 2,
    FILLED = 3,
    CANCELLED = 4,
    REJECTED = 5
};

// Event types for unified event stream
enum class EventType : uint8_t {
    TRADE = 0,
    BOOK_UPDATE = 1,
    ORDER_COMMAND = 2,
    FILL = 3,
    METRICS = 4
};

// Price level in order book
struct PriceLevel {
    Price price;
    Quantity quantity;

    PriceLevel() : price(0.0), quantity(0.0) {}
    PriceLevel(Price p, Quantity q) : price(p), quantity(q) {}
};

// Helper functions
inline const char* to_string(Side side) {
    return side == Side::BUY ? "BUY" : "SELL";
}

inline const char* to_string(OrderType type) {
    switch (type) {
        case OrderType::LIMIT: return "LIMIT";
        case OrderType::MARKET: return "MARKET";
        default: return "UNKNOWN";
    }
}

inline const char* to_string(OrderStatus status) {
    switch (status) {
        case OrderStatus::PENDING: return "PENDING";
        case OrderStatus::ACCEPTED: return "ACCEPTED";
        case OrderStatus::PARTIAL_FILL: return "PARTIAL_FILL";
        case OrderStatus::FILLED: return "FILLED";
        case OrderStatus::CANCELLED: return "CANCELLED";
        case OrderStatus::REJECTED: return "REJECTED";
        default: return "UNKNOWN";
    }
}

} // namespace nanoex
