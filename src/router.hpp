#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

class Router
{
    public:
        using Handler = std::function<std::string()>;

        void get(std::string path, Handler handler)
        {
            get_routes_[std::move(path)] = std::move(handler);
        }

        //gibt json body zurück falls route passt, sonst nullopt
        std::optional<std::string> dispatch_get(std::string_view path) const {
            auto it = get_routes_.find(std::string(path));
            if (it != get_routes_.end())
            {
                return it->second();
            }
            return std::nullopt;
        }

    private:
        std::unordered_map<std::string, Handler> get_routes_;
};