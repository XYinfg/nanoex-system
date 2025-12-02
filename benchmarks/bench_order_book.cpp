#include <benchmark/benchmark.h>
#include "nanoex/orderbook/order_book.hpp"

using namespace nanoex;

static void BM_OrderBookUpdate(benchmark::State& state) {
    OrderBook book("BTCUSDT");

    BookUpdateEvent snapshot;
    snapshot.timestamp_ns = 1000000;
    snapshot.symbol = "BTCUSDT";
    snapshot.is_snapshot = true;
    for (int i = 0; i < 20; ++i) {
        snapshot.add_bid(50000.0 - i, 1.0);
        snapshot.add_ask(50001.0 + i, 1.0);
    }

    book.on_snapshot(snapshot);

    BookUpdateEvent update;
    update.timestamp_ns = 2000000;
    update.symbol = "BTCUSDT";
    update.is_snapshot = false;
    update.add_bid(50000.5, 2.0);

    for (auto _ : state) {
        book.on_update(update);
        benchmark::DoNotOptimize(book.best_bid());
    }
}

BENCHMARK(BM_OrderBookUpdate);

BENCHMARK_MAIN();
