#pragma once

#include "nanoex/utils/types.hpp"
#include "nanoex/utils/events.hpp"
#include "nanoex/utils/spsc_queue.hpp"
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast.hpp>
#include <boost/beast/ssl.hpp>
#include <string>
#include <memory>
#include <atomic>
#include <thread>

namespace beast = boost::beast;
namespace websocket = beast::websocket;
namespace net = boost::asio;
namespace ssl = boost::asio::ssl;
using tcp = net::ip::tcp;

namespace nanoex {

/**
 * Feed Handler for Binance WebSocket API
 *
 * Features:
 * - Async WebSocket connection using Boost.Beast
 * - Dedicated IO thread for minimal latency
 * - Automatic reconnection on disconnect
 * - Normalized event output (TradeEvent, BookUpdateEvent)
 * - Lock-free event queue for downstream consumers
 */
class FeedHandler {
public:
    struct Config {
        std::string host = "stream.binance.com";
        std::string port = "9443";  // Use 443 for WSS, 9443 for WS
        std::string symbol = "btcusdt";
        bool subscribe_trades = true;
        bool subscribe_depth = true;
        bool use_ssl = false;  // Set to false for plain WS
        size_t depth_levels = 20;  // 5, 10, or 20 for Binance
        size_t depth_update_speed_ms = 100;  // 100ms or 1000ms
    };

    using TradeQueue = SPSCQueue<TradeEvent, 4096>;
    using BookQueue = SPSCQueue<BookUpdateEvent, 4096>;

    explicit FeedHandler(Config config);
    ~FeedHandler();

    // Non-copyable, non-movable
    FeedHandler(const FeedHandler&) = delete;
    FeedHandler& operator=(const FeedHandler&) = delete;

    // Start the feed handler (spawns IO thread)
    bool start();

    // Stop the feed handler
    void stop();

    // Check if running
    bool is_running() const { return running_.load(); }

    // Access to event queues (consumer side)
    TradeQueue& trade_queue() { return trade_queue_; }
    BookQueue& book_queue() { return book_queue_; }

    // Statistics
    uint64_t trades_received() const { return trades_received_.load(); }
    uint64_t book_updates_received() const { return book_updates_received_.load(); }
    uint64_t errors() const { return errors_.load(); }

private:
    void run();
    void connect();
    void read_loop();
    void handle_message(const std::string& message);

    // Message parsers
    bool parse_trade(const std::string& json);
    bool parse_depth_update(const std::string& json);
    bool parse_depth_snapshot(const std::string& json);

    std::string build_subscribe_message() const;

    Config config_;

    // ASIO components (owned by IO thread)
    std::unique_ptr<net::io_context> ioc_;
    std::unique_ptr<websocket::stream<tcp::socket>> ws_;
    std::unique_ptr<beast::flat_buffer> buffer_;

    // Threading
    std::unique_ptr<std::thread> io_thread_;
    std::atomic<bool> running_{false};
    std::atomic<bool> stop_requested_{false};

    // Event queues
    TradeQueue trade_queue_;
    BookQueue book_queue_;

    // Statistics
    std::atomic<uint64_t> trades_received_{0};
    std::atomic<uint64_t> book_updates_received_{0};
    std::atomic<uint64_t> errors_{0};
};

} // namespace nanoex
