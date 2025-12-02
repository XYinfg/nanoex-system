import React from 'react'
import { TrendingUp, TrendingDown, Minus } from 'lucide-react'

const StatsCard = ({ title, value, icon, color = 'blue', unit = '', showTrend = false, trend = 'neutral' }) => {
  const colorClasses = {
    blue: 'from-blue-500/20 to-blue-600/20 border-blue-500/30',
    purple: 'from-purple-500/20 to-purple-600/20 border-purple-500/30',
    green: 'from-green-500/20 to-green-600/20 border-green-500/30',
    red: 'from-red-500/20 to-red-600/20 border-red-500/30',
    gray: 'from-gray-500/20 to-gray-600/20 border-gray-500/30'
  }

  const iconColorClasses = {
    blue: 'text-blue-400',
    purple: 'text-purple-400',
    green: 'text-green-400',
    red: 'text-red-400',
    gray: 'text-gray-400'
  }

  const getTrendIcon = () => {
    if (!showTrend) return null
    switch (trend) {
      case 'up':
        return <TrendingUp className="w-4 h-4 text-green-400" />
      case 'down':
        return <TrendingDown className="w-4 h-4 text-red-400" />
      default:
        return <Minus className="w-4 h-4 text-gray-400" />
    }
  }

  return (
    <div className={`bg-gradient-to-br ${colorClasses[color]} border rounded-lg p-4 backdrop-blur-sm`}>
      <div className="flex items-center justify-between mb-2">
        <span className="text-sm font-medium text-gray-300">{title}</span>
        <div className={iconColorClasses[color]}>
          {icon}
        </div>
      </div>
      <div className="flex items-baseline space-x-2">
        <span className="text-2xl font-bold text-white">{value}</span>
        {unit && <span className="text-sm text-gray-400">{unit}</span>}
        {getTrendIcon()}
      </div>
    </div>
  )
}

export default StatsCard
