#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>
#include <variant>

struct JsonResponse {
  std::string jsonrpc = "2.0";
  std::variant<std::monostate, int64_t, std::string> id;
  nlohmann::json result = nullptr;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(JsonResponse, jsonrpc, id,
                                                result)