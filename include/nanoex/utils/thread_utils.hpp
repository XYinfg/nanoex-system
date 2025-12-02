#pragma once

#include "logger.hpp"
#include <thread>
#include <pthread.h>

#if defined(__linux__)
#include <sched.h>
#endif

namespace nanoex {

/**
 * Pin current thread to a specific CPU core
 * 
 * Note: On macOS this is advisory/limited due to Mach kernel architecture.
 * On Linux this uses sched_setaffinity for hard pinning.
 */
inline bool pin_thread_to_core(int core_id) {
#if defined(__linux__)
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);

    int rc = pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
    if (rc != 0) {
        LOG_ERROR("Failed to pin thread to core {}: error {}", core_id, rc);
        return false;
    }
    LOG_INFO("Thread pinned to core {}", core_id);
    return true;
#elif defined(__APPLE__)
    // macOS doesn't support binding to specific core ID easily via POSIX
    // We can use thread_policy_set but it's complex and often not needed for dev
    // Just logging for now
    LOG_INFO("Thread pinning requested for core {} (Not supported on macOS)", core_id);
    return true;
#else
    LOG_WARN("Thread pinning not supported on this platform");
    return false;
#endif
}

} // namespace nanoex
