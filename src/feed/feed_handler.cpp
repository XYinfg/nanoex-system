#include "nanoex/feed/feed_handler.hpp"
#include "nanoex/utils/logger.hpp"
#include "nanoex/utils/timestamp.hpp"
#include "nanoex/utils/thread_utils.hpp"
#include <nlohmann/json.hpp>
#include <boost/asio/ssl.hpp>

using json = nlohmann::json;

namespace nanoex {

FeedHandler::FeedHandler(Config config)
    : config_(std::move(config)) {
    LOG_INFO("FeedHandler: Created for symbol {}", config_.symbol);
}

FeedHandler::~FeedHandler() {
    stop();
}

bool FeedHandler::start() {
    if (running_.load()) {
        LOG_WARN("FeedHandler: Already running");
        return false;
    }

    LOG_INFO("FeedHandler: Starting...");
    running_.store(true);
    stop_requested_.store(false);

    // Spawn IO thread
    io_thread_ = std::make_unique<std::thread>([this]() {
        this->run();
    });

    LOG_INFO("FeedHandler: Started successfully");
    return true;
}

void FeedHandler::stop() {
    if (!running_.load()) {
        return;
    }

    LOG_INFO("FeedHandler: Stopping...");
    stop_requested_.store(true);

    if (ioc_) {
        ioc_->stop();
    }

    if (io_thread_ && io_thread_->joinable()) {
        io_thread_->join();
    }

    running_.store(false);
    LOG_INFO("FeedHandler: Stopped");
}

void FeedHandler::run() {
    // Pin to Core 1 for low latency IO
    pin_thread_to_core(1);

    try {
        // Create IO context
        ioc_ = std::make_unique<net::io_context>();

        // Connect and read
        connect();
        read_loop();

    } catch (const std::exception& e) {
        LOG_ERROR("FeedHandler: Exception in IO thread: {}", e.what());
        errors_.fetch_add(1);
    }

    running_.store(false);
}

void FeedHandler::connect() {
    try {
        LOG_INFO("FeedHandler: Connecting to {}:{}", config_.host, config_.port);

        // Resolve endpoint
        tcp::resolver resolver(*ioc_);
        auto results = resolver.resolve(config_.host, config_.port);

        // Create WebSocket stream
        ws_ = std::make_unique<websocket::stream<tcp::socket>>(*ioc_);

        // Connect to endpoint
        auto ep = net::connect(ws_->next_layer(), results);

        // Build WebSocket endpoint path
        std::string path = "/ws";

        // Set WebSocket options
        ws_->set_option(websocket::stream_base::decorator(
            [](websocket::request_type& req) {
                req.set(beast::http::field::user_agent, "NanoEx/1.0");
            }));

        // Perform WebSocket handshake
        ws_->handshake(config_.host, path);

        // Subscribe to streams
        std::string subscribe_msg = build_subscribe_message();
        ws_->write(net::buffer(subscribe_msg));

        LOG_INFO("FeedHandler: Connected and subscribed");

    } catch (const std::exception& e) {
        LOG_ERROR("FeedHandler: Connection failed: {}", e.what());
        errors_.fetch_add(1);
        throw;
    }
}

std::string FeedHandler::build_subscribe_message() const {
    json subscribe_json;
    subscribe_json["method"] = "SUBSCRIBE";
    subscribe_json["id"] = 1;

    std::vector<std::string> streams;

    if (config_.subscribe_trades) {
        streams.push_back(config_.symbol + "@trade");
    }

    if (config_.subscribe_depth) {
        // Binance depth stream format: symbol@depth{levels}@{update_speed}ms
        std::string depth_stream = config_.symbol + "@depth" +
                                   std::to_string(config_.depth_levels) +
                                   "@" + std::to_string(config_.depth_update_speed_ms) + "ms";
        streams.push_back(depth_stream);
    }

    subscribe_json["params"] = streams;

    return subscribe_json.dump();
}

void FeedHandler::read_loop() {
    buffer_ = std::make_unique<beast::flat_buffer>();

    while (!stop_requested_.load()) {
        try {
            // Read message
            ws_->read(*buffer_);

            // Convert to string
            std::string message = beast::buffers_to_string(buffer_->data());
            buffer_->consume(buffer_->size());

            // Handle message
            handle_message(message);

        } catch (const beast::system_error& se) {
            if (se.code() != websocket::error::closed) {
                LOG_ERROR("FeedHandler: Read error: {}", se.what());
                errors_.fetch_add(1);
            }
            break;
        } catch (const std::exception& e) {
            LOG_ERROR("FeedHandler: Exception in read loop: {}", e.what());
            errors_.fetch_add(1);
            break;
        }
    }
}

void FeedHandler::handle_message(const std::string& message) {
    try {
        auto j = json::parse(message);

        // Check if it's a stream message (has "e" field for event type)
        if (!j.contains("e")) {
            // Likely a subscription confirmation or error
            LOG_DEBUG("FeedHandler: Non-event message: {}", message.substr(0, 200));
            return;
        }

        std::string event_type = j["e"];

        if (event_type == "trade") {
            parse_trade(message);
        } else if (event_type == "depthUpdate") {
            parse_depth_update(message);
        } else {
            LOG_DEBUG("FeedHandler: Unknown event type: {}", event_type);
        }

    } catch (const std::exception& e) {
        LOG_ERROR("FeedHandler: Failed to parse message: {}", e.what());
        errors_.fetch_add(1);
    }
}

bool FeedHandler::parse_trade(const std::string& json_str) {
    try {
        auto j = json::parse(json_str);

        TradeEvent trade;
        trade.timestamp_ns = TimestampUtil::now_ns();
        trade.symbol = config_.symbol;
        trade.price = std::stod(j["p"].get<std::string>());
        trade.quantity = std::stod(j["q"].get<std::string>());
        trade.side = j["m"].get<bool>() ? Side::SELL : Side::BUY; // m = true means buyer is market maker

        if (!trade_queue_.try_push(std::move(trade))) {
            LOG_WARN("FeedHandler: Trade queue full, dropping event");
            return false;
        }

        trades_received_.fetch_add(1);
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("FeedHandler: Failed to parse trade: {}", e.what());
        return false;
    }
}

bool FeedHandler::parse_depth_update(const std::string& json_str) {
    try {
        auto j = json::parse(json_str);

        BookUpdateEvent update;
        update.timestamp_ns = TimestampUtil::now_ns();
        update.symbol = config_.symbol;
        update.is_snapshot = false;

        // Parse bids (limited to MAX_LEVELS)
        for (const auto& bid : j["b"]) {
            double price = std::stod(bid[0].get<std::string>());
            double quantity = std::stod(bid[1].get<std::string>());
            if (!update.add_bid(price, quantity)) {
                break;  // Array full
            }
        }

        // Parse asks (limited to MAX_LEVELS)
        for (const auto& ask : j["a"]) {
            double price = std::stod(ask[0].get<std::string>());
            double quantity = std::stod(ask[1].get<std::string>());
            if (!update.add_ask(price, quantity)) {
                break;  // Array full
            }
        }

        if (!book_queue_.try_push(std::move(update))) {
            LOG_WARN("FeedHandler: Book queue full, dropping event");
            return false;
        }

        book_updates_received_.fetch_add(1);
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("FeedHandler: Failed to parse depth update: {}", e.what());
        return false;
    }
}

bool FeedHandler::parse_depth_snapshot(const std::string& json_str) {
    try {
        auto j = json::parse(json_str);

        BookUpdateEvent snapshot;
        snapshot.timestamp_ns = TimestampUtil::now_ns();
        snapshot.symbol = config_.symbol;
        snapshot.is_snapshot = true;

        // Parse bids (limited to MAX_LEVELS)
        for (const auto& bid : j["bids"]) {
            double price = std::stod(bid[0].get<std::string>());
            double quantity = std::stod(bid[1].get<std::string>());
            if (!snapshot.add_bid(price, quantity)) {
                break;  // Array full
            }
        }

        // Parse asks (limited to MAX_LEVELS)
        for (const auto& ask : j["asks"]) {
            double price = std::stod(ask[0].get<std::string>());
            double quantity = std::stod(ask[1].get<std::string>());
            if (!snapshot.add_ask(price, quantity)) {
                break;  // Array full
            }
        }

        if (!book_queue_.try_push(std::move(snapshot))) {
            LOG_WARN("FeedHandler: Book queue full, dropping snapshot");
            return false;
        }

        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("FeedHandler: Failed to parse depth snapshot: {}", e.what());
        return false;
    }
}

} // namespace nanoex
