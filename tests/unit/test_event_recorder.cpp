#include <gtest/gtest.h>
#include "nanoex/recorder/event_recorder.hpp"
#include "nanoex/replay/replay_engine.hpp"
#include <filesystem>

using namespace nanoex;

TEST(EventRecorderTest, RecordAndReplay) {
    const std::string test_file = "/tmp/nanoex_test_recording.bin";

    // Clean up any existing file
    if (std::filesystem::exists(test_file)) {
        std::filesystem::remove(test_file);
    }

    // Record some events
    {
        EventRecorder recorder(test_file);
        ASSERT_TRUE(recorder.start());

        TradeEvent trade;
        trade.timestamp_ns = 1000000;
        trade.symbol = "BTCUSDT";
        trade.price = 50000.0;
        trade.quantity = 0.5;
        trade.side = Side::BUY;

        recorder.record_trade(trade);

        BookUpdateEvent update;
        update.timestamp_ns = 2000000;
        update.symbol = "BTCUSDT";
        update.is_snapshot = true;
        update.add_bid(50000.0, 1.0);
        update.add_ask(50001.0, 1.0);

        recorder.record_book_update(update);

        recorder.stop();

        EXPECT_EQ(recorder.events_recorded(), 2);
    }

    // Replay events
    {
        ReplayEngine replay(test_file);
        ASSERT_TRUE(replay.open());

        int trades_received = 0;
        int books_received = 0;

        replay.set_trade_callback([&](const TradeEvent& trade) {
            trades_received++;
            EXPECT_DOUBLE_EQ(trade.price, 50000.0);
            EXPECT_DOUBLE_EQ(trade.quantity, 0.5);
        });

        replay.set_book_callback([&](const BookUpdateEvent& update) {
            books_received++;
            EXPECT_TRUE(update.is_snapshot);
            EXPECT_EQ(update.num_bids, 1);
            EXPECT_EQ(update.num_asks, 1);
        });

        replay.replay_all();

        EXPECT_EQ(trades_received, 1);
        EXPECT_EQ(books_received, 1);
        EXPECT_EQ(replay.events_replayed(), 2);
    }

    // Clean up
    std::filesystem::remove(test_file);
}
