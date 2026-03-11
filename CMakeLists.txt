cmake_minimum_required(VERSION 3.14)
project(RateLimiter CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Enable thread sanitizer for debug builds (useful for testing concurrency)
# set(CMAKE_CXX_FLAGS "-fsanitize=thread -g")

include(FetchContent)

# Fetch nlohmann_json
FetchContent_Declare(json
  URL https://github.com/nlohmann/json/releases/download/v3.11.2/json.tar.xz
)
FetchContent_MakeAvailable(json)

# Fetch cpp-httplib
FetchContent_Declare(
  httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG v0.14.1
)
FetchContent_MakeAvailable(httplib)

# Server Executable
add_executable(rate_server
    src/main.cpp
    src/fixed_window.cpp
    src/token_bucket.cpp
    src/limiter_manager.cpp
)
target_include_directories(rate_server PRIVATE src)
target_link_libraries(rate_server PRIVATE nlohmann_json::nlohmann_json httplib::httplib pthread)

# Load Test Executable
add_executable(load_test test/load_test.cpp)
target_link_libraries(load_test PRIVATE nlohmann_json::nlohmann_json httplib::httplib pthread)
