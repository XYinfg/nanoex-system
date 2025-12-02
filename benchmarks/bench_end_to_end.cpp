#include <benchmark/benchmark.h>
#include "nanoex/orderbook/order_book.hpp"
#include "nanoex/execution/execution_simulator.hpp"

using namespace nanoex;

static void BM_EndToEndLatency(benchmark::State& state) {
    OrderBook book("BTCUSDT");
    ExecutionSimulator::Config config;
    ExecutionSimulator sim(config);

    BookUpdateEvent snapshot;
    snapshot.timestamp_ns = 1000000;
    snapshot.symbol = "BTCUSDT";
    snapshot.is_snapshot = true;
    snapshot.add_bid(50000.0, 1.0);
    snapshot.add_ask(50001.0, 1.0);

    book.on_snapshot(snapshot);

    BookUpdateEvent update;
    update.timestamp_ns = 2000000;
    update.symbol = "BTCUSDT";
    update.is_snapshot = false;
    update.add_bid(50000.5, 2.0);

    for (auto _ : state) {
        book.on_update(update);
        auto best = book.best_bid();
        benchmark::DoNotOptimize(best);
    }

    state.SetItemsProcessed(state.iterations());
}

BENCHMARK(BM_EndToEndLatency);

BENCHMARK_MAIN();
