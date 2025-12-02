#include "nanoex/risk/risk_manager.hpp"
#include "nanoex/utils/logger.hpp"
#include <cmath>

namespace nanoex {

RiskManager::RiskManager(Config config)
    : config_(std::move(config)) {
    LOG_INFO("RiskManager: Initialized with max_pos_long={}, max_pos_short={}, max_notional={}",
             config_.max_position_long, config_.max_position_short, config_.max_notional);
}

std::optional<RiskManager::RiskViolation> RiskManager::validate_order(
    const OrderCommand& cmd,
    const Position& current_position,
    double current_price) {

    orders_checked_++;

    if (!config_.enabled) {
        return std::nullopt;  // Pass all orders if risk checks disabled
    }

    // Only validate NEW orders
    if (cmd.type != OrderCommand::Type::NEW) {
        return std::nullopt;
    }

    // Basic validity checks
    if (cmd.price <= 0.0) {
        orders_rejected_++;
        return RiskViolation{
            RiskViolation::Type::INVALID_PRICE,
            "Order price must be positive"
        };
    }

    if (cmd.quantity <= 0.0) {
        orders_rejected_++;
        return RiskViolation{
            RiskViolation::Type::INVALID_QUANTITY,
            "Order quantity must be positive"
        };
    }

    // Check order size limit
    if (!check_order_size_limit(cmd)) {
        orders_rejected_++;
        return RiskViolation{
            RiskViolation::Type::ORDER_SIZE_LIMIT,
            "Order size " + std::to_string(cmd.quantity) +
            " exceeds limit " + std::to_string(config_.max_order_size)
        };
    }

    // Check position limit
    if (!check_position_limit(cmd, current_position)) {
        orders_rejected_++;
        double projected_pos = current_position.quantity +
            (cmd.side == Side::BUY ? cmd.quantity : -cmd.quantity);
        return RiskViolation{
            RiskViolation::Type::POSITION_LIMIT,
            "Order would result in position " + std::to_string(projected_pos) +
            " violating limits [" + std::to_string(config_.max_position_short) +
            ", " + std::to_string(config_.max_position_long) + "]"
        };
    }

    // Check notional limit
    if (!check_notional_limit(cmd, current_position)) {
        orders_rejected_++;
        return RiskViolation{
            RiskViolation::Type::NOTIONAL_LIMIT,
            "Order would violate notional exposure limit"
        };
    }

    return std::nullopt;  // Order passes all checks
}

bool RiskManager::check_position_limit(const OrderCommand& cmd, const Position& pos) const {
    double signed_qty = (cmd.side == Side::BUY) ? cmd.quantity : -cmd.quantity;
    double projected_position = pos.quantity + signed_qty;

    return projected_position >= config_.max_position_short &&
           projected_position <= config_.max_position_long;
}

bool RiskManager::check_notional_limit(const OrderCommand& cmd, const Position& pos) const {
    double signed_qty = (cmd.side == Side::BUY) ? cmd.quantity : -cmd.quantity;
    double projected_position = pos.quantity + signed_qty;
    double notional = std::abs(projected_position * cmd.price);

    return notional <= config_.max_notional;
}

bool RiskManager::check_order_size_limit(const OrderCommand& cmd) const {
    return cmd.quantity <= config_.max_order_size;
}

} // namespace nanoex
