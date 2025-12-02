#include "nanoex/strategy/strategy_base.hpp"
#include "nanoex/utils/logger.hpp"

namespace nanoex {

StrategyBase::StrategyBase(Config config)
    : config_(std::move(config)),
      position_(config_.symbol) {
    LOG_INFO("Strategy: Created for symbol {}", config_.symbol);
}

void StrategyBase::on_fill(const FillEvent& fill) {
    position_.update_on_fill(fill);

    LOG_INFO("Strategy: Fill received - {} {} @ {} (pos: {}, PnL: {:.2f})",
             to_string(fill.side), fill.fill_quantity, fill.fill_price,
             position_.quantity, position_.total_pnl());
}

void StrategyBase::emit_order(const OrderCommand& cmd) {
    if (!config_.enabled) {
        LOG_DEBUG("Strategy: Order blocked (strategy disabled)");
        return;
    }

    if (order_callback_) {
        order_callback_(cmd);
    } else {
        LOG_WARN("Strategy: No order callback set");
    }
}

OrderId StrategyBase::next_order_id() {
    return next_order_id_++;
}

} // namespace nanoex
