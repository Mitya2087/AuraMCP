#pragma once

#include "types.hpp"
#include <mutex>
#include <stdexcept>
#include <string>
#include <shared_mutex>
#include <utility>
#include <vector>


namespace mcp {

class ToolRegistry {
    private:
    mutable std::shared_mutex rw_mutex_;
    std::vector<ToolDefinition> tools_;

    public:
    void register_tool(std::string name, std::string description, nlohmann::json schema, ToolHandler handler) {
        std::unique_lock write_lock(rw_mutex_);
        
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
        std::shared_lock read_lock(rw_mutex_);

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
        std::shared_lock read_lock(rw_mutex_);

        for (const auto& tool : tools_) {
            if (tool.name == name) {
                ToolContext ctx;
                return tool.handler(args, ctx);
            }
        }

        throw std::out_of_range("Tool not found: " + name);
    }

    void shrink_to_fit() {
        std::unique_lock write_lock(rw_mutex_);
        tools_.shrink_to_fit();
    }
};
}