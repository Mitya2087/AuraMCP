#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <variant>

struct JsonError {
  std::string jsonrpc = "2.0";
  std::variant<std::monostate, int64_t, std::string> id;
  struct ErrorInfo {
    int64_t code;
    std::string message;
    std::optional<nlohmann::json> data;
  };
  ErrorInfo error;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(JsonError::ErrorInfo, code, message, data)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(JsonError, jsonrpc, id, error)