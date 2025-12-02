import React, { useState, useEffect, useRef } from 'react'
import { Terminal, Download } from 'lucide-react'

const LogViewer = () => {
  const [logs, setLogs] = useState([])
  const [autoScroll, setAutoScroll] = useState(true)
  const logContainerRef = useRef(null)

  useEffect(() => {
    const fetchLogs = async () => {
      try {
        const response = await fetch('/api/logs?limit=50')
        const data = await response.json()
        setLogs(data.logs)
      } catch (error) {
        console.error('Failed to fetch logs:', error)
      }
    }

    fetchLogs()
    const interval = setInterval(fetchLogs, 2000)
    return () => clearInterval(interval)
  }, [])

  useEffect(() => {
    if (autoScroll && logContainerRef.current) {
      logContainerRef.current.scrollTop = logContainerRef.current.scrollHeight
    }
  }, [logs, autoScroll])

  const getLogClass = (message) => {
    if (message.includes('[error]')) return 'text-red-400'
    if (message.includes('[warn]')) return 'text-yellow-400'
    if (message.includes('[info]')) return 'text-blue-400'
    return 'text-gray-300'
  }

  const downloadLogs = () => {
    const logText = logs.map(log => `[${log.timestamp}] ${log.message}`).join('\n')
    const blob = new Blob([logText], { type: 'text/plain' })
    const url = URL.createObjectURL(blob)
    const a = document.createElement('a')
    a.href = url
    a.download = `nanoex-logs-${new Date().toISOString()}.txt`
    a.click()
    URL.revokeObjectURL(url)
  }

  return (
    <div className="card">
      <div className="flex items-center justify-between mb-4">
        <div className="flex items-center space-x-2">
          <Terminal className="w-5 h-5 text-primary-400" />
          <h2 className="text-lg font-bold text-white">System Logs</h2>
          <span className="text-sm text-gray-400">({logs.length} entries)</span>
        </div>

        <div className="flex items-center space-x-3">
          <label className="flex items-center space-x-2 text-sm text-gray-300 cursor-pointer">
            <input
              type="checkbox"
              checked={autoScroll}
              onChange={(e) => setAutoScroll(e.target.checked)}
              className="rounded bg-gray-700 border-gray-600"
            />
            <span>Auto-scroll</span>
          </label>

          <button
            onClick={downloadLogs}
            className="px-3 py-1 bg-gray-700 hover:bg-gray-600 rounded-lg flex items-center space-x-2 text-sm transition-colors"
          >
            <Download className="w-4 h-4" />
            <span>Download</span>
          </button>
        </div>
      </div>

      <div
        ref={logContainerRef}
        className="bg-gray-900 rounded-lg p-4 font-mono text-sm h-64 overflow-y-auto border border-gray-700"
      >
        {logs.length === 0 ? (
          <div className="text-gray-500 text-center py-8">No logs available</div>
        ) : (
          logs.map((log, index) => (
            <div key={index} className="hover:bg-gray-800/50 px-2 py-1 rounded">
              <span className="text-gray-500 mr-2">
                {new Date(log.timestamp).toLocaleTimeString()}
              </span>
              <span className={getLogClass(log.message)}>{log.message}</span>
            </div>
          ))
        )}
      </div>
    </div>
  )
}

export default LogViewer
