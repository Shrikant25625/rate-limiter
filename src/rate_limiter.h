#pragma once

#include <string>
#include <mutex>
#include <unordered_map>
#include <chrono>
#include <utility>

// Structure to hold limits from the config.json
struct Config {
    int max_requests;
    int window_seconds;
    int bucket_capacity;
    int refill_rate; // tokens per second
};

// Abstract RateLimiter interface
class RateLimiter {
public:
    virtual ~RateLimiter() = default;
    // Returns true if the request is ALLOWED, false if RATE_LIMITED
    virtual bool is_allowed(const std::string& client_id) = 0;
};

// Fixed Window Rate Limiter
// Allows N requests per T-second window per client.
class FixedWindowRateLimiter : public RateLimiter {
public:
    FixedWindowRateLimiter(int max_requests, int window_seconds);
    bool is_allowed(const std::string& client_id) override;

private:
    int max_requests_;
    int window_seconds_;
    
    // Key: client_id
    // Value: pair(window_start_timestamp_in_seconds, current_request_count)
    std::unordered_map<std::string, std::pair<long long, int>> client_windows_;
    
    // Mutex to protect client_windows_ map against concurrent access
    std::mutex mutex_;
};

// Token Bucket Rate Limiter
// Smoothly allows requests based on a capacity and a constant refill rate.
class TokenBucketRateLimiter : public RateLimiter {
public:
    TokenBucketRateLimiter(int capacity, int refill_rate);
    bool is_allowed(const std::string& client_id) override;

private:
    int capacity_;
    int refill_rate_;
    
    // Key: client_id
    // Value: pair(current_tokens, last_refill_timestamp_in_seconds)
    std::unordered_map<std::string, std::pair<double, long long>> client_buckets_;
    
    // Mutex to protect client_buckets_ map
    std::mutex mutex_;
};

// Statistics Tracking Structure
struct Stats {
    long long total_requests = 0;
    long long allowed_requests = 0;
    long long rejected_requests = 0;
    std::unordered_map<std::string, int> per_client_counts;
};

// Manages both algorithms and tracks global stats
class LimiterManager {
public:
    LimiterManager(const Config& config);
    
    // Validates the algorithm and applies the specific limiter rules
    bool process_request(const std::string& client_id, const std::string& algorithm);
    
    // Thread-safe fetch of current stats
    Stats get_stats();

private:
    FixedWindowRateLimiter fixed_window_;
    TokenBucketRateLimiter token_bucket_;
    
    Stats stats_;
    std::mutex stats_mutex_; // Protects the stats tracking structures
};
