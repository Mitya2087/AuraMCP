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

struct Prompt {
    std::string name;
    std::string description;
    std::string template_text;

    Prompt(std::string n, std::string d, std::string t)
        : name(std::move(n)), description(std::move(d)), template_text(std::move(t)) {}
};

struct Resource {
    std::string uri;
    std::string name;
    std::string mimeType;
    std::string text;

    Resource(std::string u, std::string n, std::string m, std::string t)
        : uri(std::move(u)), name(std::move(n)), mimeType(std::move(m)), text(std::move(t)) {}
};
}