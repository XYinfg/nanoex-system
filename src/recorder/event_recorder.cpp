#include "nanoex/recorder/event_recorder.hpp"
#include "nanoex/utils/logger.hpp"
#include <cstring>

namespace nanoex {

EventRecorder::EventRecorder(const std::string& output_path)
    : output_path_(output_path) {
    LOG_INFO("EventRecorder: Created for output: {}", output_path_);
}

EventRecorder::~EventRecorder() {
    stop();
}

bool EventRecorder::start() {
    file_ = std::make_unique<std::ofstream>(output_path_, std::ios::binary);
    if (!file_->is_open()) {
        LOG_ERROR("EventRecorder: Failed to open file: {}", output_path_);
        return false;
    }

    write_header();
    is_recording_.store(true);
    LOG_INFO("EventRecorder: Started recording");
    return true;
}

void EventRecorder::stop() {
    if (is_recording_.load()) {
        is_recording_.store(false);
        if (file_) {
            file_->close();
        }
        LOG_INFO("EventRecorder: Stopped. Recorded {} events ({} bytes)",
                 events_recorded_.load(), bytes_written_.load());
    }
}

void EventRecorder::write_header() {
    // Simple header: magic number + version
    const char magic[] = "NANOEX";
    const uint32_t version = 1;

    file_->write(magic, 6);
    file_->write(reinterpret_cast<const char*>(&version), sizeof(version));

    bytes_written_.fetch_add(6 + sizeof(version));
}

void EventRecorder::write_event_type(EventType type) {
    uint8_t type_byte = static_cast<uint8_t>(type);
    file_->write(reinterpret_cast<const char*>(&type_byte), 1);
    bytes_written_.fetch_add(1);
}

void EventRecorder::record_trade(const TradeEvent& trade) {
    if (!is_recording_.load()) return;

    write_event_type(EventType::TRADE);

    file_->write(reinterpret_cast<const char*>(&trade.timestamp_ns), sizeof(trade.timestamp_ns));
    file_->write(reinterpret_cast<const char*>(&trade.price), sizeof(trade.price));
    file_->write(reinterpret_cast<const char*>(&trade.quantity), sizeof(trade.quantity));
    file_->write(reinterpret_cast<const char*>(&trade.side), sizeof(trade.side));

    uint32_t symbol_len = trade.symbol.size();
    file_->write(reinterpret_cast<const char*>(&symbol_len), sizeof(symbol_len));
    file_->write(trade.symbol.c_str(), symbol_len);

    size_t bytes = sizeof(trade.timestamp_ns) + sizeof(trade.price) +
                   sizeof(trade.quantity) + sizeof(trade.side) +
                   sizeof(symbol_len) + symbol_len;
    bytes_written_.fetch_add(bytes);
    events_recorded_.fetch_add(1);
}

void EventRecorder::record_book_update(const BookUpdateEvent& update) {
    if (!is_recording_.load()) return;

    write_event_type(EventType::BOOK_UPDATE);

    file_->write(reinterpret_cast<const char*>(&update.timestamp_ns), sizeof(update.timestamp_ns));
    file_->write(reinterpret_cast<const char*>(&update.is_snapshot), sizeof(update.is_snapshot));

    uint32_t symbol_len = update.symbol.size();
    file_->write(reinterpret_cast<const char*>(&symbol_len), sizeof(symbol_len));
    file_->write(update.symbol.c_str(), symbol_len);

    // Write bids
    uint32_t num_bids = update.num_bids;
    file_->write(reinterpret_cast<const char*>(&num_bids), sizeof(num_bids));
    for (auto it = update.bids_begin(); it != update.bids_end(); ++it) {
        file_->write(reinterpret_cast<const char*>(&it->price), sizeof(it->price));
        file_->write(reinterpret_cast<const char*>(&it->quantity), sizeof(it->quantity));
    }

    // Write asks
    uint32_t num_asks = update.num_asks;
    file_->write(reinterpret_cast<const char*>(&num_asks), sizeof(num_asks));
    for (auto it = update.asks_begin(); it != update.asks_end(); ++it) {
        file_->write(reinterpret_cast<const char*>(&it->price), sizeof(it->price));
        file_->write(reinterpret_cast<const char*>(&it->quantity), sizeof(it->quantity));
    }

    bytes_written_.fetch_add(128); // Approximate
    events_recorded_.fetch_add(1);
}

} // namespace nanoex
