#pragma once

#include <format>
#include "../router.hpp"
#include "../metrics.hpp"


namespace api
{
    //routen speichern
    inline void register_status_routes(Router& router, const ServerMetrics& metrics)
    {
        router.get("/api/status", [&metrics](){
            return std::format(
                R"({{"status":"online","uptime_seconds":{},"active_connections":{},"total_requests":{}}})",
                metrics.uptime_seconds(),
                metrics.active_connections.load(),
                metrics.total_requests.load()
            );
        });

        router.get("/api/health", []() {
            return R"({"healthy":true})";
        });
    }
}