#pragma once

#include <cstdint>
#include <jsonrpc/jsonException.h>
#include <nlohmann/json.hpp>
#include <string>
#include <variant>

namespace jsonrpc {

using RpcId = std::variant<std::monostate, int64_t, std::string>;

inline void to_json(nlohmann::json &json, const RpcId &id) {
  if (std::holds_alternative<int64_t>(id)) {
    json = std::get<int64_t>(id);
  } else if (std::holds_alternative<std::string>(id)) {
    json = std::get<std::string>(id);
  } else {
    json = nullptr;
  }
}

inline void from_json(const nlohmann::json &json, RpcId &id) {
  if (json.is_null()) {
    id = std::monostate{};
  } else if (json.is_string()) {
    id = json.get<std::string>();
  } else if (json.is_number_integer()) {
    id = json.get<int64_t>();
  } else {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "id MUST be String, Number, or Null");
  }
}

} // namespace jsonrpc
