# Rate Limiter

A thread-safe rate limiter exposing an HTTP interface, built for high-performance and correctness in C++17. Supports Fixed Window and Token Bucket rate limiting strategies.

## Design Overview
This project implements a modular rate limiter with a decoupled architecture:
1. **Core Algorithms**: Abstracted behind a `RateLimiter` interface.
2. **Manager**: `LimiterManager` delegates requests to the proper algorithm, applies tracking, and manages concurrent data access.
3. **HTTP Interface**: Exposes endpoints via the lightweight header-only `cpp-httplib`.
4. **Configuration**: Limits are seamlessly handled via `nlohmann_json` parsed from a local `config.json`.

## Algorithms Explained

### 1. Fixed Window Rate Limiter
The fixed window algorithm permits at most N requests in a defined T-second tumbling window.
* **Mechanism**: Maps each `client_id` to a start-timestamp and request-count. If the query falls into a new integer window block since the Unix Epoch (`current_time / window_size`), the previous state resets to 1 count. Further requests within the same block increment the count until `max_requests` is hit, rejecting subsequent ones.
* **Pros**: Simple and memory efficient O(1).
* **Cons**: Can admit clustered traffic spikes simultaneously at the boundary of two windows.

### 2. Token Bucket Rate Limiter
The token bucket smoothly guarantees requests don't exceed an average rate over time, with capacity for minor bursts.
* **Mechanism**: Maps each `client_id` to its current token count and a last-refill-timestamp. Each request triggers an instantaneous calculate-and-refill sequence based on `time_elapsed * refill_rate`. If there are tokens ($>= 1.0$), it consumes 1 and allows the request.
* **Pros**: Handles bursty traffic perfectly while maintaining a steady long-term limit.
* **Cons**: Slight floating-point overhead for fractional token calculations.

## Data Structures
* `std::unordered_map` is utilized across the board mapping string `client_id`s to limiting states (Pairs).
* An O(1) Hash Map ensures lookup scaling is practically non-existent as clients increase.
* Metrics tracking uses a parallel map structure for `per_client_counts`.

## Thread Safety Strategy
Concurrency is controlled strictly via `std::mutex` and `std::lock_guard`:
* Lock granularity is kept as small as possible—only locking precisely around bucket hash map mutations and stats increments.
* The atomic fetching of the current time using `std::chrono` happens *outside* the critical region to prevent wasting locking cycles.
* Separate mutexes protect independent subsystems (e.g., `stats_mutex_` operates completely independent from algorithm locks).

## How to Build and Run

### Prerequisites
* CMake 3.14+
* C++17 compliant compiler (GCC/Clang/MSVC)

### Build
```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### Run Server
From the root directory where `config.json` lives:
```bash
./build/rate_server
```

### Run Load Test
In a separate terminal, while the server runs:
```bash
./build/load_test
```

## Tradeoffs and Limitations
* **Memory Bounding**: Without a background cleanup thread, the `unordered_map` grows infinitely if clients never repeat requests. In production, an LRU eviction or TTL expiration policy is necessary.
* **Distributed Limits**: Using single-node standard library synchronizations (`std::mutex`) works perfectly locally, but limits are not distributed across nodes out-of-the-box (requires Redis or Memcached).
* **Lock Contention**: Global mutexes protect granular maps; in extreme high-throughput setups, lock sharding on client id hashes could drastically map contention.
