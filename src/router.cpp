#include "mcp/router.hpp"
#include "mcp/server.hpp"
#include <jsonrpc/parser.h>

namespace mcp {

std::string Router::on_message(const std::string& message) {
    try {
        auto messages = jsonrpc::JsonRpcParser::parse(message);

        if (messages.empty()) return "";

        const auto& first_msg = messages[0];

        return std::visit([this](auto&& arg) -> std::string {
            using T = std::decay_t<decltype(arg)>;
            
            if constexpr (std::is_same_v<T, jsonrpc::JsonRequest>) {
                nlohmann::json j_req = arg; 
                const std::string& method = arg.method;

                if (method == "initialize") return this->on_initialize(j_req);
                if (method == "tools/list") return this->on_tools_list(j_req);
                if (method == "tools/call") return this->on_tools_call(j_req);
                if (method == "resources/list") return this->on_resources_list(j_req);
                if (method == "resources/read") return this->on_resources_read(j_req);
                if (method == "prompts/list") return this->on_prompts_list(j_req);
                if (method == "prompts/get") return this->on_prompts_get(j_req);
                
                if (method == "ping") {
                    nlohmann::json response = {
                        {"jsonrpc", "2.0"},
                        {"id", j_req["id"]},
                        {"result", nlohmann::json::object()}
                    };
                    return response.dump();
                }

                nlohmann::json err_res = {
                    {"jsonrpc", "2.0"},
                    {"id", j_req["id"]},
                    {"error", {
                        {"code", static_cast<int>(jsonrpc::RpcErrorCode::MethodNotFound)}, 
                        {"message", "Method not found"}
                    }}
                };
                return err_res.dump();
            }
            else if constexpr (std::is_same_v<T, jsonrpc::JsonNotification>) {
                return "";
            }
            
            return "";

        }, first_msg);

    } catch (const jsonrpc::JsonRpcException& e) {
        nlohmann::json err_res = {
            {"jsonrpc", "2.0"},
            {"id", nullptr},
            {"error", {{"code", e.code}, {"message", e.what()}}}
        };
        if (e.data) {
            err_res["error"]["data"] = *e.data;
        }
        return err_res.dump();
    } catch (...) {
        return "";
    }
}

std::string Router::on_initialize(const nlohmann::json& req) {
    nlohmann::json response = {
        {"jsonrpc", "2.0"},
        {"id", req["id"]},
        {"result", {
            {"protocolVersion", "2024-11-05"},
            {"capabilities", {
                {"tools", {{"listChanged", false}}},
                {"resources", {{"listChanged", false}}},
                {"prompts", {{"listChanged", false}}}
            }},
            {"serverInfo", {
                {"name", "AuraMCP_Core"},
                {"version", "0.1.0"}
            }}
        }}
    };
    return response.dump();
}

std::string Router::on_tools_list(const nlohmann::json& req) {
    nlohmann::json response = {
        {"jsonrpc", "2.0"},
        {"id", req["id"]},
        {"result", {{"tools", server_.get_tools().get_all_metadata()}}}
    };
    return response.dump();
}

std::string Router::on_tools_call(const nlohmann::json& req) {
    std::string tool_name = req["params"]["name"];
    nlohmann::json tool_args = req["params"].value("arguments", nlohmann::json::object());

    ToolResult result = server_.get_tools().execute(tool_name, tool_args);

    nlohmann::json response = {
        {"jsonrpc", "2.0"},
        {"id", req["id"]},
        {"result", {
            {"content", std::move(result.content)},
            {"isError", result.is_error}
        }}
    };
    return response.dump();
}

std::string Router::on_resources_list(const nlohmann::json& req) {
    nlohmann::json response = {
        {"jsonrpc", "2.0"},
        {"id", req["id"]},
        {"result", server_.get_resources().list_resources()}
    };
    return response.dump();
}

std::string Router::on_resources_read(const nlohmann::json& req) {
    const std::string uri = req["params"]["uri"];
    auto content = server_.get_resources().read_resource(uri);

    if (!content.has_value()) {
        nlohmann::json err_res = {
            {"jsonrpc", "2.0"},
            {"id", req["id"]},
            {"error", {
                {"code", -32602},
                {"message", "Resource not found: " + uri}
            }}
        };
        return err_res.dump();
    }

    nlohmann::json response = {
        {"jsonrpc", "2.0"},
        {"id", req["id"]},
        {"result", {
            {"contents", nlohmann::json::array({{
                {"uri", uri},
                {"mimeType", "text/plain"},
                {"text", std::move(*content)}
            }})}
        }}
    };
    return response.dump();
}

std::string Router::on_prompts_list(const nlohmann::json& req) {
    nlohmann::json response = {
        {"jsonrpc", "2.0"},
        {"id", req["id"]},
        {"result", server_.get_prompts().list_prompts()}
    };
    return response.dump();
}

std::string Router::on_prompts_get(const nlohmann::json& req) {
    const std::string name = req["params"]["name"];
    auto text = server_.get_prompts().get_prompt(name);

    if (!text.has_value()) {
        nlohmann::json err_res = {
            {"jsonrpc", "2.0"},
            {"id", req["id"]},
            {"error", {
                {"code", -32602},
                {"message", "Prompt not found: " + name}
            }}
        };
        return err_res.dump();
    }

    nlohmann::json response = {
        {"jsonrpc", "2.0"},
        {"id", req["id"]},
        {"result", {
            {"description", name},
            {"messages", nlohmann::json::array({{
                {"role", "user"},
                {"content", nlohmann::json::array({{
                    {"type", "text"},
                    {"text", std::move(*text)}
                }})}
            }})}
        }}
    };
    return response.dump();
}

}