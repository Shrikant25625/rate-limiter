#include "rate_limiter.h"
#include <algorithm>

TokenBucketRateLimiter::TokenBucketRateLimiter(int capacity, int refill_rate)
    : capacity_(capacity), refill_rate_(refill_rate) {}

bool TokenBucketRateLimiter::is_allowed(const std::string& client_id) {
    auto now = std::chrono::system_clock::now();
    long long current_time_sec = std::chrono::duration_cast<std::chrono::seconds>(
                                     now.time_since_epoch())
                                     .count();

    // Protect the token bucket map from concurrent thread access
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = client_buckets_.find(client_id);
    if (it == client_buckets_.end()) {
        // Initial request for client is received, create full bucket map, and consume 1 point.
        client_buckets_[client_id] = {capacity_ - 1.0, current_time_sec};
        return true;
    }

    auto& bucket_data = it->second;
    double& tokens = bucket_data.first;
    long long& last_refill = bucket_data.second;

    // Refill bucket based on time passed
    long long time_elapsed = current_time_sec - last_refill;
    if (time_elapsed > 0) {
        // Calculate new tokens bounded by bucket capacity
        tokens = std::min(static_cast<double>(capacity_), tokens + time_elapsed * refill_rate_);
        last_refill = current_time_sec;
    }

    // Consume the token if available
    if (tokens >= 1.0) {
        tokens -= 1.0;
        return true;
    }

    // Bucket limit reached, rate limit
    return false;
}
