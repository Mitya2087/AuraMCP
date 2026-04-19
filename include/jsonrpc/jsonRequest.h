#pragma once

#include <cstdint>
#include <jsonrpc/jsonException.h>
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

inline void to_json(nlohmann::json &json, const JsonRequest &obj) {
  json = {{"jsonrpc", obj.jsonrpc}, {"method", obj.method}};
  if (std::holds_alternative<int64_t>(obj.id)) {
    json["id"] = std::get<int64_t>(obj.id);
  } else if (std::holds_alternative<std::string>(obj.id)) {
    json["id"] = std::get<std::string>(obj.id);
  } else {
    json["id"] = nullptr;
  }
  if (obj.params) {
    json["params"] = *obj.params;
  }
}

inline void from_json(const nlohmann::json &json, JsonRequest &obj) {
  if (!json.contains("jsonrpc") || !json["jsonrpc"].is_string()) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing or invalid 'jsonrpc' field",
                           nlohmann::json{{"argument", "jsonrpc"}});
  }
  if (json["jsonrpc"].get<std::string>() != "2.0") {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Invalid jsonrpc version",
                           nlohmann::json{{"argument", "jsonrpc"}});
  }
  if (!json.contains("id")) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing required field 'id'",
                           nlohmann::json{{"argument", "id"}});
  }
  if (!json.contains("method") || !json["method"].is_string()) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing or invalid 'method' field",
                           nlohmann::json{{"argument", "method"}});
  }

  obj.jsonrpc = json["jsonrpc"];
  if (json["id"].is_null()) {
    obj.id = std::monostate{};
  } else if (json["id"].is_string()) {
    obj.id = json["id"].get<std::string>();
  } else if (json["id"].is_number_integer()) {
    obj.id = json["id"].get<int64_t>();
  } else {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "id MUST be String, Number, or Null");
  }
  obj.method = json["method"];
  if (json.contains("params")) {
    if (!json["params"].is_array() && !json["params"].is_object()) {
      throw JsonRpcException(RpcErrorCode::InvalidRequest,
                             "params MUST be Array or Object");
    }
    obj.params = json["params"];
  }
}