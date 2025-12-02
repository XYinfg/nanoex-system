import React, { useState, useEffect } from 'react'
import { Activity, TrendingUp, DollarSign, BarChart3, PlayCircle, StopCircle, RefreshCw } from 'lucide-react'
import StatsCard from './components/StatsCard'
import SystemControl from './components/SystemControl'
import MetricsChart from './components/MetricsChart'
import LogViewer from './components/LogViewer'
import BenchmarkDisplay from './components/BenchmarkDisplay'
import { useWebSocket } from './hooks/useWebSocket'
import { fetchStatus } from './utils/api'

function App() {
  const [status, setStatus] = useState({
    is_running: false,
    symbol: 'BTCUSDT',
    uptime_seconds: 0,
    stats: {
      trades: 0,
      book_updates: 0,
      position: 0.0,
      pnl: 0.0,
      latency_avg_us: 0.0,
      throughput: 0.0,
      uptime_seconds: 0,
      last_update: null
    }
  })

  const [metricsHistory, setMetricsHistory] = useState([])
  const wsMessage = useWebSocket()

  // Fetch initial status
  useEffect(() => {
    const loadStatus = async () => {
      try {
        const data = await fetchStatus()
        setStatus(data)
      } catch (error) {
        console.error('Failed to fetch status:', error)
      }
    }

    loadStatus()
    const interval = setInterval(loadStatus, 2000)
    return () => clearInterval(interval)
  }, [])

  // Handle WebSocket messages
  useEffect(() => {
    if (wsMessage && wsMessage.type === 'stats_update') {
      const newData = {
        timestamp: new Date(wsMessage.timestamp).getTime(),
        pnl: wsMessage.data.pnl,
        position: wsMessage.data.position,
        trades: wsMessage.data.trades,
        book_updates: wsMessage.data.book_updates
      }

      setMetricsHistory(prev => {
        const updated = [...prev, newData].slice(-50)
        return updated
      })

      setStatus(prev => ({
        ...prev,
        stats: { ...prev.stats, ...wsMessage.data }
      }))
    }
  }, [wsMessage])

  const formatUptime = (seconds) => {
    const hours = Math.floor(seconds / 3600)
    const minutes = Math.floor((seconds % 3600) / 60)
    const secs = seconds % 60
    return `${hours}h ${minutes}m ${secs}s`
  }

  return (
    <div className="min-h-screen bg-gradient-to-br from-gray-900 via-gray-800 to-gray-900">
      {/* Header */}
      <header className="bg-gray-800/50 backdrop-blur-sm border-b border-gray-700 sticky top-0 z-10">
        <div className="container mx-auto px-4 py-4">
          <div className="flex items-center justify-between">
            <div className="flex items-center space-x-3">
              <Activity className="w-8 h-8 text-primary-500" />
              <div>
                <h1 className="text-2xl font-bold text-white">NanoEx Monitor</h1>
                <p className="text-sm text-gray-400">High-Performance Trading System</p>
              </div>
            </div>

            <div className="flex items-center space-x-4">
              <div className="text-right">
                <div className="text-xs text-gray-400">Symbol</div>
                <div className="text-lg font-mono font-bold text-primary-400">{status.symbol}</div>
              </div>
              <div className="text-right">
                <div className="text-xs text-gray-400">Uptime</div>
                <div className="text-lg font-mono text-gray-200">
                  {formatUptime(status.uptime_seconds)}
                </div>
              </div>
              <div className={`px-3 py-1 rounded-full text-sm font-medium ${
                status.is_running
                  ? 'bg-green-500/20 text-green-400 border border-green-500/30'
                  : 'bg-gray-500/20 text-gray-400 border border-gray-500/30'
              }`}>
                {status.is_running ? 'Running' : 'Stopped'}
              </div>
            </div>
          </div>
        </div>
      </header>

      {/* Main Content */}
      <main className="container mx-auto px-4 py-6 space-y-6">
        {/* System Control */}
        <SystemControl status={status} onStatusChange={setStatus} />

        {/* Key Metrics */}
        <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-4 gap-4">
          <StatsCard
            title="Total Trades"
            value={status.stats.trades.toLocaleString()}
            icon={<TrendingUp className="w-5 h-5" />}
            color="blue"
          />
          <StatsCard
            title="Book Updates"
            value={status.stats.book_updates.toLocaleString()}
            icon={<BarChart3 className="w-5 h-5" />}
            color="purple"
          />
          <StatsCard
            title="Position"
            value={status.stats.position.toFixed(4)}
            icon={<Activity className="w-5 h-5" />}
            color={status.stats.position > 0 ? 'green' : status.stats.position < 0 ? 'red' : 'gray'}
            unit="BTC"
          />
          <StatsCard
            title="P&L"
            value={`$${status.stats.pnl.toFixed(2)}`}
            icon={<DollarSign className="w-5 h-5" />}
            color={status.stats.pnl > 0 ? 'green' : status.stats.pnl < 0 ? 'red' : 'gray'}
            showTrend={true}
            trend={status.stats.pnl > 0 ? 'up' : status.stats.pnl < 0 ? 'down' : 'neutral'}
          />
        </div>

        {/* Charts */}
        <div className="grid grid-cols-1 lg:grid-cols-2 gap-6">
          <MetricsChart
            data={metricsHistory}
            title="P&L History"
            dataKey="pnl"
            color="#10b981"
          />
          <MetricsChart
            data={metricsHistory}
            title="Position History"
            dataKey="position"
            color="#3b82f6"
          />
        </div>

        {/* Benchmarks */}
        <BenchmarkDisplay />

        {/* System Logs */}
        <LogViewer />
      </main>

      {/* Footer */}
      <footer className="bg-gray-800/50 border-t border-gray-700 mt-12">
        <div className="container mx-auto px-4 py-4 text-center text-sm text-gray-400">
          <p>NanoEx - Production-Grade High-Performance Trading System • Built with C++20</p>
        </div>
      </footer>
    </div>
  )
}

export default App
