#include "nanoex/replay/replay_engine.hpp"
#include "nanoex/utils/logger.hpp"

namespace nanoex {

ReplayEngine::ReplayEngine(const std::string& input_path)
    : input_path_(input_path) {
    LOG_INFO("ReplayEngine: Created for input: {}", input_path_);
}

ReplayEngine::~ReplayEngine() {
    close();
}

bool ReplayEngine::open() {
    file_ = std::make_unique<std::ifstream>(input_path_, std::ios::binary);
    if (!file_->is_open()) {
        LOG_ERROR("ReplayEngine: Failed to open file: {}", input_path_);
        return false;
    }

    if (!read_header()) {
        LOG_ERROR("ReplayEngine: Invalid file header");
        return false;
    }

    LOG_INFO("ReplayEngine: Opened file successfully");
    return true;
}

void ReplayEngine::close() {
    if (file_) {
        file_->close();
        LOG_INFO("ReplayEngine: Replayed {} events", events_replayed_);
    }
}

bool ReplayEngine::read_header() {
    char magic[6];
    uint32_t version;

    file_->read(magic, 6);
    file_->read(reinterpret_cast<char*>(&version), sizeof(version));

    return std::string(magic, 6) == "NANOEX" && version == 1;
}

bool ReplayEngine::replay_all() {
    while (replay_next()) {
        // Continue until EOF
    }
    return true;
}

bool ReplayEngine::replay_next() {
    return read_next_event();
}

bool ReplayEngine::read_next_event() {
    if (!file_ || file_->eof()) {
        return false;
    }

    uint8_t type_byte;
    file_->read(reinterpret_cast<char*>(&type_byte), 1);

    if (file_->eof()) {
        return false;
    }

    EventType type = static_cast<EventType>(type_byte);

    switch (type) {
        case EventType::TRADE: {
            TradeEvent trade;
            file_->read(reinterpret_cast<char*>(&trade.timestamp_ns), sizeof(trade.timestamp_ns));
            file_->read(reinterpret_cast<char*>(&trade.price), sizeof(trade.price));
            file_->read(reinterpret_cast<char*>(&trade.quantity), sizeof(trade.quantity));
            file_->read(reinterpret_cast<char*>(&trade.side), sizeof(trade.side));

            uint32_t symbol_len;
            file_->read(reinterpret_cast<char*>(&symbol_len), sizeof(symbol_len));
            char symbol_buf[Symbol::MAX_LEN + 1] = {};
            file_->read(symbol_buf, std::min(symbol_len, static_cast<uint32_t>(Symbol::MAX_LEN)));
            trade.symbol = Symbol(symbol_buf);

            if (trade_callback_) {
                trade_callback_(trade);
            }
            break;
        }

        case EventType::BOOK_UPDATE: {
            BookUpdateEvent update;
            file_->read(reinterpret_cast<char*>(&update.timestamp_ns), sizeof(update.timestamp_ns));
            file_->read(reinterpret_cast<char*>(&update.is_snapshot), sizeof(update.is_snapshot));

            uint32_t symbol_len;
            file_->read(reinterpret_cast<char*>(&symbol_len), sizeof(symbol_len));
            char symbol_buf[Symbol::MAX_LEN + 1] = {};
            file_->read(symbol_buf, std::min(symbol_len, static_cast<uint32_t>(Symbol::MAX_LEN)));
            update.symbol = Symbol(symbol_buf);

            uint32_t num_bids;
            file_->read(reinterpret_cast<char*>(&num_bids), sizeof(num_bids));
            for (uint32_t i = 0; i < num_bids && i < BookUpdateEvent::MAX_LEVELS; ++i) {
                PriceLevel level;
                file_->read(reinterpret_cast<char*>(&level.price), sizeof(level.price));
                file_->read(reinterpret_cast<char*>(&level.quantity), sizeof(level.quantity));
                update.add_bid(level.price, level.quantity);
            }

            uint32_t num_asks;
            file_->read(reinterpret_cast<char*>(&num_asks), sizeof(num_asks));
            for (uint32_t i = 0; i < num_asks && i < BookUpdateEvent::MAX_LEVELS; ++i) {
                PriceLevel level;
                file_->read(reinterpret_cast<char*>(&level.price), sizeof(level.price));
                file_->read(reinterpret_cast<char*>(&level.quantity), sizeof(level.quantity));
                update.add_ask(level.price, level.quantity);
            }

            if (book_callback_) {
                book_callback_(update);
            }
            break;
        }

        default:
            LOG_WARN("ReplayEngine: Unknown event type: {}", static_cast<int>(type));
            return false;
    }

    events_replayed_++;
    return true;
}

} // namespace nanoex
