#include <iostream>
#include <fstream>
#include <string>
#include <chrono>

#include "rate_limiter.h"
#include <nlohmann/json.hpp>
#include <httplib.h>

using json = nlohmann::json;

// Helper function to loosely read config values with defaults
Config load_config(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Warning: Could not open " << filename << ". Using default config.\n";
        return {10, 60, 10, 1}; // Default config
    }
    
    json j;
    file >> j;
    return {
        j.value("max_requests", 10),
        j.value("window_seconds", 60),
        j.value("bucket_capacity", 10),
        j.value("refill_rate", 1)
    };
}

int main() {
    Config config = load_config("config.json");
    LimiterManager manager(config);
    httplib::Server svr;

    svr.Post("/request", [&](const httplib::Request& req, httplib::Response& res) {
        std::string client_id = req.has_param("client_id") ? req.get_param_value("client_id") : "unknown";
        std::string algorithm = req.has_param("algorithm") ? req.get_param_value("algorithm") : "fixed";

        auto now = std::chrono::system_clock::now();
        // Capture timestamp in ms
        long long timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();

        bool allowed = manager.process_request(client_id, algorithm);
        std::string result = allowed ? "ALLOWED" : "RATE_LIMITED";

        // Requirement: "For every request print: timestamp, client_id, algorithm, result"
        std::cout << timestamp << ", " << client_id << ", " << algorithm << ", " << result << std::endl;

        json j_res;
        j_res["timestamp"] = std::to_string(timestamp);
        j_res["client_id"] = client_id;
        j_res["algorithm"] = algorithm;
        j_res["result"] = result;

        res.set_content(j_res.dump(), "application/json");
        if (!allowed) {
            res.status = 429; // Rate Limited status code HTTP
        }
    });

    svr.Get("/stats", [&](const httplib::Request& req, httplib::Response& res) {
        Stats current_stats = manager.get_stats();

        json j_res;
        j_res["total_requests"] = current_stats.total_requests;
        j_res["allowed_requests"] = current_stats.allowed_requests;
        j_res["rejected_requests"] = current_stats.rejected_requests;
        j_res["per_client_counts"] = json(current_stats.per_client_counts);

        res.set_content(j_res.dump(4), "application/json");
    });

    std::cout << "Starting Rate Limiter Server on port 8080..." << std::endl;
    // Listening strictly on localhost for safe local setup. Update to 0.0.0.0 for external exposure.
    svr.listen("localhost", 8080);
    return 0;
}
