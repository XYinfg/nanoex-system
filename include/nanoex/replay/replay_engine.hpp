#pragma once

#include "nanoex/utils/types.hpp"
#include "nanoex/utils/events.hpp"
#include <string>
#include <fstream>
#include <memory>
#include <functional>

namespace nanoex {

/**
 * Replay Engine - Replays recorded events for backtesting
 */
class ReplayEngine {
public:
    using TradeCallback = std::function<void(const TradeEvent&)>;
    using BookCallback = std::function<void(const BookUpdateEvent&)>;

    explicit ReplayEngine(const std::string& input_path);
    ~ReplayEngine();

    bool open();
    void close();

    // Set callbacks
    void set_trade_callback(TradeCallback callback) {
        trade_callback_ = std::move(callback);
    }

    void set_book_callback(BookCallback callback) {
        book_callback_ = std::move(callback);
    }

    // Replay all events
    bool replay_all();

    // Replay next single event
    bool replay_next();

    // Statistics
    uint64_t events_replayed() const { return events_replayed_; }

private:
    bool read_header();
    bool read_next_event();

    std::string input_path_;
    std::unique_ptr<std::ifstream> file_;
    TradeCallback trade_callback_;
    BookCallback book_callback_;
    uint64_t events_replayed_{0};
};

} // namespace nanoex
