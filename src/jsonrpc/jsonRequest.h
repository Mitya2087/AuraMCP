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

inline void to_json(nlohmann::json& json, const JsonRequest& obj) {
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

inline void from_json(const nlohmann::json& json, JsonRequest& obj) {
  obj.jsonrpc = json.value("jsonrpc", "2.0");
  if (json["id"].is_string()) {
    obj.id = json["id"].get<std::string>();
  } else if (json["id"].is_number_integer()) {
    obj.id = json["id"].get<int64_t>();
  } else {
    obj.id = std::monostate{};
  }
  obj.method = json.value("method", "");
  if (json.contains("params") && !json["params"].is_null()) {
    obj.params = json["params"];
  }
}