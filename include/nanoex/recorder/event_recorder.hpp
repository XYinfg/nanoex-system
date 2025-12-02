#pragma once

#include "nanoex/utils/types.hpp"
#include "nanoex/utils/events.hpp"
#include <fstream>
#include <string>
#include <memory>
#include <atomic>

namespace nanoex {

/**
 * Event Recorder - Persists market data events to disk
 *
 * Binary format for efficient storage and replay
 */
class EventRecorder {
public:
    explicit EventRecorder(const std::string& output_path);
    ~EventRecorder();

    bool start();
    void stop();

    // Record events
    void record_trade(const TradeEvent& trade);
    void record_book_update(const BookUpdateEvent& update);

    // Statistics
    uint64_t events_recorded() const { return events_recorded_.load(); }
    uint64_t bytes_written() const { return bytes_written_.load(); }

private:
    void write_header();
    void write_event_type(EventType type);

    std::string output_path_;
    std::unique_ptr<std::ofstream> file_;
    std::atomic<bool> is_recording_{false};
    std::atomic<uint64_t> events_recorded_{0};
    std::atomic<uint64_t> bytes_written_{0};
};

} // namespace nanoex
