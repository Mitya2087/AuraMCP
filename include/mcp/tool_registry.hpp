#pragma once

#include "types.hpp"
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>


namespace mcp {

class ToolRegistry {
    private:
    std::vector<ToolDefinition> tools_;

    public:
    void register_tool(std::string name, std::string description, nlohmann::json schema, ToolHandler handler) {
        for (auto& tool : tools_) {
            if (tool.name == name) {
                tool.description = std::move(description);
                tool.input_schema = std::move(schema);
                tool.handler = std::move(handler);
                return;
            }
        }

        tools_.emplace_back(ToolDefinition{
            name,
            std::move(description),
            std::move(schema),
            std::move(handler)
        });
    }

    std::vector<nlohmann::json> get_all_metadata() const {
        std::vector<nlohmann::json> metadata;
        metadata.reserve(tools_.size());

        for (const auto& tool : tools_) {
            metadata.emplace_back(nlohmann::json{
                {"name", tool.name},
                {"description", tool.description},
                {"inputSchema", tool.input_schema}
            });
        }

        return metadata;
    }

    ToolResult execute(const std::string& name, const nlohmann::json& args) const {
        for (const auto& tool : tools_) {
            if (tool.name == name) {
                ToolContext ctx;
                return tool.handler(args, ctx);
            }
        }

        ToolResult error_result = ToolResult::make_text("Error: Tool not found: " + name);
        error_result.is_error = true;
        return error_result;
    }

    void shrink_to_fit() {
        tools_.shrink_to_fit();
    }
};
}