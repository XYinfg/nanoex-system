#pragma once

#include "nanoex/utils/types.hpp"
#include "nanoex/utils/events.hpp"
#include "nanoex/orderbook/order_book.hpp"
#include <memory>
#include <functional>

namespace nanoex {

/**
 * Base class for trading strategies
 *
 * Strategies receive market data updates and emit order commands
 */
class StrategyBase {
public:
    using OrderCommandCallback = std::function<void(const OrderCommand&)>;

    struct Config {
        Symbol symbol;
        bool enabled = true;
    };

    explicit StrategyBase(Config config);
    virtual ~StrategyBase() = default;

    // Lifecycle
    virtual void on_start() {}
    virtual void on_stop() {}

    // Market data callbacks
    virtual void on_trade(const TradeEvent& trade) {}
    virtual void on_book_update(const OrderBook& book) = 0;

    // Fill callback
    virtual void on_fill(const FillEvent& fill);

    // Position and P&L tracking
    const Position& position() const { return position_; }
    double realized_pnl() const { return position_.realized_pnl; }
    double unrealized_pnl() const { return position_.unrealized_pnl; }
    double total_pnl() const { return position_.total_pnl(); }

    // Configuration
    const Config& config() const { return config_; }
    void set_enabled(bool enabled) { config_.enabled = enabled; }
    bool is_enabled() const { return config_.enabled; }

    // Set callback for order commands
    void set_order_callback(OrderCommandCallback callback) {
        order_callback_ = std::move(callback);
    }

protected:
    // Helper to emit orders
    void emit_order(const OrderCommand& cmd);

    // Get next order ID
    OrderId next_order_id();

    Config config_;
    Position position_;
    OrderCommandCallback order_callback_;

private:
    OrderId next_order_id_{1};
};

} // namespace nanoex
