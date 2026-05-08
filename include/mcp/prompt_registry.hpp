#pragma once

#include "types.hpp"
#include <nlohmann/json.hpp>
#include <string>
#include <vector>
#include <utility>
#include <optional>

namespace mcp {

class PromptRegistry {
private:
    std::vector<Prompt> prompts_;
    
public:
    void register_prompt(std::string name, std::string desc, std::string text) {
        prompts_.emplace_back(std::move(name), std::move(desc), std::move(text));
    }

    void shrink_to_fit() {
        prompts_.shrink_to_fit();
    }

    nlohmann::json list_prompts() const {
        nlohmann::json list = nlohmann::json::array();
        for (const auto& p : prompts_) {
            list.emplace_back(nlohmann::json {
                {"name", p.name},
                {"description", p.description}
            });
        }
        return list;
    }

    std::optional<std::string> get_prompt(const std::string& name) const {
        for (const auto& p : prompts_) {
            if (p.name == name) {
                return p.template_text;
            }
        }
        return std::nullopt;
    }
};

}