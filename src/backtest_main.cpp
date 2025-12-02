#include "nanoex/utils/logger.hpp"
#include "nanoex/replay/replay_engine.hpp"
#include "nanoex/orderbook/order_book.hpp"
#include "nanoex/strategy/market_maker.hpp"
#include "nanoex/risk/risk_manager.hpp"
#include "nanoex/execution/execution_simulator.hpp"
#include <iostream>

using namespace nanoex;

int main(int argc, char** argv) {
    // Initialize logger
    Logger::instance().init("nanoex_backtest.log", spdlog::level::info);

    LOG_INFO("=== NanoEx Backtesting Engine ===");

    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <data_file>" << std::endl;
        return 1;
    }

    std::string data_file = argv[1];
    std::string symbol = "btcusdt";

    LOG_INFO("Backtesting with data file: {}", data_file);

    try {
        // Create components
        auto replay_engine = std::make_unique<ReplayEngine>(data_file);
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

        auto risk_manager = std::make_unique<RiskManager>(risk_config);

        ExecutionSimulator::Config exec_config;
        exec_config.fill_model = ExecutionSimulator::FillModel::REALISTIC;

        auto execution_sim = std::make_unique<ExecutionSimulator>(exec_config);

        // Wire up callbacks
        order_book->set_update_callback([&](const OrderBook& book) {
            strategy->on_book_update(book);
        });

        strategy->set_order_callback([&](const OrderCommand& cmd) {
            auto violation = risk_manager->validate_order(
                cmd, strategy->position(), order_book->mid_price().value_or(0.0));

            if (violation) {
                LOG_DEBUG("Order rejected: {}", violation->message);
                return;
            }

            execution_sim->on_order_command(cmd);
        });

        execution_sim->set_fill_callback([&](const FillEvent& fill) {
            strategy->on_fill(fill);
        });

        replay_engine->set_trade_callback([&](const TradeEvent& trade) {
            execution_sim->on_trade(trade);
        });

        replay_engine->set_book_callback([&](const BookUpdateEvent& update) {
            if (update.is_snapshot) {
                order_book->on_snapshot(update);
            } else {
                order_book->on_update(update);
            }
            execution_sim->on_book_update(*order_book);
        });

        // Open replay file
        if (!replay_engine->open()) {
            LOG_ERROR("Failed to open replay file");
            return 1;
        }

        LOG_INFO("Starting backtest...");
        strategy->on_start();

        // Replay all events
        replay_engine->replay_all();

        strategy->on_stop();

        // Print results
        LOG_INFO("=== Backtest Results ===");
        LOG_INFO("Events replayed: {}", replay_engine->events_replayed());
        LOG_INFO("Total fills: {}", execution_sim->total_fills());
        LOG_INFO("Final position: {:.4f}", strategy->position().quantity);
        LOG_INFO("Realized P&L: {:.2f}", strategy->realized_pnl());
        LOG_INFO("Unrealized P&L: {:.2f}", strategy->unrealized_pnl());
        LOG_INFO("Total P&L: {:.2f}", strategy->total_pnl());
        LOG_INFO("Total fees: {:.2f}", execution_sim->total_fees_paid());
        LOG_INFO("Net P&L: {:.2f}", strategy->total_pnl() - execution_sim->total_fees_paid());

        std::cout << "\n=== Backtest Summary ===" << std::endl;
        std::cout << "Events: " << replay_engine->events_replayed() << std::endl;
        std::cout << "Fills: " << execution_sim->total_fills() << std::endl;
        std::cout << "Position: " << strategy->position().quantity << std::endl;
        std::cout << "Total P&L: " << strategy->total_pnl() << std::endl;
        std::cout << "Fees Paid: " << execution_sim->total_fees_paid() << std::endl;
        std::cout << "Net P&L: " << (strategy->total_pnl() - execution_sim->total_fees_paid()) << std::endl;

    } catch (const std::exception& e) {
        LOG_ERROR("Fatal error: {}", e.what());
        return 1;
    }

    LOG_INFO("Backtest complete");
    return 0;
}
