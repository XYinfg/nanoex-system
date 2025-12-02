#pragma once

#include "types.hpp"
#include <vector>
#include <cstring>

namespace nanoex {

// Trade event from market data feed
struct TradeEvent {
    TimestampNs timestamp_ns;
    Price price;
    Quantity quantity;
    Side side;
    Symbol symbol;

    TradeEvent()
        : timestamp_ns(0), price(0.0), quantity(0.0),
          side(Side::BUY), symbol() {}

    TradeEvent(TimestampNs ts, Price p, Quantity q, Side s, const Symbol& sym)
        : timestamp_ns(ts), price(p), quantity(q), side(s), symbol(sym) {}
};

// Book update event - represents changes to order book
// HFT Optimization: Fixed-size arrays to avoid dynamic allocation in hot path
struct BookUpdateEvent {
    static constexpr size_t MAX_LEVELS = 20;  // Typical L2 depth

    TimestampNs timestamp_ns;
    Symbol symbol;

    // Fixed-size arrays of updates (price, quantity)
    // quantity = 0 means delete this price level
    std::array<PriceLevel, MAX_LEVELS> bids;
    std::array<PriceLevel, MAX_LEVELS> asks;
    uint8_t num_bids;
    uint8_t num_asks;

    bool is_snapshot;  // true if full snapshot, false if delta update

    BookUpdateEvent()
        : timestamp_ns(0), symbol(), num_bids(0), num_asks(0), is_snapshot(false) {
        // Zero-initialize arrays
        bids.fill(PriceLevel{});
        asks.fill(PriceLevel{});
    }

    void clear() {
        num_bids = 0;
        num_asks = 0;
        is_snapshot = false;
    }

    // Add bid level (returns false if array is full)
    bool add_bid(Price price, Quantity quantity) {
        if (num_bids >= MAX_LEVELS) return false;
        bids[num_bids++] = PriceLevel{price, quantity};
        return true;
    }

    // Add ask level (returns false if array is full)
    bool add_ask(Price price, Quantity quantity) {
        if (num_asks >= MAX_LEVELS) return false;
        asks[num_asks++] = PriceLevel{price, quantity};
        return true;
    }

    // Accessors for range-based iteration
    PriceLevel* bids_begin() { return bids.data(); }
    PriceLevel* bids_end() { return bids.data() + num_bids; }
    const PriceLevel* bids_begin() const { return bids.data(); }
    const PriceLevel* bids_end() const { return bids.data() + num_bids; }

    PriceLevel* asks_begin() { return asks.data(); }
    PriceLevel* asks_end() { return asks.data() + num_asks; }
    const PriceLevel* asks_begin() const { return asks.data(); }
    const PriceLevel* asks_end() const { return asks.data() + num_asks; }
};

// Order command from strategy to execution
struct OrderCommand {
    enum class Type : uint8_t {
        NEW = 0,
        CANCEL = 1,
        MODIFY = 2
    };

    Type type;
    OrderId client_order_id;
    Symbol symbol;
    Price price;
    Quantity quantity;
    Side side;
    OrderType order_type;
    TimestampNs timestamp_ns;

    OrderCommand()
        : type(Type::NEW), client_order_id(0), symbol(),
          price(0.0), quantity(0.0), side(Side::BUY),
          order_type(OrderType::LIMIT), timestamp_ns(0) {}

    static OrderCommand new_limit_order(
        OrderId id, const Symbol& sym, Price p, Quantity q, Side s, TimestampNs ts) {
        OrderCommand cmd;
        cmd.type = Type::NEW;
        cmd.client_order_id = id;
        cmd.symbol = sym;
        cmd.price = p;
        cmd.quantity = q;
        cmd.side = s;
        cmd.order_type = OrderType::LIMIT;
        cmd.timestamp_ns = ts;
        return cmd;
    }

    static OrderCommand cancel_order(OrderId id, const Symbol& sym, TimestampNs ts) {
        OrderCommand cmd;
        cmd.type = Type::CANCEL;
        cmd.client_order_id = id;
        cmd.symbol = sym;
        cmd.timestamp_ns = ts;
        return cmd;
    }
};

// Fill event from execution simulator
struct FillEvent {
    OrderId order_id;
    Symbol symbol;
    Price fill_price;
    Quantity fill_quantity;
    Side side;
    TimestampNs timestamp_ns;

    // Remaining quantity on the order (0 if fully filled)
    Quantity remaining_quantity;

    FillEvent()
        : order_id(0), symbol(), fill_price(0.0), fill_quantity(0.0),
          side(Side::BUY), timestamp_ns(0), remaining_quantity(0.0) {}

    FillEvent(OrderId oid, const Symbol& sym, Price p, Quantity q,
              Side s, TimestampNs ts, Quantity rem)
        : order_id(oid), symbol(sym), fill_price(p), fill_quantity(q),
          side(s), timestamp_ns(ts), remaining_quantity(rem) {}

    bool is_complete() const { return remaining_quantity == 0.0; }
};

// Position tracking
struct Position {
    Symbol symbol;
    double quantity;        // Positive = long, negative = short
    double avg_entry_price;
    double realized_pnl;
    double unrealized_pnl;

    Position()
        : symbol(), quantity(0.0), avg_entry_price(0.0),
          realized_pnl(0.0), unrealized_pnl(0.0) {}

    explicit Position(const Symbol& sym)
        : symbol(sym), quantity(0.0), avg_entry_price(0.0),
          realized_pnl(0.0), unrealized_pnl(0.0) {}

    void update_on_fill(const FillEvent& fill) {
        double fill_qty = (fill.side == Side::BUY) ?
            fill.fill_quantity : -fill.fill_quantity;

        if (quantity == 0.0) {
            // Opening new position
            quantity = fill_qty;
            avg_entry_price = fill.fill_price;
        } else if ((quantity > 0 && fill_qty > 0) || (quantity < 0 && fill_qty < 0)) {
            // Adding to position
            double total_cost = quantity * avg_entry_price + fill_qty * fill.fill_price;
            quantity += fill_qty;
            avg_entry_price = (quantity != 0.0) ? total_cost / quantity : 0.0;
        } else {
            // Reducing or reversing position
            double close_qty = std::min(std::abs(fill_qty), std::abs(quantity));
            double pnl_per_unit = (fill.fill_price - avg_entry_price) *
                                  (quantity > 0 ? 1.0 : -1.0);
            realized_pnl += pnl_per_unit * close_qty;

            quantity += fill_qty;
            if (quantity == 0.0) {
                avg_entry_price = 0.0;
            } else if ((quantity > 0) != (quantity - fill_qty > 0)) {
                // Position reversed
                avg_entry_price = fill.fill_price;
            }
        }
    }

    void update_unrealized_pnl(double current_price) {
        if (quantity != 0.0) {
            unrealized_pnl = (current_price - avg_entry_price) * quantity;
        } else {
            unrealized_pnl = 0.0;
        }
    }

    double total_pnl() const {
        return realized_pnl + unrealized_pnl;
    }
};

} // namespace nanoex
