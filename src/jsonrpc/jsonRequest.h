#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <variant>

struct JsonRequest {
  std::string jsonrpc = "2.0";
  std::variant<std::monostate, int64_t, std::string> id;
  std::string method;
  std::optional<nlohmann::json> params;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(JsonRequest, jsonrpc, method, params, id)