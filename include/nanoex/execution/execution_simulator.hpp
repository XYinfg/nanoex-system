#pragma once

#include "nanoex/utils/types.hpp"
#include "nanoex/utils/events.hpp"
#include "nanoex/orderbook/order_book.hpp"
#include <map>
#include <functional>

namespace nanoex {

/**
 * Execution Simulator - Simulates exchange matching engine
 *
 * Features:
 * - Maintains simulated order book of our own orders
 * - Realistic fill logic based on market prices
 * - Configurable fill models (aggressive, conservative)
 * - Deterministic for backtesting
 */
class ExecutionSimulator {
public:
    enum class FillModel {
        AGGRESSIVE,     // Fill immediately if price crosses
        CONSERVATIVE,   // Only fill on trades through our level
        REALISTIC       // Partial fills based on traded volume
    };

    struct Config {
        FillModel fill_model = FillModel::REALISTIC;
        double maker_fee_bps = 1.0;   // Fee for providing liquidity
        double taker_fee_bps = 2.0;   // Fee for taking liquidity
    };

    using FillCallback = std::function<void(const FillEvent&)>;

    explicit ExecutionSimulator(Config config);

    // Submit order command
    void on_order_command(const OrderCommand& cmd);

    // Market data updates (for fill logic)
    void on_trade(const TradeEvent& trade);
    void on_book_update(const OrderBook& book);

    // Set callback for fills
    void set_fill_callback(FillCallback callback) {
        fill_callback_ = std::move(callback);
    }

    // Statistics
    uint64_t total_fills() const { return total_fills_; }
    double total_fees_paid() const { return total_fees_paid_; }

private:
    struct SimulatedOrder {
        OrderCommand command;
        Quantity remaining_qty;
        TimestampNs submit_time_ns;
        OrderStatus status;
    };

    void process_new_order(const OrderCommand& cmd);
    void process_cancel_order(const OrderCommand& cmd);
    void process_modify_order(const OrderCommand& cmd);

    void check_fills_on_trade(const TradeEvent& trade);
    void check_fills_on_book_update(const OrderBook& book);

    void generate_fill(OrderId order_id, Price fill_price, Quantity fill_qty);
    double calculate_fee(Price price, Quantity qty, bool is_maker) const;

    void emit_fill(const FillEvent& fill);

    Config config_;
    std::map<OrderId, SimulatedOrder> active_orders_;
    FillCallback fill_callback_;

    uint64_t total_fills_{0};
    double total_fees_paid_{0.0};
};

} // namespace nanoex
