#pragma once

#include "types.hpp"
#include "tool_registry.hpp"
#include "jsonrpc/jsonRequest.h"
#include "jsonrpc/jsonException.h"
#include <atomic>
#include <functional>
#include <string>
#include <variant>

namespace mcp {

class Router {
    public:
    using MessageSender = std::function<void(const std::string&)>;

    Router(const ToolRegistry& registry, MessageSender sender_cb)
        : registry_(registry), send_message_(std::move(sender_cb)) {}

    void handle_request(const jsonrpc::JsonRequest& request);

    void handle_notification(const std::string& method, const nlohmann::json& params);


    private:
    const ToolRegistry& registry_;
    MessageSender send_message_;

    std::atomic<ServerState> state_{ServerState::PreInit};

    void on_initialize(const jsonrpc::JsonRequest& req);
    void on_tools_list(const jsonrpc::JsonRequest& req);
    void on_tools_call(const jsonrpc::JsonRequest& req);

    void send_error(const jsonrpc::RpcId& id, const jsonrpc::JsonRpcException& error);
};

}