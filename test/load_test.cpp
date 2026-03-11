#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <random>
#include <chrono>

#include <nlohmann/json.hpp>
#include <httplib.h>

using json = nlohmann::json;

void client_thread_func(int id, int num_requests) {
    httplib::Client cli("localhost", 8080);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> client_dist(1, 5); // Simulating 5 users
    std::uniform_int_distribution<> algo_dist(0, 1);
    
    std::string algorithms[] = {"fixed", "token"};

    for (int i = 0; i < num_requests; ++i) {
        std::string client_id = "client_" + std::to_string(client_dist(gen));
        std::string algorithm = algorithms[algo_dist(gen)];
        
        std::string path = "/request?client_id=" + client_id + "&algorithm=" + algorithm;
        
        if (auto res = cli.Post(path)) {
            json res_json = json::parse(res->body);
            std::cout << "[Test Thread " << id << "] " 
                      << res_json["client_id"].get<std::string>() << " (" 
                      << res_json["algorithm"].get<std::string>() << ") -> " 
                      << res_json["result"].get<std::string>() << "\n";
        } else {
            std::cerr << "[Test Thread " << id << "] Error: " << res.error() << "\n";
        }
        
        // Fast burst delay
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

int main() {
    std::cout << "Starting Concurrency Test Harness...\n";

    int num_threads = 5;
    int requests_per_thread = 20; // 5 * 20 = 100 requests total

    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(client_thread_func, i, requests_per_thread);
    }

    for (auto& t : threads) {
        t.join();
    }

    std::cout << "\nLoad test completed. Fetching stats via /stats...\n";

    httplib::Client cli("localhost", 8080);
    if (auto res = cli.Get("/stats")) {
        std::cout << "\n--- Final Summary Stats ---\n";
        json stat_json = json::parse(res->body);
        std::cout << stat_json.dump(4) << std::endl;
    } else {
        std::cerr << "Could not fetch stats. Ensure server is running.\n";
    }

    return 0;
}
