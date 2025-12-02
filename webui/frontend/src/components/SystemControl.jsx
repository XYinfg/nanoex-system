import React, { useState } from 'react'
import { PlayCircle, StopCircle, Settings } from 'lucide-react'
import { startSystem, stopSystem } from '../utils/api'

const SystemControl = ({ status, onStatusChange }) => {
  const [symbol, setSymbol] = useState('BTCUSDT')
  const [isLoading, setIsLoading] = useState(false)
  const [error, setError] = useState(null)

  const handleStart = async () => {
    setIsLoading(true)
    setError(null)
    try {
      await startSystem({ symbol, strategy: 'market_maker' })
      // Wait a bit for status to update
      setTimeout(async () => {
        const response = await fetch('/api/status')
        const data = await response.json()
        onStatusChange(data)
        setIsLoading(false)
      }, 1000)
    } catch (err) {
      setError(err.message)
      setIsLoading(false)
    }
  }

  const handleStop = async () => {
    setIsLoading(true)
    setError(null)
    try {
      await stopSystem()
      setTimeout(async () => {
        const response = await fetch('/api/status')
        const data = await response.json()
        onStatusChange(data)
        setIsLoading(false)
      }, 1000)
    } catch (err) {
      setError(err.message)
      setIsLoading(false)
    }
  }

  return (
    <div className="card">
      <div className="flex items-center space-x-2 mb-4">
        <Settings className="w-5 h-5 text-primary-400" />
        <h2 className="text-xl font-bold text-white">System Control</h2>
      </div>

      <div className="grid grid-cols-1 md:grid-cols-3 gap-4 items-end">
        <div>
          <label className="block text-sm font-medium text-gray-300 mb-2">
            Trading Symbol
          </label>
          <input
            type="text"
            value={symbol}
            onChange={(e) => setSymbol(e.target.value.toUpperCase())}
            disabled={status.is_running || isLoading}
            className="input w-full"
            placeholder="BTCUSDT"
          />
        </div>

        <div className="flex space-x-3">
          <button
            onClick={handleStart}
            disabled={status.is_running || isLoading}
            className="btn-primary flex items-center space-x-2 flex-1"
          >
            <PlayCircle className="w-4 h-4" />
            <span>Start</span>
          </button>

          <button
            onClick={handleStop}
            disabled={!status.is_running || isLoading}
            className="btn-danger flex items-center space-x-2 flex-1"
          >
            <StopCircle className="w-4 h-4" />
            <span>Stop</span>
          </button>
        </div>

        <div>
          {isLoading && (
            <div className="text-sm text-gray-400 flex items-center space-x-2">
              <div className="w-4 h-4 border-2 border-primary-500 border-t-transparent rounded-full animate-spin"></div>
              <span>Processing...</span>
            </div>
          )}
        </div>
      </div>

      {error && (
        <div className="mt-4 p-3 bg-red-500/10 border border-red-500/30 rounded-lg text-red-400 text-sm">
          {error}
        </div>
      )}
    </div>
  )
}

export default SystemControl
