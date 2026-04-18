#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <string>

struct JsonNotification {
  std::string jsonrpc = "2.0";
  std::string method;
  std::optional<nlohmann::json> params;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(JsonNotification, jsonrpc, method, params)