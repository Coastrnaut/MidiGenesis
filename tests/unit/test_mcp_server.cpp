// MG-184 MCP stdio server core: dual-era lifecycle (legacy 2025-11-25 initialize handshake, modern 2026-07-28 per-request
// _meta with server/discover), tools/list and tools/call over the MG-183 registry, error codes from the MG-182 policy only,
// notifications never answered, every response a single line, diagnostics only through the log sink. The process-level
// stdio interoperability fixtures are the CTests mcp.stdio_*.
#include "mg_test_main.h"
#include <QtTest>

#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"

using namespace mg;
namespace mcp = mg::mcp;

namespace {

const char* kMeta = R"("_meta":{"io.modelcontextprotocol/protocolVersion":"2026-07-28","io.modelcontextprotocol/clientInfo":{"name":"test","version":"1"},"io.modelcontextprotocol/clientCapabilities":{}})";
const char* kPlan = R"({\"mgl_version\":1,\"title\":\"Study\",\"tempos\":[{\"bpm\":120}],\"key\":{\"tonic\":\"C\",\"mode\":\"major\"},\"meters\":[{\"numerator\":4,\"denominator\":4}],\"sections\":[{\"name\":\"A\",\"bars\":4}],\"harmonies\":[{\"name\":\"h\",\"bars\":[[\"C\"],[\"F\"],[\"G\"],[\"C\"]]}],\"tracks\":[{\"name\":\"BASS\",\"engine\":\"bass_octave\",\"follow\":{\"kind\":\"harmony\",\"target\":\"h\"},\"register\":{\"low\":\"C2\",\"high\":\"C3\"}}]})";

Json reply(mcp::McpServer& s, const std::string& line) {
    auto r = s.handleLine(line);
    if (!r) return Json();
    if (r->find('\n') != std::string::npos) throw std::runtime_error("response contains a newline");
    auto j = Json::parse(*r);
    if (!j.ok()) throw std::runtime_error("response is not JSON");
    return j.value();
}

int errorCode(const Json& r) { return static_cast<int>(r["error"]["code"].asInt(0)); }

std::string req(int id, const std::string& method, const std::string& params = "") {
    return "{\"jsonrpc\":\"2.0\",\"id\":" + std::to_string(id) + ",\"method\":\"" + method + "\"" + (params.empty() ? "" : ",\"params\":" + params) + "}";
}

}  // namespace

class TestMcpServer : public QObject {
    Q_OBJECT
private slots:
    void legacyHandshakeAndTools();
    void legacyVersionNegotiation();
    void modernStatelessRequests();
    void modernVersionErrors();
    void requestsWithoutMetadataBeforeInitialize();
    void protocolErrors();
    void toolErrors();
    void notificationsNeverAnswered();
    void logsOnlyThroughSink();
};

void TestMcpServer::legacyHandshakeAndTools() {
    mcp::McpServer s(mcp::builtinRegistry());
    Json init = reply(s, req(1, "initialize", R"({"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"ExampleClient","version":"1.0.0"}})"));
    QCOMPARE(QString::fromStdString(init["result"]["protocolVersion"].asString()), QString("2025-11-25"));
    QCOMPARE(QString::fromStdString(init["result"]["serverInfo"]["name"].asString()), QString("midigenesis"));
    QCOMPARE(QString::fromStdString(init["result"]["serverInfo"]["version"].asString()), QString::fromStdString(mcp::serverVersion()));
    QVERIFY(init["result"]["capabilities"]["tools"].isObject());
    QVERIFY(!init["result"].contains("resultType"));
    QVERIFY(reply(s, R"({"jsonrpc":"2.0","method":"notifications/initialized"})").isNull());
    Json list = reply(s, req(2, "tools/list"));
    QVERIFY(list["result"]["tools"].size() >= 2);
    QVERIFY(!list["result"].contains("resultType"));
    QCOMPARE(QString::fromStdString(list["result"]["tools"].asArray()[0]["name"].asString()), QString::fromStdString(s.registry().tools()[0]->name));
    Json call = reply(s, req(3, "tools/call", std::string(R"({"name":"mgl.validate","arguments":{"source":")") + kPlan + "\"}}"));
    QVERIFY2(!call["result"]["isError"].asBool(true), call.dump().c_str());
    QCOMPARE(QString::fromStdString(call["result"]["content"].asArray()[0]["type"].asString()), QString("text"));
    QVERIFY(call["result"]["structuredContent"]["ok"].asBool(false));
    QCOMPARE(call["id"].asInt(), std::int64_t{3});
    Json again = reply(s, req(4, "initialize", R"({"protocolVersion":"2025-11-25","capabilities":{}})"));
    QCOMPARE(errorCode(again), mcp::code::InvalidRequest);
    Json ping = reply(s, R"({"jsonrpc":"2.0","id":"p","method":"ping"})");
    QVERIFY(ping["result"].isObject());
    QCOMPARE(QString::fromStdString(ping["id"].asString()), QString("p"));
    Json disc = reply(s, req(5, "server/discover"));
    QCOMPARE(errorCode(disc), mcp::code::MethodNotFound);
}

void TestMcpServer::legacyVersionNegotiation() {
    for (const char* v : {"2025-06-18", "2024-11-05", "1.0.0", "2099-01-01"}) {
        mcp::McpServer s(mcp::builtinRegistry());
        Json r = reply(s, req(1, "initialize", std::string(R"({"protocolVersion":")") + v + R"(","capabilities":{}})"));
        QCOMPARE(QString::fromStdString(r["result"]["protocolVersion"].asString()), QString("2025-11-25"));
    }
    mcp::McpServer s(mcp::builtinRegistry());
    QCOMPARE(errorCode(reply(s, req(1, "initialize", R"({"capabilities":{}})"))), mcp::code::InvalidParams);
    QVERIFY(!s.legacyInitialized());
}

void TestMcpServer::modernStatelessRequests() {
    mcp::McpServer s(mcp::builtinRegistry());
    Json d = reply(s, req(1, "server/discover", std::string("{") + kMeta + "}"));
    QCOMPARE(d["result"]["supportedVersions"].size(), std::size_t{2});
    QCOMPARE(QString::fromStdString(d["result"]["supportedVersions"].asArray()[0].asString()), QString("2026-07-28"));
    QCOMPARE(QString::fromStdString(d["result"]["resultType"].asString()), QString("complete"));
    QCOMPARE(QString::fromStdString(d["result"]["_meta"]["io.modelcontextprotocol/serverInfo"]["name"].asString()), QString("midigenesis"));
    QVERIFY(d["result"]["capabilities"]["tools"].isObject());
    Json l = reply(s, req(2, "tools/list", std::string("{") + kMeta + "}"));
    QCOMPARE(QString::fromStdString(l["result"]["resultType"].asString()), QString("complete"));
    QVERIFY(l["result"]["tools"].size() >= 2);
    Json f = reply(s, req(3, "tools/call", std::string(R"({"name":"mgl.format","arguments":{"source":")") + kPlan + "\"}," + kMeta + "}"));
    QVERIFY2(!f["result"]["isError"].asBool(true), f.dump().c_str());
    QVERIFY(f["result"]["structuredContent"]["text"].asString().find('\n') != std::string::npos);  // multi-line text, one-line message
    QVERIFY(!s.legacyInitialized());  // modern requests never create a session
    QVERIFY(reply(s, req(4, "ping", std::string("{") + kMeta + "}"))["result"]["resultType"].asString() == "complete");
}

void TestMcpServer::modernVersionErrors() {
    mcp::McpServer s(mcp::builtinRegistry());
    Json r = reply(s, req(1, "tools/list", R"({"_meta":{"io.modelcontextprotocol/protocolVersion":"2099-01-01","io.modelcontextprotocol/clientCapabilities":{}}})"));
    QCOMPARE(errorCode(r), -32022);
    QCOMPARE(QString::fromStdString(r["error"]["data"]["requested"].asString()), QString("2099-01-01"));
    QCOMPARE(r["error"]["data"]["supported"].size(), std::size_t{2});
    Json m = reply(s, req(2, "tools/list", R"({"_meta":{"io.modelcontextprotocol/protocolVersion":"2026-07-28"}})"));
    QCOMPARE(errorCode(m), mcp::code::InvalidParams);
    // A legacy-initialized process still serves modern requests statelessly by their own version.
    reply(s, req(3, "initialize", R"({"protocolVersion":"2025-11-25","capabilities":{}})"));
    Json d = reply(s, req(4, "server/discover", std::string("{") + kMeta + "}"));
    QVERIFY(d["result"]["supportedVersions"].isArray());
}

void TestMcpServer::requestsWithoutMetadataBeforeInitialize() {
    mcp::McpServer s(mcp::builtinRegistry());
    for (const char* method : {"tools/list", "tools/call", "server/discover", "resources/list"}) {
        Json r = reply(s, req(1, method));
        QCOMPARE(errorCode(r), mcp::code::InvalidParams);
        QCOMPARE(r["error"]["data"]["supported"].size(), std::size_t{2});
    }
    QVERIFY(reply(s, req(2, "ping"))["result"].isObject());
}

void TestMcpServer::protocolErrors() {
    mcp::McpServer s(mcp::builtinRegistry());
    QCOMPARE(errorCode(reply(s, "not json")), mcp::code::ParseError);
    QVERIFY(reply(s, "not json")["id"].isNull());
    QCOMPARE(errorCode(reply(s, R"([{"jsonrpc":"2.0","id":1,"method":"ping"}])")), mcp::code::InvalidRequest);
    QCOMPARE(errorCode(reply(s, R"({"jsonrpc":"2.0","id":null,"method":"ping"})")), mcp::code::InvalidRequest);
    QCOMPARE(errorCode(reply(s, R"({"jsonrpc":"2.0","id":9,"result":{}})")), mcp::code::InvalidRequest);
    // MG-197: resources/list is served now; subscriptions remain unsupported
    QCOMPARE(errorCode(reply(s, req(1, "resources/subscribe", std::string("{") + kMeta + "}"))), mcp::code::MethodNotFound);
    QCOMPARE(errorCode(reply(s, req(1, "tools/list", std::string(R"({"cursor":"page2",)") + kMeta + "}"))), mcp::code::InvalidParams);
    std::string big(mcp::kMaxMessageBytes + 10, ' ');
    QCOMPARE(errorCode(reply(s, big)), mcp::code::ParseError);
    // CRLF line endings are tolerated.
    QVERIFY(reply(s, req(7, "ping", std::string("{") + kMeta + "}") + "\r")["result"].isObject());
}

void TestMcpServer::toolErrors() {
    mcp::McpServer s(mcp::builtinRegistry());
    Json unknown = reply(s, req(1, "tools/call", std::string(R"({"name":"run_shell","arguments":{},)") + kMeta + "}"));
    QCOMPARE(errorCode(unknown), mcp::code::InvalidParams);
    QVERIFY(unknown["error"]["message"].asString().find("Unknown tool") != std::string::npos);
    QCOMPARE(errorCode(reply(s, req(2, "tools/call", std::string(R"({"arguments":{},)") + kMeta + "}"))), mcp::code::InvalidParams);
    QCOMPARE(errorCode(reply(s, req(3, "tools/call", std::string(R"({"name":"mgl.validate","arguments":[1],)") + kMeta + "}"))), mcp::code::InvalidParams);
    Json bad = reply(s, req(4, "tools/call", std::string(R"({"name":"mgl.validate","arguments":{"source":42},)") + kMeta + "}"));
    QVERIFY(bad["result"]["isError"].asBool(false));
    QVERIFY(!bad["result"].contains("structuredContent"));
    QVERIFY(bad["result"]["content"].asArray()[0]["text"].asString().find("/source") != std::string::npos);
    Json noWs = reply(s, req(5, "tools/call", std::string(R"({"name":"workspace.open_session","arguments":{},)") + kMeta + "}"));
    QVERIFY(noWs["result"]["isError"].asBool(false) || noWs.contains("error"));
}

void TestMcpServer::notificationsNeverAnswered() {
    mcp::McpServer s(mcp::builtinRegistry());
    for (const char* n : {R"({"jsonrpc":"2.0","method":"notifications/initialized"})",
                          R"({"jsonrpc":"2.0","method":"notifications/cancelled","params":{"requestId":1}})",
                          R"({"jsonrpc":"2.0","method":"notifications/unknown"})",
                          R"({"jsonrpc":"2.0","method":"notifications/x","params":3})"})
        QVERIFY(!s.handleLine(n).has_value());
    QVERIFY(!s.legacyInitialized());
}

void TestMcpServer::logsOnlyThroughSink() {
    std::vector<std::string> logs;
    mcp::ServerOptions o;
    o.logLevel = mcp::LogLevel::Debug;
    o.log = [&](mcp::LogLevel, const std::string& t) { logs.push_back(t); };
    mcp::McpServer s(mcp::builtinRegistry(), o);
    std::vector<std::string> outs;
    for (const auto& line : {req(1, "initialize", R"({"protocolVersion":"2025-11-25","capabilities":{}})"), std::string("garbage"),
                             req(2, "tools/list"), req(3, "nope")})
        if (auto r = s.handleLine(line)) outs.push_back(*r);
    QCOMPARE(outs.size(), std::size_t{4});
    QVERIFY(logs.size() >= 4);
    for (const auto& out : outs) {
        auto j = Json::parse(out);
        QVERIFY(j.ok());
        QCOMPARE(QString::fromStdString(j.value()["jsonrpc"].asString()), QString("2.0"));
        if (j.value().contains("error")) QVERIFY(mcp::isAllowedErrorCode(errorCode(j.value())));
        for (const auto& l : logs) QVERIFY(out.find(l) == std::string::npos);
    }
}

MG_QTEST_APPLESS_MAIN(test_mcp_server, TestMcpServer)
#include "test_mcp_server.moc"
