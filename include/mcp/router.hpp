#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace mcp {

class Server;

class Router {
public:
    explicit Router(Server& server) : server_(server) {}

    std::string on_message(const std::string& message);

private:
    Server& server_;

    std::string on_initialize(const nlohmann::json& req);
    std::string on_tools_list(const nlohmann::json& req);
    std::string on_tools_call(const nlohmann::json& req);
    std::string on_resources_list(const nlohmann::json& req);
    std::string on_resources_read(const nlohmann::json& req);
    std::string on_prompts_list(const nlohmann::json& req);
    std::string on_prompts_get(const nlohmann::json& req);
};

}