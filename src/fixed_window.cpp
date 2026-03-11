#include "rate_limiter.h"

FixedWindowRateLimiter::FixedWindowRateLimiter(int max_requests, int window_seconds)
    : max_requests_(max_requests), window_seconds_(window_seconds) {}

bool FixedWindowRateLimiter::is_allowed(const std::string& client_id) {
    auto now = std::chrono::system_clock::now();
    long long current_window_start = std::chrono::duration_cast<std::chrono::seconds>(
                                         now.time_since_epoch())
                                         .count() / window_seconds_;

    // Protect the client_windows_ map against concurrent access
    std::lock_guard<std::mutex> lock(mutex_);

    auto& window_data = client_windows_[client_id];

    if (window_data.first != current_window_start) {
        // It's a new window, reset the request counter and start timestamp
        window_data.first = current_window_start;
        window_data.second = 0;
    }

    // Check if we are within the allowed limits
    if (window_data.second < max_requests_) {
        window_data.second++;
        return true;
    }

    // Rate limit hit
    return false;
}
