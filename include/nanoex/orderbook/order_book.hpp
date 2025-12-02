#pragma once

#include "nanoex/utils/types.hpp"
#include "nanoex/utils/events.hpp"
#include <vector>
#include <optional>
#include <functional>

namespace nanoex {

/**
 * High-performance L2 order book
 *
 * Features:
 * - Maintains sorted bid/ask price levels
 * - Sub-microsecond update latency
 * - Efficient top-of-book access
 * - Support for snapshots and incremental updates
 */
class OrderBook {
public:
    using BookUpdateCallback = std::function<void(const OrderBook&)>;

    explicit OrderBook(const Symbol& symbol);
    ~OrderBook() = default;

    // Process market data events
    void on_snapshot(const BookUpdateEvent& snapshot);
    void on_update(const BookUpdateEvent& update);

    // Top of book access (most common operations)
    std::optional<PriceLevel> best_bid() const;
    std::optional<PriceLevel> best_ask() const;

    std::optional<Price> best_bid_price() const;
    std::optional<Price> best_ask_price() const;

    std::optional<double> mid_price() const;
    std::optional<double> spread() const;
    std::optional<double> spread_bps() const;  // spread in basis points

    // Depth access
    const std::vector<PriceLevel>& bids() const { return bids_; }
    const std::vector<PriceLevel>& asks() const { return asks_; }

    // Get top N levels
    std::vector<PriceLevel> top_bids(size_t n) const;
    std::vector<PriceLevel> top_asks(size_t n) const;

    // Depth at price
    Quantity depth_at_bid(Price price) const;
    Quantity depth_at_ask(Price price) const;

    // Total volume within distance from mid
    double total_bid_volume(size_t levels = 10) const;
    double total_ask_volume(size_t levels = 10) const;

    // Book metrics
    bool is_valid() const;
    size_t bid_levels() const { return bids_.size(); }
    size_t ask_levels() const { return asks_.size(); }

    // State management
    void clear();
    const Symbol& symbol() const { return symbol_; }

    // Set callback for book updates (for strategy subscriptions)
    void set_update_callback(BookUpdateCallback callback) {
        update_callback_ = std::move(callback);
    }

    // Last update timestamp
    TimestampNs last_update_time() const { return last_update_ns_; }

private:
    void apply_bid_update(Price price, Quantity quantity);
    void apply_ask_update(Price price, Quantity quantity);

    Symbol symbol_;

    // Bids: descending order (highest price first)
    std::vector<PriceLevel> bids_;

    // Asks: ascending order (lowest price first)
    std::vector<PriceLevel> asks_;

    TimestampNs last_update_ns_;
    BookUpdateCallback update_callback_;

    // Cached values for performance (invalidated on update)
    mutable bool cache_valid_;
    mutable std::optional<double> cached_mid_price_;
    mutable std::optional<double> cached_spread_;
};

} // namespace nanoex
