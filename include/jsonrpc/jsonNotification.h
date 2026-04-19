#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <string>

struct JsonNotification {
  std::string jsonrpc = "2.0";
  std::string method;
  std::optional<nlohmann::json> params;
};

inline void to_json(nlohmann::json& json, const JsonNotification& obj) {
  json = nlohmann::json{{"jsonrpc", obj.jsonrpc}, {"method", obj.method}};
  if (obj.params) {
    json["params"] = *obj.params;
  }
}

inline void from_json(const nlohmann::json& json, JsonNotification& obj) {
  obj.jsonrpc = json.value("jsonrpc", "2.0");
  obj.method = json.value("method", "");
  if (json.contains("params") && !json["params"].is_null()) {
    obj.params = json["params"];
  }
}