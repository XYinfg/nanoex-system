#pragma once

#include "nanoex/utils/types.hpp"
#include "nanoex/utils/events.hpp"
#include <map>
#include <optional>

namespace nanoex {

/**
 * Risk Manager - Pre-trade risk checks
 *
 * Validates orders against:
 * - Position limits
 * - Notional exposure limits
 * - Order size limits
 */
class RiskManager {
public:
    struct Config {
        double max_position_long = 10.0;
        double max_position_short = -10.0;
        double max_notional = 100000.0;
        double max_order_size = 1.0;
        bool enabled = true;
    };

    struct RiskViolation {
        enum class Type {
            POSITION_LIMIT,
            NOTIONAL_LIMIT,
            ORDER_SIZE_LIMIT,
            INVALID_PRICE,
            INVALID_QUANTITY
        };

        Type type;
        std::string message;
    };

    explicit RiskManager(Config config);

    // Validate an order command
    std::optional<RiskViolation> validate_order(
        const OrderCommand& cmd,
        const Position& current_position,
        double current_price);

    // Update configuration
    void set_config(Config config) { config_ = std::move(config); }
    const Config& config() const { return config_; }

    // Enable/disable
    void set_enabled(bool enabled) { config_.enabled = enabled; }
    bool is_enabled() const { return config_.enabled; }

    // Statistics
    uint64_t orders_checked() const { return orders_checked_; }
    uint64_t orders_rejected() const { return orders_rejected_; }

private:
    bool check_position_limit(const OrderCommand& cmd, const Position& pos) const;
    bool check_notional_limit(const OrderCommand& cmd, const Position& pos) const;
    bool check_order_size_limit(const OrderCommand& cmd) const;

    Config config_;
    uint64_t orders_checked_{0};
    uint64_t orders_rejected_{0};
};

} // namespace nanoex
