import React, { useState, useEffect } from 'react'
import { Zap } from 'lucide-react'

const BenchmarkDisplay = () => {
  const [benchmarks, setBenchmarks] = useState({})

  useEffect(() => {
    const fetchBenchmarks = async () => {
      try {
        const response = await fetch('/api/benchmarks')
        const data = await response.json()
        setBenchmarks(data)
      } catch (error) {
        console.error('Failed to fetch benchmarks:', error)
      }
    }

    fetchBenchmarks()
  }, [])

  return (
    <div className="card">
      <div className="flex items-center space-x-2 mb-4">
        <Zap className="w-5 h-5 text-yellow-400" />
        <h2 className="text-lg font-bold text-white">Performance Benchmarks</h2>
      </div>

      <div className="grid grid-cols-1 md:grid-cols-3 gap-4">
        {Object.entries(benchmarks).map(([key, bench]) => (
          <div
            key={key}
            className="bg-gradient-to-br from-yellow-500/10 to-orange-500/10 border border-yellow-500/20 rounded-lg p-4"
          >
            <div className="text-sm font-medium text-gray-300 mb-1">{bench.name}</div>
            <div className="text-2xl font-bold text-yellow-400 mb-1">
              {bench.avg_latency_ns ? `${bench.avg_latency_ns.toFixed(2)}ns` : bench.throughput}
            </div>
            <div className="text-xs text-gray-400">{bench.description}</div>
          </div>
        ))}
      </div>
    </div>
  )
}

export default BenchmarkDisplay
