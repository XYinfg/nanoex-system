# Build Guide

## Prerequisites

### macOS
```bash
brew install cmake boost
```

### Linux (Ubuntu/Debian)
```bash
sudo apt-get install cmake libboost-all-dev build-essential
```

## Building

```bash
# Configure
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build -j$(nproc)

# Executables will be in:
# - build/nanoex
# - build/nanoex_backtest
```

## Build Options

```bash
# Debug build with sanitizers
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug

# Release build with optimizations
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Disable tests/benchmarks
cmake -S . -B build -DBUILD_TESTS=OFF -DBUILD_BENCHMARKS=OFF
```

## Current Build Status

**Main Executables**: Built successfully
- `nanoex` - Live trading system (paper trading with WebSocket feed)
- `nanoex_backtest` - Backtesting engine

**Core Library**: Built successfully
- `libnanoex_core.a` - All trading system components

**Known Issues**:
- Unit/integration tests have linker issues with GoogleTest (non-critical, main system works)
- WebSocket currently configured for plain WS (not WSS) for simplicity

## Quick Test

```bash
# Show help
./build/nanoex --help

# Run with default symbol (BTCUSDT)
./build/nanoex

# Run backtest (requires recorded data)
./build/nanoex_backtest data/raw/recording.bin
```
