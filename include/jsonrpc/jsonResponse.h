#pragma once

#include <cstdint>
#include <jsonrpc/jsonException.h>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <variant>

struct ErrorInfo {
  int64_t code;
  std::string message;
  std::optional<nlohmann::json> data;
};

struct JsonResponse {
  std::string jsonrpc = "2.0";
  std::variant<std::monostate, int64_t, std::string> id;
  std::optional<nlohmann::json> result;
  std::optional<ErrorInfo> error;

  bool isError() const { return error.has_value(); }
  bool isSuccess() const { return result.has_value(); }
};

inline void to_json(nlohmann::json &json, const ErrorInfo &obj) {
  json = nlohmann::json{{"code", obj.code}, {"message", obj.message}};
  if (obj.data) {
    json["data"] = *obj.data;
  }
}

inline void from_json(const nlohmann::json &json, ErrorInfo &obj) {
  if (!json.contains("code")) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing required field 'code'",
                           nlohmann::json{{"argument", "code"}});
  }
  if (!json.contains("message")) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Missing required field 'message'",
                           nlohmann::json{{"argument", "message"}});
  }

  obj.code = json["code"];
  obj.message = json["message"];
  if (json.contains("data")) {
    obj.data = json["data"];
  }
}

inline void to_json(nlohmann::json &json, const JsonResponse &obj) {
  json = {{"jsonrpc", obj.jsonrpc}};

  if (std::holds_alternative<int64_t>(obj.id)) {
    json["id"] = std::get<int64_t>(obj.id);
  } else if (std::holds_alternative<std::string>(obj.id)) {
    json["id"] = std::get<std::string>(obj.id);
  } else {
    json["id"] = nullptr;
  }

  if (obj.error) {
    nlohmann::json error_json;
    to_json(error_json, *obj.error);
    json["error"] = error_json;
  } else if (obj.result) {
    json["result"] = *obj.result;
  } else {
    json["result"] = nullptr;
  }
}

inline void from_json(const nlohmann::json &json, JsonResponse &obj) {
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

  bool has_result = json.contains("result");
  bool has_error = json.contains("error");

  if (!has_result && !has_error) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Response must contain 'result' or 'error'");
  }
  if (has_result && has_error) {
    throw JsonRpcException(RpcErrorCode::InvalidRequest,
                           "Response MUST NOT contain both 'result' and 'error'");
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

  if (has_result) {
    obj.result = json["result"];
  }
  if (has_error) {
    obj.error = json["error"].get<ErrorInfo>();
  }
}