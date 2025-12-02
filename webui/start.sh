#!/bin/bash

# NanoEx Web UI Startup Script

set -e

echo "=== NanoEx Web UI Startup ==="
echo

# Check if we're in the webui directory
if [ ! -f "backend/main.py" ]; then
    echo "Error: Please run this script from the webui/ directory"
    exit 1
fi

# Check Python
if ! command -v python3 &> /dev/null; then
    echo "Error: Python 3 is required but not installed"
    exit 1
fi

# Check Node.js
if ! command -v node &> /dev/null; then
    echo "Error: Node.js is required but not installed"
    exit 1
fi

# Setup backend
echo "1. Setting up backend..."
cd backend

if [ ! -d "venv" ]; then
    echo "   Creating Python virtual environment..."
    python3 -m venv venv
fi

source venv/bin/activate

echo "   Installing Python dependencies..."
pip install -q -r requirements.txt

cd ..

# Setup frontend
echo
echo "2. Setting up frontend..."
cd frontend

if [ ! -d "node_modules" ]; then
    echo "   Installing Node dependencies..."
    npm install
fi

cd ..

# Start services
echo
echo "3. Starting services..."
echo

# Function to cleanup on exit
cleanup() {
    echo
    echo "Shutting down services..."
    kill $BACKEND_PID 2>/dev/null || true
    kill $FRONTEND_PID 2>/dev/null || true
    exit 0
}

trap cleanup SIGINT SIGTERM

# Start backend
echo "   Starting backend server on http://localhost:8000"
cd backend
source venv/bin/activate
python main.py &
BACKEND_PID=$!
cd ..

# Wait for backend to start
sleep 2

# Start frontend
echo "   Starting frontend dev server on http://localhost:3000"
cd frontend
npm run dev &
FRONTEND_PID=$!
cd ..

echo
echo "==================================="
echo "NanoEx Web UI is now running!"
echo
echo "Frontend: http://localhost:3000"
echo "Backend API: http://localhost:8000"
echo "API Docs: http://localhost:8000/docs"
echo
echo "Press Ctrl+C to stop all services"
echo "==================================="
echo

# Wait for processes
wait
