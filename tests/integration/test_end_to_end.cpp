#include <gtest/gtest.h>
#include "nanoex/orderbook/order_book.hpp"
#include "nanoex/strategy/market_maker.hpp"
#include "nanoex/risk/risk_manager.hpp"
#include "nanoex/execution/execution_simulator.hpp"

using namespace nanoex;

TEST(EndToEndTest, SimpleWorkflow) {
    // Create components
    OrderBook book("BTCUSDT");

    MarketMakerStrategy::MMConfig strategy_config;
    strategy_config.symbol = "BTCUSDT";
    strategy_config.quote_size = 0.1;
    strategy_config.max_position = 1.0;

    MarketMakerStrategy strategy(strategy_config);

    RiskManager::Config risk_config;
    risk_config.max_position_long = 2.0;
    risk_config.max_position_short = -2.0;

    RiskManager risk(risk_config);

    ExecutionSimulator::Config exec_config;
    exec_config.fill_model = ExecutionSimulator::FillModel::REALISTIC;

    ExecutionSimulator exec_sim(exec_config);

    // Wire up callbacks
    int orders_generated = 0;

    strategy.set_order_callback([&](const OrderCommand& cmd) {
        orders_generated++;

        auto violation = risk.validate_order(cmd, strategy.position(), 50000.0);
        if (!violation) {
            exec_sim.on_order_command(cmd);
        }
    });

    exec_sim.set_fill_callback([&](const FillEvent& fill) {
        strategy.on_fill(fill);
    });

    book.set_update_callback([&](const OrderBook& b) {
        strategy.on_book_update(b);
    });

    // Feed book snapshot
    BookUpdateEvent snapshot;
    snapshot.timestamp_ns = 1000000;
    snapshot.symbol = "BTCUSDT";
    snapshot.is_snapshot = true;
    snapshot.add_bid(50000.0, 1.0);
    snapshot.add_ask(50001.0, 1.0);

    book.on_snapshot(snapshot);

    // Strategy should generate orders
    EXPECT_GT(orders_generated, 0);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
