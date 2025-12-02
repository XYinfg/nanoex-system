#include <gtest/gtest.h>
#include "nanoex/execution/execution_simulator.hpp"
#include "nanoex/orderbook/order_book.hpp"

using namespace nanoex;

TEST(ExecutionSimulatorTest, BasicFill) {
    ExecutionSimulator::Config config;
    config.fill_model = ExecutionSimulator::FillModel::AGGRESSIVE;

    ExecutionSimulator sim(config);

    bool fill_received = false;
    FillEvent received_fill;

    sim.set_fill_callback([&](const FillEvent& fill) {
        fill_received = true;
        received_fill = fill;
    });

    // Submit buy order
    auto cmd = OrderCommand::new_limit_order(
        1, "BTCUSDT", 50000.0, 0.1, Side::BUY, 1000000);

    sim.on_order_command(cmd);

    // Create book that would fill this order
    OrderBook book("BTCUSDT");
    BookUpdateEvent snapshot;
    snapshot.timestamp_ns = 1000000;
    snapshot.symbol = "BTCUSDT";
    snapshot.is_snapshot = true;
    snapshot.add_bid(49999.0, 1.0);
    snapshot.add_ask(50000.0, 1.0);  // At our buy price

    book.on_snapshot(snapshot);

    sim.on_book_update(book);

    EXPECT_TRUE(fill_received);
    EXPECT_EQ(received_fill.order_id, 1);
    EXPECT_DOUBLE_EQ(received_fill.fill_quantity, 0.1);
}

TEST(ExecutionSimulatorTest, CancelOrder) {
    ExecutionSimulator::Config config;
    ExecutionSimulator sim(config);

    // Submit order
    auto new_cmd = OrderCommand::new_limit_order(
        1, "BTCUSDT", 50000.0, 0.1, Side::BUY, 1000000);
    sim.on_order_command(new_cmd);

    // Cancel it
    auto cancel_cmd = OrderCommand::cancel_order(1, "BTCUSDT", 2000000);
    sim.on_order_command(cancel_cmd);

    // Should not fill after cancel
    bool fill_received = false;
    sim.set_fill_callback([&](const FillEvent&) {
        fill_received = true;
    });

    TradeEvent trade;
    trade.timestamp_ns = 3000000;
    trade.symbol = "BTCUSDT";
    trade.price = 50000.0;
    trade.quantity = 1.0;
    trade.side = Side::SELL;

    sim.on_trade(trade);

    EXPECT_FALSE(fill_received);
}
