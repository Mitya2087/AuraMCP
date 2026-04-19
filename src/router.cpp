#include <mcp/router.hpp>
#include <iostream>
#include <thread>

namespace mcp {

void assign_id(nlohmann::json& j, const jsonrpc::RpcId& id) {
    std::visit([&j](auto&& arg) {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, std::monostate>) {
            j["id"] = nullptr;
        } else {
            j["id"] = arg;
        }
    }, id);
}

void Router::send_error(const jsonrpc::RpcId& id, const jsonrpc::JsonRpcException& error) {
    nlohmann::json err_obj = {
        {"code", error.code}, 
        {"message", error.what()}
    };

    if (error.data.has_value()) {
        err_obj["data"] = error.data.value();
    }

    nlohmann::json response = {
        {"jsonrpc", "2.0"},
        {"error", err_obj}
    };

    assign_id(response, id);
    send_message_(response.dump());
}

void Router::handle_request(const jsonrpc::JsonRequest& request) {
    auto curr_state = state_.load(std::memory_order_acquire);

    if (curr_state == ServerState::PreInit && request.method != "initialize") {
        send_error(request.id, jsonrpc::JsonRpcException{
            jsonrpc::RpcErrorCode::InvalidRequest,
            "Server not initialized"
        });
        return;
    }

    if (request.method == "initialize") {
        on_initialize(request);
    } 
    else if (request.method == "ping") {
        nlohmann::json response = { {"jsonrpc", "2.0"}, {"result", nlohmann::json::object()} };
        assign_id(response, request.id);
        send_message_(response.dump());
    }
    else if (request.method == "tools/list") {
        on_tools_list(request);
    }
    else if (request.method == "tools/call") {
        on_tools_call(request);
    }
    else {
        send_error(request.id, jsonrpc::JsonRpcException{
            jsonrpc::RpcErrorCode::MethodNotFound,
            "Method not found: " + request.method
        });
    }
}

void Router::handle_notification(const std::string& method, const nlohmann::json& params) {
    if (method == "notifications/initialized" && state_.load() == ServerState::AwaitingInitialized) {
        state_.store(ServerState::Running, std::memory_order_release);
    }
}

void Router::on_initialize(const jsonrpc::JsonRequest& req) {
    nlohmann::json result = {
        {"protocolVersion", "2024-11-05"},
        {"capabilities", {
            {"tools", { {"listChanged", false} }}
        }},
        {"serverInfo", {
            {"name", "AuraMCP_Core"},
            {"version", "0.1.0"}
        }}
    };

    nlohmann::json response = { {"jsonrpc", "2.0"}, {"result", result} };
    assign_id(response, req.id);
    send_message_(response.dump());
    
    state_.store(ServerState::AwaitingInitialized, std::memory_order_release);
}

void Router::on_tools_list(const jsonrpc::JsonRequest& req) {
    nlohmann::json result = {
        {"tools", registry_.get_all_metadata()}
    };

    nlohmann::json response = { {"jsonrpc", "2.0"}, {"result", result} };
    assign_id(response, req.id);
    send_message_(response.dump());
}

void Router::on_tools_call(const jsonrpc::JsonRequest& req) {
    if (!req.params.has_value() || !req.params.value().contains("name")) {
        send_error(req.id, jsonrpc::JsonRpcException{
            jsonrpc::RpcErrorCode::InvalidParams,
            "Invalid params for tools/call"
        });
        return;
    }

    std::string tool_name = req.params.value()["name"];
    nlohmann::json tool_args = req.params.value().value("arguments", nlohmann::json::object());
    
    auto request_id = req.id;

    std::thread([this, name = std::move(tool_name), args = std::move(tool_args), req_id = std::move(request_id)]() {
        try {
            ToolResult result = registry_.execute(name, args);
            
            nlohmann::json response = {
                {"jsonrpc", "2.0"},
                {"result", {
                    {"content", result.content},
                    {"isError", result.is_error}
                }}
            };
            assign_id(response, req_id);
            send_message_(response.dump());
        } 
        catch (const std::exception& e) {
            send_error(req_id, jsonrpc::JsonRpcException{
                jsonrpc::RpcErrorCode::InternalError,
                std::string("Tool execution exception: ") + e.what()
            });
        }
    }).detach();
}

} // namespace mcp