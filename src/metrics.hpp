#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>


struct ServerMetrics 
{
    std::chrono::steady_clock::time_point start_time = std::chrono::steady_clock::now();
    //atomic damit es keine dataraces gibt
    std::atomic<uint64_t> total_requests{0};
    std::atomic<int> active_connections{0};

    uint64_t uptime_seconds() const {
        auto now = std::chrono::steady_clock::now(); //stoppuhr
        return std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count(); //cast zu sec
    }

};


//zählt aktive verbindungen
class ConnectionGuard
{
    private:
        ServerMetrics& metrics_;
    public:
        explicit ConnectionGuard(ServerMetrics& metrics) : metrics_(metrics)
        {
            metrics_.active_connections.fetch_add(1, std::memory_order_relaxed); //fetch_add --> ++, memory_order_relaxed -> schnellste synchronisation
            metrics_.total_requests.fetch_add(1, std::memory_order_relaxed);
        }
        ~ConnectionGuard()
        {
            metrics_.active_connections.fetch_sub(1, std::memory_order_relaxed);
        }
};