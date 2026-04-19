#pragma once

#include "types.hpp"
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <shared_mutex>
#include <vector>

namespace mcp {

class ToolRegistry {
    private:
    mutable std::shared_mutex rw_mutex_;
    std::unordered_map<std::string, ToolDefinition> tools_;

    public:
    void register_tool(std::string name, std::string description, nlohmann::json schema, ToolHandler handler) {
        std::unique_lock write_lock(rw_mutex_);

        tools_.insert_or_assign(name, ToolDefinition{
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

        for (const auto& [_, tool] : tools_) {
            metadata.push_back({
                {"name", tool.name},
                {"description", tool.description},
                {"inputSchema", tool.input_schema}
            });
        }

        return metadata;
    }

    ToolResult execute(const std::string& name, const nlohmann::json& args) const {
        std::shared_lock read_lock(rw_mutex_);

        auto it = tools_.find(name);
        if (it == tools_.end()) {
            throw std::out_of_range("Tool not found: " + name);
        }

        ToolContext ctx;
        return it->second.handler(args, ctx);
    }
};
}