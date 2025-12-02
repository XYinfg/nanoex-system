#include "nanoex/utils/logger.hpp"
#include "nanoex/utils/timestamp.hpp"
#include "nanoex/feed/feed_handler.hpp"
#include "nanoex/orderbook/order_book.hpp"
#include "nanoex/strategy/market_maker.hpp"
#include "nanoex/risk/risk_manager.hpp"
#include "nanoex/execution/execution_simulator.hpp"
#include "nanoex/recorder/event_recorder.hpp"
#include <iostream>
#include <csignal>
#include <atomic>
#include <thread>
#include <chrono>

using namespace nanoex;

std::atomic<bool> g_running{true};

void signal_handler(int signal) {
    LOG_INFO("Received signal {}, shutting down...", signal);
    g_running.store(false);
}

int main(int argc, char** argv) {
    // Initialize logger
    Logger::instance().init("nanoex.log", spdlog::level::info);

    LOG_INFO("=== NanoEx Trading System ===");
    LOG_INFO("Starting up...");

    // Install signal handler
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    try {
        // Configuration
        std::string symbol = "btcusdt";
        if (argc > 1) {
            symbol = argv[1];
        }

        LOG_INFO("Trading symbol: {}", symbol);

        // Create components
        FeedHandler::Config feed_config;
        feed_config.symbol = symbol;
        feed_config.subscribe_trades = true;
        feed_config.subscribe_depth = true;

        auto feed_handler = std::make_unique<FeedHandler>(feed_config);

        auto order_book = std::make_unique<OrderBook>(symbol);

        MarketMakerStrategy::MMConfig strategy_config;
        strategy_config.symbol = symbol;
        strategy_config.quote_size = 0.01;
        strategy_config.spread_offset_bps = 5.0;
        strategy_config.max_position = 0.5;

        auto strategy = std::make_unique<MarketMakerStrategy>(strategy_config);

        RiskManager::Config risk_config;
        risk_config.max_position_long = 1.0;
        risk_config.max_position_short = -1.0;
        risk_config.max_order_size = 0.1;

        auto risk_manager = std::make_unique<RiskManager>(risk_config);

        ExecutionSimulator::Config exec_config;
        exec_config.fill_model = ExecutionSimulator::FillModel::REALISTIC;

        auto execution_sim = std::make_unique<ExecutionSimulator>(exec_config);

        // Optional: Event recorder
        auto recorder = std::make_unique<EventRecorder>("data/raw/recording.bin");
        recorder->start();

        // Wire up callbacks
        order_book->set_update_callback([&](const OrderBook& book) {
            strategy->on_book_update(book);
        });

        strategy->set_order_callback([&](const OrderCommand& cmd) {
            LOG_INFO("Strategy order: {} {} @ {} qty={}",
                     to_string(cmd.side),
                     cmd.symbol, cmd.price, cmd.quantity);

            // Risk check
            auto violation = risk_manager->validate_order(
                cmd, strategy->position(), order_book->mid_price().value_or(0.0));

            if (violation) {
                LOG_WARN("Order rejected by risk: {}", violation->message);
                return;
            }

            // Submit to execution sim
            execution_sim->on_order_command(cmd);
        });

        execution_sim->set_fill_callback([&](const FillEvent& fill) {
            LOG_INFO("Fill: {} {} @ {} (remaining: {})",
                     to_string(fill.side), fill.fill_quantity,
                     fill.fill_price, fill.remaining_quantity);
            strategy->on_fill(fill);
        });

        // Start feed handler
        if (!feed_handler->start()) {
            LOG_ERROR("Failed to start feed handler");
            return 1;
        }

        LOG_INFO("System initialized. Processing events...");

        // Main event loop
        while (g_running.load()) {
            // Process trades
            while (auto trade = feed_handler->trade_queue().try_pop()) {
                recorder->record_trade(*trade);
                execution_sim->on_trade(*trade);
            }

            // Process book updates
            while (auto update = feed_handler->book_queue().try_pop()) {
                recorder->record_book_update(*update);

                if (update->is_snapshot) {
                    order_book->on_snapshot(*update);
                } else {
                    order_book->on_update(*update);
                }

                execution_sim->on_book_update(*order_book);
            }

            // Print stats periodically
            static auto last_stats = std::chrono::steady_clock::now();
            auto now = std::chrono::steady_clock::now();
            if (std::chrono::duration_cast<std::chrono::seconds>(now - last_stats).count() >= 10) {
                LOG_INFO("Stats: trades={}, book_updates={}, position={:.4f}, PnL={:.2f}",
                         feed_handler->trades_received(),
                         feed_handler->book_updates_received(),
                         strategy->position().quantity,
                         strategy->total_pnl());
                last_stats = now;
            }

            // Small sleep to avoid busy-waiting
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }

        // Cleanup
        LOG_INFO("Shutting down...");
        feed_handler->stop();
        recorder->stop();

        LOG_INFO("Final stats:");
        LOG_INFO("  Trades received: {}", feed_handler->trades_received());
        LOG_INFO("  Book updates: {}", feed_handler->book_updates_received());
        LOG_INFO("  Final position: {:.4f}", strategy->position().quantity);
        LOG_INFO("  Total P&L: {:.2f}", strategy->total_pnl());
        LOG_INFO("  Events recorded: {}", recorder->events_recorded());

    } catch (const std::exception& e) {
        LOG_ERROR("Fatal error: {}", e.what());
        return 1;
    }

    LOG_INFO("Shutdown complete");
    return 0;
}
