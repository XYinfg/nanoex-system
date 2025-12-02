# NanoEx Web UI

A modern, real-time web interface for monitoring and controlling the NanoEx trading system.

## Features

- **Real-time Monitoring**: WebSocket-based live updates of system metrics
- **System Control**: Start/stop trading system with different configurations
- **Performance Metrics**: View P&L, position, trade count, and order book updates
- **Live Charts**: Historical visualization of P&L and position changes
- **Benchmark Display**: View performance benchmarks (latency and throughput)
- **Log Viewer**: Real-time system logs with filtering and download capability
- **Modern UI**: Built with React, Tailwind CSS, and Recharts

## Architecture

```
webui/
├── backend/              # FastAPI backend server
│   ├── main.py          # API server with REST and WebSocket endpoints
│   └── requirements.txt # Python dependencies
└── frontend/            # React frontend
    ├── src/
    │   ├── components/  # React components
    │   ├── hooks/       # Custom React hooks (WebSocket)
    │   ├── utils/       # API utilities
    │   ├── App.jsx      # Main application
    │   └── main.jsx     # Entry point
    ├── package.json     # Node dependencies
    └── vite.config.js   # Vite configuration
```

## Setup and Installation

### Prerequisites

- Python 3.8+
- Node.js 18+
- npm or yarn

### Backend Setup

```bash
cd webui/backend

# Create virtual environment (recommended)
python3 -m venv venv
source venv/bin/activate  # On Windows: venv\Scripts\activate

# Install dependencies
pip install -r requirements.txt
```

### Frontend Setup

```bash
cd webui/frontend

# Install dependencies
npm install
```

## Running the Web UI

### Option 1: Development Mode (Recommended for Development)

Run backend and frontend separately:

```bash
# Terminal 1: Start backend
cd webui/backend
source venv/bin/activate  # If using venv
python main.py

# Terminal 2: Start frontend dev server
cd webui/frontend
npm run dev
```

Then open http://localhost:3000 in your browser.

### Option 2: Production Mode

Build and run as a single application:

```bash
# Build frontend
cd webui/frontend
npm run build

# The backend will serve the built frontend
cd ../backend
python main.py
```

Then open http://localhost:8000 in your browser.

## API Endpoints

### REST API

- `GET /api/status` - Get current system status and metrics
- `GET /api/orderbook` - Get order book snapshot
- `GET /api/trades` - Get recent trade history
- `GET /api/logs?limit=N` - Get recent system logs
- `GET /api/benchmarks` - Get performance benchmark results
- `POST /api/start` - Start the trading system
  ```json
  {
    "symbol": "BTCUSDT",
    "strategy": "market_maker",
    "max_position": 1.0,
    "spread_offset_bps": 5.0
  }
  ```
- `POST /api/stop` - Stop the trading system

### WebSocket

- `WS /ws` - Real-time updates for metrics, logs, and events

WebSocket message format:
```json
{
  "type": "stats_update" | "log" | "system_stopped",
  "data": { ... },
  "timestamp": "ISO8601 timestamp"
}
```

## Features Overview

### 1. System Control Panel
- Start/stop trading system
- Configure trading symbol
- View system status (running/stopped)
- Real-time uptime display

### 2. Metrics Dashboard
- **Total Trades**: Count of executed trades
- **Book Updates**: Number of order book updates processed
- **Position**: Current position in base currency
- **P&L**: Profit and Loss in USD

### 3. Performance Charts
- P&L history over time
- Position changes visualization
- Real-time updates via WebSocket

### 4. Benchmark Display
- Order book update latency (~4.7ns)
- Feed handler throughput (428M items/sec)
- End-to-end latency (tick-to-trade)

### 5. Log Viewer
- Real-time log streaming
- Color-coded by severity (info, warn, error)
- Auto-scroll option
- Download logs functionality

## Technology Stack

### Backend
- **FastAPI**: Modern async Python web framework
- **uvicorn**: ASGI server with WebSocket support
- **Pydantic**: Data validation and settings management

### Frontend
- **React 18**: UI library
- **Vite**: Fast build tool and dev server
- **Tailwind CSS**: Utility-first CSS framework
- **Recharts**: Charting library for React
- **Lucide React**: Icon library

## Development

### Backend Development

The backend API server provides:
- RESTful endpoints for system control and data retrieval
- WebSocket endpoint for real-time updates
- Process management for the nanoex executable
- Log parsing and aggregation

### Frontend Development

The frontend is a modern React SPA with:
- Responsive design (mobile-friendly)
- Real-time data updates via WebSocket
- Component-based architecture
- Custom hooks for WebSocket management
- Tailwind CSS for styling

### Adding New Features

1. **New API Endpoint**: Add route handler in `backend/main.py`
2. **New Component**: Create in `frontend/src/components/`
3. **New API Call**: Add function in `frontend/src/utils/api.js`

## Troubleshooting

### Backend Issues

- **Port 8000 already in use**: Change port in `main.py` or kill existing process
- **nanoex executable not found**: Ensure the project is built (`cmake --build build`)
- **WebSocket connection failed**: Check CORS settings and firewall

### Frontend Issues

- **Cannot connect to API**: Verify backend is running on port 8000
- **Build errors**: Delete `node_modules` and reinstall: `rm -rf node_modules && npm install`
- **WebSocket disconnects**: Check network stability and proxy settings

## Future Enhancements

- [ ] Order book depth visualization (bid/ask ladder)
- [ ] Trade execution timeline
- [ ] Advanced filtering for logs
- [ ] Configurable chart time ranges
- [ ] Export data to CSV
- [ ] Dark/light theme toggle
- [ ] Multi-symbol monitoring
- [ ] Alert system for P&L thresholds
- [ ] Historical backtest result viewer

## Security Notes

This web UI is designed for **local development and monitoring only**. For production use:

1. Add authentication/authorization
2. Enable HTTPS
3. Implement rate limiting
4. Add input validation
5. Configure proper CORS policies
6. Use environment variables for configuration

## License

MIT License - See main project LICENSE file
