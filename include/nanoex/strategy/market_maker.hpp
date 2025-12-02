#pragma once

#include "strategy_base.hpp"
#include <map>

namespace nanoex {

/**
 * Simple market maker strategy
 *
 * Places passive quotes on both sides of the book with configurable spread
 */
class MarketMakerStrategy : public StrategyBase {
public:
    struct MMConfig : public StrategyBase::Config {
        double quote_size = 0.01;           // Size per quote
        double spread_offset_bps = 5.0;     // Offset from best bid/ask in bps
        double max_position = 1.0;          // Max abs(position)
        uint64_t quote_update_interval_ms = 100;  // How often to update quotes
    };

    explicit MarketMakerStrategy(MMConfig config);

    void on_start() override;
    void on_stop() override;
    void on_book_update(const OrderBook& book) override;
    void on_fill(const FillEvent& fill) override;

private:
    void update_quotes(const OrderBook& book);
    void cancel_all_quotes();

    bool should_quote(const OrderBook& book) const;
    std::pair<Price, Price> calculate_quote_prices(const OrderBook& book) const;

    MMConfig mm_config_;

    // Active quotes tracking
    std::map<OrderId, OrderCommand> active_bids_;
    std::map<OrderId, OrderCommand> active_asks_;

    TimestampNs last_quote_update_ns_{0};
};

} // namespace nanoex
