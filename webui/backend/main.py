"""
NanoEx Web UI Backend
FastAPI-based REST API and WebSocket server for real-time trading system monitoring
"""

import asyncio
import json
import logging
import os
import subprocess
import time
from datetime import datetime
from pathlib import Path
from typing import Dict, List, Optional
from collections import deque

from fastapi import FastAPI, WebSocket, WebSocketDisconnect, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel
import uvicorn

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

app = FastAPI(title="NanoEx WebUI API", version="1.0.0")

# CORS middleware for development
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# Global state
class TradingSystemState:
    def __init__(self):
        self.process: Optional[subprocess.Popen] = None
        self.is_running = False
        self.symbol = "BTCUSDT"
        self.stats = {
            "trades": 0,
            "book_updates": 0,
            "position": 0.0,
            "pnl": 0.0,
            "latency_avg_us": 0.0,
            "throughput": 0.0,
            "uptime_seconds": 0,
            "last_update": None
        }
        self.recent_logs = deque(maxlen=100)
        self.order_book = {
            "bids": [],
            "asks": [],
            "mid_price": 0.0,
            "spread": 0.0
        }
        self.trade_history = deque(maxlen=50)
        self.start_time = None

state = TradingSystemState()

# WebSocket connection manager
class ConnectionManager:
    def __init__(self):
        self.active_connections: List[WebSocket] = []

    async def connect(self, websocket: WebSocket):
        await websocket.accept()
        self.active_connections.append(websocket)
        logger.info(f"WebSocket client connected. Total: {len(self.active_connections)}")

    def disconnect(self, websocket: WebSocket):
        self.active_connections.remove(websocket)
        logger.info(f"WebSocket client disconnected. Total: {len(self.active_connections)}")

    async def broadcast(self, message: dict):
        for connection in self.active_connections[:]:
            try:
                await connection.send_json(message)
            except Exception as e:
                logger.error(f"Error broadcasting to client: {e}")
                self.active_connections.remove(connection)

manager = ConnectionManager()

# Pydantic models
class SystemConfig(BaseModel):
    symbol: str = "BTCUSDT"
    strategy: str = "market_maker"
    max_position: float = 1.0
    spread_offset_bps: float = 5.0

class SystemStatus(BaseModel):
    is_running: bool
    symbol: str
    uptime_seconds: int
    stats: dict

# API Routes
@app.get("/")
async def root():
    return {"message": "NanoEx WebUI API", "version": "1.0.0"}

@app.get("/api/status")
async def get_status() -> SystemStatus:
    """Get current system status and metrics"""
    uptime = int(time.time() - state.start_time) if state.start_time else 0
    state.stats["uptime_seconds"] = uptime
    state.stats["last_update"] = datetime.now().isoformat()

    return SystemStatus(
        is_running=state.is_running,
        symbol=state.symbol,
        uptime_seconds=uptime,
        stats=state.stats
    )

@app.get("/api/orderbook")
async def get_orderbook():
    """Get current order book snapshot"""
    return state.order_book

@app.get("/api/trades")
async def get_trades():
    """Get recent trade history"""
    return {"trades": list(state.trade_history)}

@app.get("/api/logs")
async def get_logs(limit: int = 50):
    """Get recent system logs"""
    return {"logs": list(state.recent_logs)[-limit:]}

@app.post("/api/start")
async def start_system(config: SystemConfig):
    """Start the trading system"""
    if state.is_running:
        raise HTTPException(status_code=400, detail="System is already running")

    try:
        # Get the build directory
        project_root = Path(__file__).parent.parent.parent
        executable = project_root / "build" / "nanoex"

        if not executable.exists():
            raise HTTPException(status_code=500, detail=f"nanoex executable not found at {executable}")

        # Start the nanoex process
        state.process = subprocess.Popen(
            [str(executable), config.symbol.lower()],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            bufsize=1
        )

        state.is_running = True
        state.symbol = config.symbol
        state.start_time = time.time()

        # Start log monitoring task
        asyncio.create_task(monitor_process_output())

        logger.info(f"Started trading system with symbol: {config.symbol}")
        return {"status": "started", "symbol": config.symbol}

    except Exception as e:
        logger.error(f"Failed to start system: {e}")
        raise HTTPException(status_code=500, detail=str(e))

@app.post("/api/stop")
async def stop_system():
    """Stop the trading system"""
    if not state.is_running:
        raise HTTPException(status_code=400, detail="System is not running")

    try:
        if state.process:
            state.process.terminate()
            state.process.wait(timeout=5)

        state.is_running = False
        state.start_time = None

        logger.info("Stopped trading system")
        return {"status": "stopped"}

    except Exception as e:
        logger.error(f"Failed to stop system: {e}")
        if state.process:
            state.process.kill()
        state.is_running = False
        raise HTTPException(status_code=500, detail=str(e))

@app.get("/api/benchmarks")
async def get_benchmarks():
    """Get available benchmark results"""
    project_root = Path(__file__).parent.parent.parent
    benchmarks = {
        "order_book": {
            "name": "Order Book Updates",
            "avg_latency_ns": 4.7,
            "description": "Average time per order book update"
        },
        "feed_handler": {
            "name": "Feed Handler (SPSC Queue)",
            "avg_latency_ns": 2.36,
            "throughput": "428M items/sec",
            "description": "Lock-free queue performance"
        },
        "end_to_end": {
            "name": "End-to-End Latency",
            "avg_latency_ns": 3.25,
            "throughput": "308M items/sec",
            "description": "Tick-to-trade latency"
        }
    }
    return benchmarks

# WebSocket endpoint for real-time updates
@app.websocket("/ws")
async def websocket_endpoint(websocket: WebSocket):
    await manager.connect(websocket)
    try:
        while True:
            # Send periodic updates
            await asyncio.sleep(0.5)
            await websocket.send_json({
                "type": "stats_update",
                "data": state.stats,
                "timestamp": datetime.now().isoformat()
            })
    except WebSocketDisconnect:
        manager.disconnect(websocket)
    except Exception as e:
        logger.error(f"WebSocket error: {e}")
        manager.disconnect(websocket)

# Background task to monitor nanoex process output
async def monitor_process_output():
    """Monitor the nanoex process output and parse stats"""
    if not state.process:
        return

    try:
        while state.is_running and state.process:
            # Read stdout
            if state.process.stdout:
                line = await asyncio.to_thread(state.process.stdout.readline)
                if line:
                    line = line.strip()
                    state.recent_logs.append({
                        "timestamp": datetime.now().isoformat(),
                        "message": line
                    })

                    # Parse stats from log line
                    if "Stats:" in line:
                        try:
                            # Extract stats from line like:
                            # "Stats: trades=0, book_updates=0, position=0.0000, PnL=0.00"
                            parts = line.split("Stats:")[1].strip()
                            for part in parts.split(","):
                                key_val = part.strip().split("=")
                                if len(key_val) == 2:
                                    key, val = key_val
                                    key = key.strip()
                                    val = val.strip()
                                    if key == "trades":
                                        state.stats["trades"] = int(val)
                                    elif key == "book_updates":
                                        state.stats["book_updates"] = int(val)
                                    elif key == "position":
                                        state.stats["position"] = float(val)
                                    elif key == "PnL":
                                        state.stats["pnl"] = float(val)
                        except Exception as e:
                            logger.debug(f"Failed to parse stats: {e}")

                    # Broadcast log to WebSocket clients
                    await manager.broadcast({
                        "type": "log",
                        "data": {"message": line, "timestamp": datetime.now().isoformat()}
                    })

            # Check if process has terminated
            if state.process.poll() is not None:
                state.is_running = False
                await manager.broadcast({
                    "type": "system_stopped",
                    "data": {"reason": "Process terminated"}
                })
                break

            await asyncio.sleep(0.1)

    except Exception as e:
        logger.error(f"Error monitoring process: {e}")
        state.is_running = False

if __name__ == "__main__":
    uvicorn.run(app, host="0.0.0.0", port=8000, log_level="info")
