#pragma once

#include "types.hpp"
#include <nlohmann/json.hpp>
#include <string>
#include <vector>
#include <utility>
#include <optional>

namespace mcp {

class ResourceRegistry {
private:
    std::vector<Resource> resources_;
    
public:
    void register_resource(std::string uri, std::string name, std::string mimeType, std::string text) {
        resources_.emplace_back(std::move(uri), std::move(name), std::move(mimeType), std::move(text));
    }

    void shrink_to_fit() {
        resources_.shrink_to_fit();
    }

    nlohmann::json list_resources() const {
        nlohmann::json list = nlohmann::json::array();
        for (const auto& res : resources_) {
            list.emplace_back(nlohmann::json {
                {"uri", res.uri},
                {"name", res.name},
                {"mimeType", res.mimeType}
            });
        }
        return list;
    }

    std::optional<std::string> read_resource(const std::string& uri) const {
        for (const auto& res : resources_) {
            if (res.uri == uri) {
                return res.text;
            }
        }
        return std::nullopt;
    }
};

}