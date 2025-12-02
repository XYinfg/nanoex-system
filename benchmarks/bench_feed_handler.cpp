#include <benchmark/benchmark.h>
#include "nanoex/utils/spsc_queue.hpp"
#include "nanoex/utils/events.hpp"

using namespace nanoex;

static void BM_SPSCQueuePush(benchmark::State& state) {
    SPSCQueue<TradeEvent, 4096> queue;

    TradeEvent trade;
    trade.timestamp_ns = 1000000;
    trade.price = 50000.0;
    trade.quantity = 0.1;
    trade.side = Side::BUY;
    trade.symbol = "BTCUSDT";

    for (auto _ : state) {
        while (!queue.try_push(trade)) {
            queue.try_pop();
        }
    }

    state.SetItemsProcessed(state.iterations());
}

BENCHMARK(BM_SPSCQueuePush);

BENCHMARK_MAIN();
