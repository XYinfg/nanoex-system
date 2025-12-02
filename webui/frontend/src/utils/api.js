const API_BASE = '/api'

export const fetchStatus = async () => {
  const response = await fetch(`${API_BASE}/status`)
  if (!response.ok) {
    throw new Error('Failed to fetch status')
  }
  return response.json()
}

export const startSystem = async (config) => {
  const response = await fetch(`${API_BASE}/start`, {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json'
    },
    body: JSON.stringify(config)
  })

  if (!response.ok) {
    const error = await response.json()
    throw new Error(error.detail || 'Failed to start system')
  }

  return response.json()
}

export const stopSystem = async () => {
  const response = await fetch(`${API_BASE}/stop`, {
    method: 'POST'
  })

  if (!response.ok) {
    const error = await response.json()
    throw new Error(error.detail || 'Failed to stop system')
  }

  return response.json()
}

export const fetchOrderBook = async () => {
  const response = await fetch(`${API_BASE}/orderbook`)
  if (!response.ok) {
    throw new Error('Failed to fetch order book')
  }
  return response.json()
}

export const fetchTrades = async () => {
  const response = await fetch(`${API_BASE}/trades`)
  if (!response.ok) {
    throw new Error('Failed to fetch trades')
  }
  return response.json()
}

export const fetchLogs = async (limit = 50) => {
  const response = await fetch(`${API_BASE}/logs?limit=${limit}`)
  if (!response.ok) {
    throw new Error('Failed to fetch logs')
  }
  return response.json()
}

export const fetchBenchmarks = async () => {
  const response = await fetch(`${API_BASE}/benchmarks`)
  if (!response.ok) {
    throw new Error('Failed to fetch benchmarks')
  }
  return response.json()
}
