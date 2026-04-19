#pragma once

#include <string>
#include <vector>
#include <functional>
#include <nlohmann/json.hpp>

namespace mcp {

enum class ServerState {
    PreInit,
    AwaitingInitialized,
    Running,
    Shutdown
};

struct ToolContext {

};

struct ToolResult {
    std::vector<nlohmann::json> content;
    bool is_error = false;

    static ToolResult make_text(const std::string& text) {
        return { {{{"type", "text"}, {"text", text}}}, false};
    }

    static ToolResult make_error(const std::string& error) {
        return { {{{"type", "text"}, {"text", error}}}, true};
    }
};

using ToolHandler = std::function<ToolResult(const nlohmann::json& args, ToolContext& ctx)>;

struct ToolDefinition {
    std::string name;
    std::string description;
    nlohmann::json input_schema;
    ToolHandler handler;
};

}