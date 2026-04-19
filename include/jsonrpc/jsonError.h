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

inline void to_json(nlohmann::json &json, const JsonError::ErrorInfo &obj) {
  json = nlohmann::json{{"code", obj.code}, {"message", obj.message}};
  if (obj.data) {
    json["data"] = *obj.data;
  }
}

inline void from_json(const nlohmann::json &json, JsonError::ErrorInfo &obj) {
  obj.code = json.value("code", 0LL);
  obj.message = json.value("message", "");
  if (json.contains("data") && !json["data"].is_null()) {
    obj.data = json["data"];
  }
}

inline void to_json(nlohmann::json &json, const JsonError &obj) {
  json = {{"jsonrpc", obj.jsonrpc}};
  if (std::holds_alternative<int64_t>(obj.id)) {
    json["id"] = std::get<int64_t>(obj.id);
  } else if (std::holds_alternative<std::string>(obj.id)) {
    json["id"] = std::get<std::string>(obj.id);
  } else {
    json["id"] = nullptr;
  }
  to_json(json["error"], obj.error);
}

inline void from_json(const nlohmann::json &json, JsonError &obj) {
  obj.jsonrpc = json.value("jsonrpc", "2.0");
  from_json(json["error"], obj.error);
  if (json["id"].is_string()) {
    obj.id = json["id"].get<std::string>();
  } else if (json["id"].is_number_integer()) {
    obj.id = json["id"].get<int64_t>();
  } else {
    obj.id = std::monostate{};
  }
}