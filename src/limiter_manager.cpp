#include "rate_limiter.h"

LimiterManager::LimiterManager(const Config& config)
    : fixed_window_(config.max_requests, config.window_seconds),
      token_bucket_(config.bucket_capacity, config.refill_rate) {}

bool LimiterManager::process_request(const std::string& client_id, const std::string& algorithm) {
    bool allowed = false;

    // Route request to appropriate rate limiting algorithm
    if (algorithm == "fixed") {
        allowed = fixed_window_.is_allowed(client_id);
    } else if (algorithm == "token") {
        allowed = token_bucket_.is_allowed(client_id);
    } else {
        // Failure or fallback algorithm not specified
        return false;
    }

    // Track global and user level stats thread-safely
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.total_requests++;
        stats_.per_client_counts[client_id]++;
        
        if (allowed) {
            stats_.allowed_requests++;
        } else {
            stats_.rejected_requests++;
        }
    }

    return allowed;
}

Stats LimiterManager::get_stats() {
    // Safely copy and return current statistical state
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_;
}
