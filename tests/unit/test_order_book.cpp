#include <gtest/gtest.h>
#include "nanoex/orderbook/order_book.hpp"

using namespace nanoex;

TEST(OrderBookTest, InitialState) {
    OrderBook book("BTCUSDT");

    EXPECT_EQ(book.symbol(), "BTCUSDT");
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
    EXPECT_FALSE(book.is_valid());
}

TEST(OrderBookTest, SnapshotUpdate) {
    OrderBook book("BTCUSDT");

    BookUpdateEvent snapshot;
    snapshot.timestamp_ns = 1000000;
    snapshot.symbol = "BTCUSDT";
    snapshot.is_snapshot = true;
    snapshot.add_bid(50000.0, 1.0);
    snapshot.add_bid(49999.0, 2.0);
    snapshot.add_ask(50001.0, 1.5);
    snapshot.add_ask(50002.0, 2.5);

    book.on_snapshot(snapshot);

    EXPECT_TRUE(book.is_valid());
    ASSERT_TRUE(book.best_bid().has_value());
    ASSERT_TRUE(book.best_ask().has_value());

    EXPECT_DOUBLE_EQ(book.best_bid()->price, 50000.0);
    EXPECT_DOUBLE_EQ(book.best_ask()->price, 50001.0);

    auto mid = book.mid_price();
    ASSERT_TRUE(mid.has_value());
    EXPECT_DOUBLE_EQ(*mid, 50000.5);
}

TEST(OrderBookTest, IncrementalUpdate) {
    OrderBook book("BTCUSDT");

    // First snapshot
    BookUpdateEvent snapshot;
    snapshot.timestamp_ns = 1000000;
    snapshot.symbol = "BTCUSDT";
    snapshot.is_snapshot = true;
    snapshot.add_bid(50000.0, 1.0);
    snapshot.add_ask(50001.0, 1.0);

    book.on_snapshot(snapshot);

    // Then update
    BookUpdateEvent update;
    update.timestamp_ns = 2000000;
    update.symbol = "BTCUSDT";
    update.is_snapshot = false;
    update.add_bid(50000.5, 2.0);  // New best bid

    book.on_update(update);

    ASSERT_TRUE(book.best_bid().has_value());
    EXPECT_DOUBLE_EQ(book.best_bid()->price, 50000.5);
    EXPECT_DOUBLE_EQ(book.best_bid()->quantity, 2.0);
}

TEST(OrderBookTest, RemovePriceLevel) {
    OrderBook book("BTCUSDT");

    BookUpdateEvent snapshot;
    snapshot.timestamp_ns = 1000000;
    snapshot.symbol = "BTCUSDT";
    snapshot.is_snapshot = true;
    snapshot.add_bid(50000.0, 1.0);
    snapshot.add_bid(49999.0, 2.0);
    snapshot.add_ask(50001.0, 1.0);

    book.on_snapshot(snapshot);

    EXPECT_EQ(book.bid_levels(), 2);

    // Remove best bid
    BookUpdateEvent update;
    update.timestamp_ns = 2000000;
    update.symbol = "BTCUSDT";
    update.is_snapshot = false;
    update.add_bid(50000.0, 0.0);  // Quantity 0 removes level

    book.on_update(update);

    EXPECT_EQ(book.bid_levels(), 1);
    ASSERT_TRUE(book.best_bid().has_value());
    EXPECT_DOUBLE_EQ(book.best_bid()->price, 49999.0);
}
