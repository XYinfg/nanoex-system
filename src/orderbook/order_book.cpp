#include "nanoex/orderbook/order_book.hpp"
#include "nanoex/utils/logger.hpp"
#include <algorithm>
#include <cmath>

namespace nanoex {

OrderBook::OrderBook(const Symbol& symbol)
    : symbol_(symbol), last_update_ns_(0),
      cache_valid_(false) {
    bids_.reserve(100);
    asks_.reserve(100);
}

void OrderBook::on_snapshot(const BookUpdateEvent& snapshot) {
    LOG_DEBUG("OrderBook: Processing snapshot for {}", symbol_.c_str());

    // Clear existing book
    bids_.clear();
    asks_.clear();

    // Apply all bid levels
    for (auto it = snapshot.bids_begin(); it != snapshot.bids_end(); ++it) {
        if (it->quantity > 0.0) {
            bids_.emplace_back(it->price, it->quantity);
        }
    }
    // Sort bids descending
    std::sort(bids_.begin(), bids_.end(), [](const PriceLevel& a, const PriceLevel& b) {
        return a.price > b.price;
    });

    // Apply all ask levels
    for (auto it = snapshot.asks_begin(); it != snapshot.asks_end(); ++it) {
        if (it->quantity > 0.0) {
            asks_.emplace_back(it->price, it->quantity);
        }
    }
    // Sort asks ascending
    std::sort(asks_.begin(), asks_.end(), [](const PriceLevel& a, const PriceLevel& b) {
        return a.price < b.price;
    });

    last_update_ns_ = snapshot.timestamp_ns;
    cache_valid_ = false;

    if (update_callback_) {
        update_callback_(*this);
    }

    LOG_DEBUG("OrderBook: Snapshot applied - {} bid levels, {} ask levels",
              bids_.size(), asks_.size());
}

void OrderBook::on_update(const BookUpdateEvent& update) {
    // Apply bid updates
    for (auto it = update.bids_begin(); it != update.bids_end(); ++it) {
        apply_bid_update(it->price, it->quantity);
    }

    // Apply ask updates
    for (auto it = update.asks_begin(); it != update.asks_end(); ++it) {
        apply_ask_update(it->price, it->quantity);
    }

    last_update_ns_ = update.timestamp_ns;
    cache_valid_ = false;

    if (update_callback_) {
        update_callback_(*this);
    }
}

void OrderBook::apply_bid_update(Price price, Quantity quantity) {
    auto it = std::lower_bound(bids_.begin(), bids_.end(), price, 
        [](const PriceLevel& level, Price p) { return level.price > p; });

    if (it != bids_.end() && it->price == price) {
        if (quantity <= 0.0) {
            bids_.erase(it);
        } else {
            it->quantity = quantity;
        }
    } else if (quantity > 0.0) {
        bids_.insert(it, PriceLevel{price, quantity});
    }
}

void OrderBook::apply_ask_update(Price price, Quantity quantity) {
    auto it = std::lower_bound(asks_.begin(), asks_.end(), price, 
        [](const PriceLevel& level, Price p) { return level.price < p; });

    if (it != asks_.end() && it->price == price) {
        if (quantity <= 0.0) {
            asks_.erase(it);
        } else {
            it->quantity = quantity;
        }
    } else if (quantity > 0.0) {
        asks_.insert(it, PriceLevel{price, quantity});
    }
}

std::optional<PriceLevel> OrderBook::best_bid() const {
    if (bids_.empty()) {
        return std::nullopt;
    }
    return bids_.front();
}

std::optional<PriceLevel> OrderBook::best_ask() const {
    if (asks_.empty()) {
        return std::nullopt;
    }
    return asks_.front();
}

std::optional<Price> OrderBook::best_bid_price() const {
    if (bids_.empty()) {
        return std::nullopt;
    }
    return bids_.front().price;
}

std::optional<Price> OrderBook::best_ask_price() const {
    if (asks_.empty()) {
        return std::nullopt;
    }
    return asks_.front().price;
}

std::optional<double> OrderBook::mid_price() const {
    if (!cache_valid_) {
        auto bid = best_bid_price();
        auto ask = best_ask_price();

        if (bid && ask) {
            cached_mid_price_ = (*bid + *ask) / 2.0;
        } else {
            cached_mid_price_ = std::nullopt;
        }
    }

    return cached_mid_price_;
}

std::optional<double> OrderBook::spread() const {
    if (!cache_valid_) {
        auto bid = best_bid_price();
        auto ask = best_ask_price();

        if (bid && ask) {
            cached_spread_ = *ask - *bid;
        } else {
            cached_spread_ = std::nullopt;
        }
    }

    return cached_spread_;
}

std::optional<double> OrderBook::spread_bps() const {
    auto spd = spread();
    auto mid = mid_price();

    if (spd && mid && *mid > 0.0) {
        return (*spd / *mid) * 10000.0;  // basis points
    }

    return std::nullopt;
}

std::vector<PriceLevel> OrderBook::top_bids(size_t n) const {
    std::vector<PriceLevel> result;
    size_t count = std::min(n, bids_.size());
    result.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        result.push_back(bids_[i]);
    }

    return result;
}

std::vector<PriceLevel> OrderBook::top_asks(size_t n) const {
    std::vector<PriceLevel> result;
    size_t count = std::min(n, asks_.size());
    result.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        result.push_back(asks_[i]);
    }

    return result;
}

Quantity OrderBook::depth_at_bid(Price price) const {
    auto it = std::lower_bound(bids_.begin(), bids_.end(), price, 
        [](const PriceLevel& level, Price p) { return level.price > p; });
    
    if (it != bids_.end() && it->price == price) {
        return it->quantity;
    }
    return 0.0;
}

Quantity OrderBook::depth_at_ask(Price price) const {
    auto it = std::lower_bound(asks_.begin(), asks_.end(), price, 
        [](const PriceLevel& level, Price p) { return level.price < p; });

    if (it != asks_.end() && it->price == price) {
        return it->quantity;
    }
    return 0.0;
}

double OrderBook::total_bid_volume(size_t levels) const {
    double total = 0.0;
    size_t count = std::min(levels, bids_.size());

    for (size_t i = 0; i < count; ++i) {
        total += bids_[i].quantity;
    }

    return total;
}

double OrderBook::total_ask_volume(size_t levels) const {
    double total = 0.0;
    size_t count = std::min(levels, asks_.size());

    for (size_t i = 0; i < count; ++i) {
        total += asks_[i].quantity;
    }

    return total;
}

bool OrderBook::is_valid() const {
    if (bids_.empty() || asks_.empty()) {
        return false;
    }

    auto best_bid_price = bids_.front().price;
    auto best_ask_price = asks_.front().price;

    // Bid should be lower than ask
    return best_bid_price < best_ask_price;
}

void OrderBook::clear() {
    bids_.clear();
    asks_.clear();
    last_update_ns_ = 0;
    cache_valid_ = false;
    cached_mid_price_ = std::nullopt;
    cached_spread_ = std::nullopt;
}

} // namespace nanoex
