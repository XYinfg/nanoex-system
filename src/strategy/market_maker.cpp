#include "nanoex/strategy/market_maker.hpp"
#include "nanoex/utils/logger.hpp"
#include "nanoex/utils/timestamp.hpp"
#include <cmath>

namespace nanoex {

MarketMakerStrategy::MarketMakerStrategy(MMConfig config)
    : StrategyBase(config), mm_config_(std::move(config)) {
    LOG_INFO("MarketMaker: Created with spread_offset={} bps, size={}",
             mm_config_.spread_offset_bps, mm_config_.quote_size);
}

void MarketMakerStrategy::on_start() {
    LOG_INFO("MarketMaker: Strategy started");
}

void MarketMakerStrategy::on_stop() {
    LOG_INFO("MarketMaker: Strategy stopped");
    cancel_all_quotes();
}

void MarketMakerStrategy::on_book_update(const OrderBook& book) {
    if (!is_enabled() || !book.is_valid()) {
        return;
    }

    auto now_ns = TimestampUtil::now_ns();

    // Rate limit quote updates
    if (now_ns - last_quote_update_ns_ < mm_config_.quote_update_interval_ms * 1'000'000) {
        return;
    }

    update_quotes(book);
    last_quote_update_ns_ = now_ns;
}

void MarketMakerStrategy::on_fill(const FillEvent& fill) {
    // Call base class to update position
    StrategyBase::on_fill(fill);

    // Remove from active quotes
    active_bids_.erase(fill.order_id);
    active_asks_.erase(fill.order_id);

    LOG_INFO("MarketMaker: Fill on order {} - {} {} @ {}",
             fill.order_id, to_string(fill.side),
             fill.fill_quantity, fill.fill_price);
}

bool MarketMakerStrategy::should_quote(const OrderBook& book) const {
    // Don't quote if position limit reached
    if (std::abs(position_.quantity) >= mm_config_.max_position) {
        return false;
    }

    // Don't quote if spread is too wide (market might be stressed)
    auto spread_bps = book.spread_bps();
    if (spread_bps && *spread_bps > mm_config_.spread_offset_bps * 5.0) {
        return false;
    }

    return true;
}

std::pair<Price, Price> MarketMakerStrategy::calculate_quote_prices(const OrderBook& book) const {
    auto best_bid = book.best_bid_price();
    auto best_ask = book.best_ask_price();

    if (!best_bid || !best_ask) {
        return {0.0, 0.0};
    }

    auto mid = book.mid_price();
    if (!mid) {
        return {0.0, 0.0};
    }

    // Calculate offset in price units
    double offset = *mid * (mm_config_.spread_offset_bps / 10000.0);

    // Our quotes are offset from current best bid/ask
    double our_bid = *best_bid - offset;
    double our_ask = *best_ask + offset;

    // Adjust based on position (inventory skew)
    double skew = position_.quantity / mm_config_.max_position;
    double skew_adjustment = *mid * (skew * 0.0002); // 2 bps per 100% position

    our_bid -= skew_adjustment;
    our_ask -= skew_adjustment;

    return {our_bid, our_ask};
}

void MarketMakerStrategy::update_quotes(const OrderBook& book) {
    if (!should_quote(book)) {
        cancel_all_quotes();
        return;
    }

    auto [bid_price, ask_price] = calculate_quote_prices(book);

    if (bid_price <= 0.0 || ask_price <= 0.0) {
        return;
    }

    auto now_ns = TimestampUtil::now_ns();

    // Cancel existing quotes if prices changed significantly
    // In a real system, we'd use modify orders for efficiency
    if (!active_bids_.empty() || !active_asks_.empty()) {
        cancel_all_quotes();
    }

    // Don't place bid if we're at long position limit
    if (position_.quantity < mm_config_.max_position) {
        auto bid_id = next_order_id();
        auto bid_cmd = OrderCommand::new_limit_order(
            bid_id, config_.symbol, bid_price, mm_config_.quote_size, Side::BUY, now_ns);

        active_bids_[bid_id] = bid_cmd;
        emit_order(bid_cmd);
    }

    // Don't place ask if we're at short position limit
    if (position_.quantity > -mm_config_.max_position) {
        auto ask_id = next_order_id();
        auto ask_cmd = OrderCommand::new_limit_order(
            ask_id, config_.symbol, ask_price, mm_config_.quote_size, Side::SELL, now_ns);

        active_asks_[ask_id] = ask_cmd;
        emit_order(ask_cmd);
    }

    LOG_DEBUG("MarketMaker: Updated quotes - bid={:.2f}, ask={:.2f}",
              bid_price, ask_price);
}

void MarketMakerStrategy::cancel_all_quotes() {
    auto now_ns = TimestampUtil::now_ns();

    for (const auto& [id, cmd] : active_bids_) {
        auto cancel = OrderCommand::cancel_order(id, config_.symbol, now_ns);
        emit_order(cancel);
    }

    for (const auto& [id, cmd] : active_asks_) {
        auto cancel = OrderCommand::cancel_order(id, config_.symbol, now_ns);
        emit_order(cancel);
    }

    active_bids_.clear();
    active_asks_.clear();
}

} // namespace nanoex
