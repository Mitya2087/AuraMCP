#include <gtest/gtest.h>

#include <jsonrpc/jsonException.h>
#include <jsonrpc/parser.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace jsonrpc;

// ============================================================================
// §4 Request Object
// ============================================================================

TEST(RequestTest, ValidRequestWithPositionalParams) {
  std::string raw =
      R"({"jsonrpc": "2.0", "method": "subtract", "params": [42, 23], "id": 1})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.jsonrpc, "2.0");
  EXPECT_EQ(req.method, "subtract");
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), 1);
  ASSERT_TRUE(req.params.has_value());
  EXPECT_TRUE(req.params->is_array());
  EXPECT_EQ((*req.params)[0], 42);
  EXPECT_EQ((*req.params)[1], 23);
}

TEST(RequestTest, ValidRequestWithNamedParams) {
  std::string raw =
      R"({"jsonrpc": "2.0", "method": "subtract", "params": {"subtrahend": 23, "minuend": 42}, "id": 3})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "subtract");
  ASSERT_TRUE(req.params.has_value());
  EXPECT_TRUE(req.params->is_object());
  EXPECT_EQ((*req.params)["subtrahend"], 23);
  EXPECT_EQ((*req.params)["minuend"], 42);
}

TEST(RequestTest, ValidRequestWithoutParams) {
  std::string raw = R"({"jsonrpc": "2.0", "method": "get_data", "id": "9"})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "get_data");
  EXPECT_FALSE(req.params.has_value());
  ASSERT_TRUE(std::holds_alternative<std::string>(req.id));
  EXPECT_EQ(std::get<std::string>(req.id), "9");
}

TEST(RequestTest, RequestWithStringId) {
  std::string raw =
      R"({"jsonrpc": "2.0", "id": "uuid-1234-5678", "method": "tools/call", "params": {}})";
  json j = json::parse(raw);
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<std::string>(req.id));
  EXPECT_EQ(std::get<std::string>(req.id), "uuid-1234-5678");
}

TEST(RequestTest, RequestWithIntegerId) {
  std::string raw =
      R"({"jsonrpc": "2.0", "id": 42, "method": "test", "params": []})";
  json j = json::parse(raw);
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), 42);
}

TEST(RequestTest, RequestWithNullId) {
  std::string raw = R"({"jsonrpc": "2.0", "id": null, "method": "test"})";
  json j = json::parse(raw);
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<std::monostate>(req.id));
}

TEST(RequestTest, RequestWithDeeplyNestedParams) {
  std::string raw = R"({
    "jsonrpc": "2.0",
    "id": 42,
    "method": "configure",
    "params": {
      "settings": {
        "features": ["auto-save", "dark-mode"],
        "threshold": 0.95
      }
    }
  })";
  json j = json::parse(raw);
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(req.params.has_value());
  auto params_obj = req.params.value();
  ASSERT_TRUE(params_obj.contains("settings"));
  EXPECT_EQ(params_obj["settings"]["threshold"].get<double>(), 0.95);
  EXPECT_EQ(params_obj["settings"]["features"][1].get<std::string>(),
            "dark-mode");
}

// --- Invalid Request cases ---

TEST(RequestTest, MissingJsonrpcField) {
  json j = {{"method", "test"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, WrongJsonrpcVersion) {
  json j = {{"jsonrpc", "1.0"}, {"method", "test"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, JsonrpcNotAString) {
  json j = {{"jsonrpc", 2}, {"method", "test"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, MissingMethodField) {
  json j = {{"jsonrpc", "2.0"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, MethodNotAString) {
  json j = {{"jsonrpc", "2.0"}, {"method", 42}, {"id", 1}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, MissingIdField) {
  // Without 'id' it would be a notification, but from_json<JsonRequest>
  // requires it
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, IdWithInvalidType_Boolean) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", true}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, IdWithInvalidType_Array) {
  json j = {
      {"jsonrpc", "2.0"}, {"method", "test"}, {"id", json::array({1, 2})}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, IdWithInvalidType_Object) {
  json j = {
      {"jsonrpc", "2.0"}, {"method", "test"}, {"id", json::object({{"a", 1}})}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

// §4.2 params MUST be Array or Object
TEST(RequestTest, ParamsAsString_Rejected) {
  json j = {
      {"jsonrpc", "2.0"}, {"method", "test"}, {"id", 1}, {"params", "invalid"}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, ParamsAsNumber_Rejected) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", 1}, {"params", 42}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

TEST(RequestTest, ParamsAsBoolean_Rejected) {
  json j = {
      {"jsonrpc", "2.0"}, {"method", "test"}, {"id", 1}, {"params", true}};
  EXPECT_THROW(j.get<JsonRequest>(), JsonRpcException);
}

// ============================================================================
// §4.1 Notification
// ============================================================================

TEST(NotificationTest, ValidNotificationWithParams) {
  std::string raw =
      R"({"jsonrpc": "2.0", "method": "update", "params": [1, 2, 3, 4, 5]})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonNotification>(msg));
  auto notif = std::get<JsonNotification>(msg);
  EXPECT_EQ(notif.method, "update");
  ASSERT_TRUE(notif.params.has_value());
  EXPECT_TRUE(notif.params->is_array());
  EXPECT_EQ(notif.params->size(), 5u);
}

TEST(NotificationTest, ValidNotificationWithoutParams) {
  std::string raw = R"({"jsonrpc": "2.0", "method": "foobar"})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonNotification>(msg));
  auto notif = std::get<JsonNotification>(msg);
  EXPECT_EQ(notif.method, "foobar");
  EXPECT_FALSE(notif.params.has_value());
}

TEST(NotificationTest, NotificationHasNoId) {
  // A message with method but no id → Notification
  std::string raw = R"({"jsonrpc": "2.0", "method": "notify"})";
  auto msg = JsonRpcParser::parse(raw);
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(msg));
  EXPECT_FALSE(std::holds_alternative<JsonRequest>(msg));
}

TEST(NotificationTest, MissingJsonrpc) {
  json j = {{"method", "test"}};
  EXPECT_THROW(j.get<JsonNotification>(), JsonRpcException);
}

TEST(NotificationTest, MissingMethod) {
  json j = {{"jsonrpc", "2.0"}};
  EXPECT_THROW(j.get<JsonNotification>(), JsonRpcException);
}

TEST(NotificationTest, ParamsInvalidType) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"params", "string"}};
  EXPECT_THROW(j.get<JsonNotification>(), JsonRpcException);
}

// ============================================================================
// §5 Response Object (unified: success + error)
// ============================================================================

TEST(ResponseTest, SuccessResponse) {
  std::string raw = R"({"jsonrpc": "2.0", "result": 19, "id": 1})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isSuccess());
  EXPECT_FALSE(resp.isError());
  ASSERT_TRUE(resp.result.has_value());
  EXPECT_EQ(*resp.result, 19);
  ASSERT_TRUE(std::holds_alternative<int64_t>(resp.id));
  EXPECT_EQ(std::get<int64_t>(resp.id), 1);
}

TEST(ResponseTest, SuccessResponseWithComplexResult) {
  std::string raw = R"({"jsonrpc": "2.0", "result": ["hello", 5], "id": "9"})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isSuccess());
  ASSERT_TRUE(resp.result->is_array());
  EXPECT_EQ((*resp.result)[0], "hello");
  EXPECT_EQ((*resp.result)[1], 5);
}

TEST(ResponseTest, SuccessResponseWithNullResult) {
  std::string raw = R"({"jsonrpc": "2.0", "result": null, "id": 1})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isSuccess());
  ASSERT_TRUE(resp.result.has_value());
  EXPECT_TRUE(resp.result->is_null());
}

TEST(ResponseTest, ErrorResponse_MethodNotFound) {
  std::string raw =
      R"({"jsonrpc": "2.0", "error": {"code": -32601, "message": "Method not found"}, "id": "1"})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isError());
  EXPECT_FALSE(resp.isSuccess());
  ASSERT_TRUE(resp.error.has_value());
  EXPECT_EQ(resp.error->code, -32601);
  EXPECT_EQ(resp.error->message, "Method not found");
  EXPECT_FALSE(resp.error->data.has_value());
  ASSERT_TRUE(std::holds_alternative<std::string>(resp.id));
  EXPECT_EQ(std::get<std::string>(resp.id), "1");
}

TEST(ResponseTest, ErrorResponse_ParseError_NullId) {
  std::string raw =
      R"({"jsonrpc": "2.0", "error": {"code": -32700, "message": "Parse error"}, "id": null})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isError());
  EXPECT_EQ(resp.error->code, -32700);
  ASSERT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(ResponseTest, ErrorResponseWithData) {
  std::string raw = R"({
    "jsonrpc": "2.0",
    "error": {"code": -32602, "message": "Invalid params", "data": {"details": "missing 'name'"}},
    "id": 5
  })";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  ASSERT_TRUE(resp.error->data.has_value());
  EXPECT_EQ((*resp.error->data)["details"], "missing 'name'");
}

TEST(ResponseTest, ErrorResponseWithNullData) {
  std::string raw = R"({
    "jsonrpc": "2.0",
    "error": {"code": -32600, "message": "Invalid Request", "data": null},
    "id": null
  })";
  json j = json::parse(raw);
  JsonResponse resp = j.get<JsonResponse>();
  ASSERT_TRUE(resp.error->data.has_value());
  EXPECT_TRUE(resp.error->data->is_null());
}

// §5: result and error MUST NOT both be present
TEST(ResponseTest, BothResultAndError_Rejected) {
  std::string raw = R"({
    "jsonrpc": "2.0",
    "result": 42,
    "error": {"code": -1, "message": "something"},
    "id": 1
  })";
  EXPECT_THROW(JsonRpcParser::parse(raw), JsonRpcException);

  // Also verify directly via from_json
  json j = json::parse(raw);
  EXPECT_THROW(j.get<JsonResponse>(), JsonRpcException);
}

// §5: either result or error MUST be present
TEST(ResponseTest, NeitherResultNorError_Rejected) {
  json j = {{"jsonrpc", "2.0"}, {"id", 1}};
  EXPECT_THROW(j.get<JsonResponse>(), JsonRpcException);
}

TEST(ResponseTest, MissingId_Rejected) {
  json j = {{"jsonrpc", "2.0"}, {"result", 42}};
  EXPECT_THROW(j.get<JsonResponse>(), JsonRpcException);
}

TEST(ResponseTest, InvalidIdType_Rejected) {
  json j = {{"jsonrpc", "2.0"}, {"result", 42}, {"id", true}};
  EXPECT_THROW(j.get<JsonResponse>(), JsonRpcException);
}

// ============================================================================
// §5.1 Error Object
// ============================================================================

TEST(ErrorInfoTest, ValidErrorInfo) {
  json j = {{"code", -32600}, {"message", "Invalid Request"}};
  ErrorInfo info = j.get<ErrorInfo>();
  EXPECT_EQ(info.code, -32600);
  EXPECT_EQ(info.message, "Invalid Request");
  EXPECT_FALSE(info.data.has_value());
}

TEST(ErrorInfoTest, ErrorInfoWithData) {
  json j = {{"code", -32602},
            {"message", "Invalid params"},
            {"data", {{"arg", "foo"}}}};
  ErrorInfo info = j.get<ErrorInfo>();
  EXPECT_TRUE(info.data.has_value());
  EXPECT_EQ((*info.data)["arg"], "foo");
}

TEST(ErrorInfoTest, MissingCode_Rejected) {
  json j = {{"message", "some error"}};
  EXPECT_THROW(j.get<ErrorInfo>(), JsonRpcException);
}

TEST(ErrorInfoTest, MissingMessage_Rejected) {
  json j = {{"code", -32600}};
  EXPECT_THROW(j.get<ErrorInfo>(), JsonRpcException);
}

// ============================================================================
// Serialization (to_json) round-trip
// ============================================================================

TEST(SerializationTest, RequestRoundTrip) {
  JsonRequest req;
  req.jsonrpc = "2.0";
  req.id = int64_t(1);
  req.method = "subtract";
  req.params = json::array({42, 23});

  json j = req;
  EXPECT_EQ(j["jsonrpc"], "2.0");
  EXPECT_EQ(j["method"], "subtract");
  EXPECT_EQ(j["id"], 1);
  EXPECT_EQ(j["params"], json::array({42, 23}));

  // Round-trip
  JsonRequest req2 = j.get<JsonRequest>();
  EXPECT_EQ(req2.method, req.method);
  EXPECT_EQ(std::get<int64_t>(req2.id), std::get<int64_t>(req.id));
}

TEST(SerializationTest, NotificationRoundTrip) {
  JsonNotification notif;
  notif.method = "update";
  notif.params = json::array({1, 2, 3});

  json j = notif;
  EXPECT_EQ(j["jsonrpc"], "2.0");
  EXPECT_EQ(j["method"], "update");
  EXPECT_TRUE(j.contains("params"));
  EXPECT_FALSE(j.contains("id"));

  JsonNotification notif2 = j.get<JsonNotification>();
  EXPECT_EQ(notif2.method, notif.method);
}

TEST(SerializationTest, NotificationSerializationOmitsParams) {
  JsonNotification notif;
  notif.method = "ping";
  // params not set

  json j = notif;
  EXPECT_FALSE(j.contains("params"));
}

TEST(SerializationTest, SuccessResponseRoundTrip) {
  JsonResponse resp;
  resp.id = std::string("abc");
  resp.result = json(42);

  json j = resp;
  EXPECT_EQ(j["jsonrpc"], "2.0");
  EXPECT_EQ(j["id"], "abc");
  EXPECT_EQ(j["result"], 42);
  EXPECT_FALSE(j.contains("error"));

  JsonResponse resp2 = j.get<JsonResponse>();
  EXPECT_TRUE(resp2.isSuccess());
  EXPECT_EQ(*resp2.result, 42);
}

TEST(SerializationTest, ErrorResponseRoundTrip) {
  JsonResponse resp;
  resp.id = int64_t(1);
  resp.error = ErrorInfo{-32601, "Method not found", std::nullopt};

  json j = resp;
  EXPECT_EQ(j["jsonrpc"], "2.0");
  EXPECT_EQ(j["id"], 1);
  EXPECT_TRUE(j.contains("error"));
  EXPECT_EQ(j["error"]["code"], -32601);
  EXPECT_EQ(j["error"]["message"], "Method not found");
  EXPECT_FALSE(j.contains("result"));

  JsonResponse resp2 = j.get<JsonResponse>();
  EXPECT_TRUE(resp2.isError());
  EXPECT_EQ(resp2.error->code, -32601);
}

TEST(SerializationTest, ErrorResponseWithDataRoundTrip) {
  JsonResponse resp;
  resp.id = std::monostate{};
  resp.error = ErrorInfo{-32700, "Parse error", json({{"trace", "line 5"}})};

  json j = resp;
  EXPECT_TRUE(j["id"].is_null());
  EXPECT_TRUE(j["error"].contains("data"));
  EXPECT_EQ(j["error"]["data"]["trace"], "line 5");
}

TEST(SerializationTest, ResponseWithNullIdSerializes) {
  JsonResponse resp;
  resp.id = std::monostate{};
  resp.result = json(nullptr);

  json j = resp;
  EXPECT_TRUE(j.contains("id"));
  EXPECT_TRUE(j["id"].is_null());
}

// ============================================================================
// Parser-level tests
// ============================================================================

TEST(ParserTest, ParseInvalidJson) {
  EXPECT_THROW(
      {
        try {
          JsonRpcParser::parse("{invalid json");
        } catch (const JsonRpcException &e) {
          EXPECT_EQ(e.code, static_cast<int>(RpcErrorCode::ParseError));
          throw;
        }
      },
      JsonRpcException);
}

TEST(ParserTest, ParseNonObject_Number) {
  EXPECT_THROW(
      {
        try {
          JsonRpcParser::parse("42");
        } catch (const JsonRpcException &e) {
          EXPECT_EQ(e.code, static_cast<int>(RpcErrorCode::InvalidRequest));
          throw;
        }
      },
      JsonRpcException);
}

TEST(ParserTest, ParseNonObject_String) {
  EXPECT_THROW(JsonRpcParser::parse("\"hello\""), JsonRpcException);
}

TEST(ParserTest, ParseNonObject_Boolean) {
  EXPECT_THROW(JsonRpcParser::parse("true"), JsonRpcException);
}

TEST(ParserTest, ParseNonObject_Null) {
  EXPECT_THROW(JsonRpcParser::parse("null"), JsonRpcException);
}

TEST(ParserTest, ParseEmptyObject) {
  EXPECT_THROW(JsonRpcParser::parse("{}"), JsonRpcException);
}

TEST(ParserTest, ParseObjectWithOnlyJsonrpc) {
  EXPECT_THROW(JsonRpcParser::parse(R"({"jsonrpc": "2.0"})"), JsonRpcException);
}

// §6 Batch — currently unsupported, should throw
TEST(ParserTest, BatchArray_Rejected) {
  std::string raw = R"([
    {"jsonrpc": "2.0", "method": "sum", "params": [1,2,4], "id": "1"},
    {"jsonrpc": "2.0", "method": "notify_hello", "params": [7]}
  ])";
  EXPECT_THROW(JsonRpcParser::parse(raw), JsonRpcException);
}

TEST(ParserTest, EmptyBatchArray_Rejected) {
  EXPECT_THROW(JsonRpcParser::parse("[]"), JsonRpcException);
}

TEST(ParserTest, InvalidBatchElements_Rejected) {
  EXPECT_THROW(JsonRpcParser::parse("[1, 2, 3]"), JsonRpcException);
}

// ============================================================================
// Spec examples (§7) — full integration tests
// ============================================================================

TEST(SpecExamplesTest, RpcCallWithPositionalParams) {
  auto msg = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "method": "subtract", "params": [42, 23], "id": 1})");
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "subtract");
  EXPECT_EQ(std::get<int64_t>(req.id), 1);
}

TEST(SpecExamplesTest, RpcCallWithNamedParams) {
  auto msg = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "method": "subtract", "params": {"subtrahend": 23, "minuend": 42}, "id": 3})");
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
}

TEST(SpecExamplesTest, Notification) {
  auto msg1 = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "method": "update", "params": [1,2,3,4,5]})");
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(msg1));

  auto msg2 = JsonRpcParser::parse(R"({"jsonrpc": "2.0", "method": "foobar"})");
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(msg2));
}

TEST(SpecExamplesTest, NonExistentMethod_Response) {
  auto msg = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "error": {"code": -32601, "message": "Method not found"}, "id": "1"})");
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isError());
  EXPECT_EQ(resp.error->code, -32601);
}

TEST(SpecExamplesTest, InvalidJson_ErrorResponse) {
  // Parsing of the error response for invalid JSON
  auto msg = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "error": {"code": -32700, "message": "Parse error"}, "id": null})");
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_EQ(resp.error->code, -32700);
  EXPECT_TRUE(std::holds_alternative<std::monostate>(resp.id));
}

TEST(SpecExamplesTest, InvalidRequest_ErrorResponse) {
  auto msg = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "error": {"code": -32600, "message": "Invalid Request"}, "id": null})");
  ASSERT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_EQ(resp.error->code, -32600);
}

// ============================================================================
// Predefined error codes (§5.1)
// ============================================================================

TEST(ErrorCodesTest, PredefinedErrorCodesValues) {
  EXPECT_EQ(static_cast<int>(RpcErrorCode::ParseError), -32700);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::InvalidRequest), -32600);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::MethodNotFound), -32601);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::InvalidParams), -32602);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::InternalError), -32603);
}

TEST(ErrorCodesTest, ServerErrorRange) {
  EXPECT_EQ(static_cast<int>(RpcErrorCode::ServerErrorEnd), -32099);
  EXPECT_EQ(static_cast<int>(RpcErrorCode::ServerErrorStart), -32000);
}

// ============================================================================
// JsonRpcException
// ============================================================================

TEST(ExceptionTest, ConstructWithEnumCode) {
  JsonRpcException ex(RpcErrorCode::ParseError, "Parse error");
  EXPECT_EQ(ex.code, -32700);
  EXPECT_STREQ(ex.what(), "Parse error");
  EXPECT_FALSE(ex.data.has_value());
}

TEST(ExceptionTest, ConstructWithIntCode) {
  JsonRpcException ex(-32000, "Server error");
  EXPECT_EQ(ex.code, -32000);
  EXPECT_STREQ(ex.what(), "Server error");
}

TEST(ExceptionTest, ConstructWithData) {
  JsonRpcException ex(RpcErrorCode::InvalidParams, "Bad params",
                      json({{"field", "name"}}));
  EXPECT_EQ(ex.code, -32602);
  ASSERT_TRUE(ex.data.has_value());
  EXPECT_EQ((*ex.data)["field"], "name");
}

// ============================================================================
// Edge cases
// ============================================================================

TEST(EdgeCaseTest, ExtraFieldsIgnored) {
  // JSON-RPC doesn't forbid extra fields; they should be silently ignored
  std::string raw = R"({
    "jsonrpc": "2.0",
    "method": "test",
    "id": 1,
    "extra_field": "should be ignored",
    "params": [1]
  })";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "test");
}

TEST(EdgeCaseTest, EmptyStringMethod) {
  // Spec doesn't forbid empty method name
  std::string raw = R"({"jsonrpc": "2.0", "method": "", "id": 1})";
  auto msg = JsonRpcParser::parse(raw);
  ASSERT_TRUE(std::holds_alternative<JsonRequest>(msg));
  auto req = std::get<JsonRequest>(msg);
  EXPECT_EQ(req.method, "");
}

TEST(EdgeCaseTest, LargeIntegerId) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", INT64_MAX}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), INT64_MAX);
}

TEST(EdgeCaseTest, NegativeIntegerId) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", -42}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), -42);
}

TEST(EdgeCaseTest, ZeroId) {
  json j = {{"jsonrpc", "2.0"}, {"method", "test"}, {"id", 0}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(std::holds_alternative<int64_t>(req.id));
  EXPECT_EQ(std::get<int64_t>(req.id), 0);
}

TEST(EdgeCaseTest, EmptyParams_Array) {
  json j = {{"jsonrpc", "2.0"},
            {"method", "test"},
            {"id", 1},
            {"params", json::array()}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(req.params.has_value());
  EXPECT_TRUE(req.params->is_array());
  EXPECT_EQ(req.params->size(), 0u);
}

TEST(EdgeCaseTest, EmptyParams_Object) {
  json j = {{"jsonrpc", "2.0"},
            {"method", "test"},
            {"id", 1},
            {"params", json::object()}};
  JsonRequest req = j.get<JsonRequest>();
  ASSERT_TRUE(req.params.has_value());
  EXPECT_TRUE(req.params->is_object());
  EXPECT_EQ(req.params->size(), 0u);
}

// ============================================================================
// Disambiguation tests (parser routing)
// ============================================================================

TEST(DisambiguationTest, ResultField_RoutesToResponse) {
  auto msg =
      JsonRpcParser::parse(R"({"jsonrpc": "2.0", "result": 42, "id": 1})");
  EXPECT_TRUE(std::holds_alternative<JsonResponse>(msg));
}

TEST(DisambiguationTest, ErrorField_RoutesToResponse) {
  auto msg = JsonRpcParser::parse(
      R"({"jsonrpc": "2.0", "error": {"code": -1, "message": "err"}, "id": 1})");
  EXPECT_TRUE(std::holds_alternative<JsonResponse>(msg));
  auto resp = std::get<JsonResponse>(msg);
  EXPECT_TRUE(resp.isError());
}

TEST(DisambiguationTest, MethodWithId_RoutesToRequest) {
  auto msg =
      JsonRpcParser::parse(R"({"jsonrpc": "2.0", "method": "test", "id": 1})");
  EXPECT_TRUE(std::holds_alternative<JsonRequest>(msg));
}

TEST(DisambiguationTest, MethodWithoutId_RoutesToNotification) {
  auto msg = JsonRpcParser::parse(R"({"jsonrpc": "2.0", "method": "test"})");
  EXPECT_TRUE(std::holds_alternative<JsonNotification>(msg));
}