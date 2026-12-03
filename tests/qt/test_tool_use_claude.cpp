// MG-174: strict client tool use through the Claude Messages adapter and the OpenAI-compatible adapter against
// 127.0.0.1 mock servers that answer a queue of hand-written documented responses. Fake key; no real network
// call; a real Claude call is MG-181.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
QByteArray toolUseMessage(const QString& secondName = "suggest_chord", const QJsonObject& secondInput = QJsonObject{{"bar", 500}}) {
    QJsonObject o{{"id", "msg_01"}, {"type", "message"}, {"role", "assistant"}, {"model", "test-model"},
                  {"content", QJsonArray{QJsonObject{{"type", "text"}, {"text", "Checking the key."}},
                                         QJsonObject{{"type", "tool_use"}, {"id", "toolu_01A"}, {"name", "suggest_chord"},
                                                     {"input", QJsonObject{{"bar", 3}}}},
                                         QJsonObject{{"type", "tool_use"}, {"id", "toolu_01B"}, {"name", secondName},
                                                     {"input", secondInput}}}},
                  {"stop_reason", "tool_use"},
                  {"usage", QJsonObject{{"input_tokens", 30}, {"output_tokens", 12}}}};
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}
QByteArray endTurnMessage() {
    QJsonObject o{{"id", "msg_02"}, {"type", "message"}, {"role", "assistant"}, {"model", "test-model"},
                  {"content", QJsonArray{QJsonObject{{"type", "text"}, {"text", "Use Cm7 in bar 3."}}}},
                  {"stop_reason", "end_turn"},
                  {"usage", QJsonObject{{"input_tokens", 60}, {"output_tokens", 8}}}};
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}
std::vector<ClientTool> tools(int* runs) {
    ClientTool chord;
    auto schema = Json::parse(R"({"type":"object","properties":{"bar":{"type":"integer"}},"required":["bar"],"additionalProperties":false})");
    chord.definition = {"suggest_chord", "Suggest a chord for a bar", schema.value(), true};
    chord.handler = [runs](const Json& in) {
        ++*runs;
        if (in["bar"].asInt() > 100) return ToolOutcome{false, "bar out of range"};
        return ToolOutcome{true, "Cm7"};
    };
    return {chord};
}
StructuredRequest request() {
    StructuredRequest r;
    r.system = "You help with harmony.";
    r.turns = {{"user", "Chord for bar 3?"}};
    r.maxTokens = 256;
    return r;
}
}  // namespace

class TestToolUseClaude : public QObject {
    Q_OBJECT
private slots:
    void twoTurnExchangeOnTheWire();
    void unknownToolOverTheWireRunsNothing();
    void openAiCompatibleToolTurns();
};

void TestToolUseClaude::twoTurnExchangeOnTheWire() {
    MockHttpServer srv;
    srv.bodies = {toolUseMessage(), endTurnMessage()};
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(srv.port());
    c.model = "test-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>("test-key-not-real-0000"); };
    c.consent = [] { return true; };
    ClaudeMessagesProvider p(c);
    int runs = 0;
    ToolLoopOptions o;
    o.correlationId = "corr-wire";
    const auto r = runToolLoop(p, request(), tools(&runs), o);
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(r.text, std::string("Use Cm7 in bar 3."));
    QCOMPARE(runs, 2);
    QCOMPARE(srv.requests.size(), qsizetype(2));
    QCOMPARE(r.usage.inputTokens, std::int64_t(90));
    const auto first = QJsonDocument::fromJson(srv.requests[0].mid(srv.requests[0].indexOf("\r\n\r\n") + 4)).object();
    const auto tool0 = first["tools"].toArray().at(0).toObject();
    QCOMPARE(tool0["strict"].toBool(false), true);
    QCOMPARE(tool0["name"].toString(), QString("suggest_chord"));
    const auto messages = QJsonDocument::fromJson(srv.lastBody()).object()["messages"].toArray();
    QCOMPARE(messages.size(), qsizetype(3));
    const auto assistant = messages[1].toObject();
    QCOMPARE(assistant["role"].toString(), QString("assistant"));
    const auto ac = assistant["content"].toArray();
    QCOMPARE(ac.size(), qsizetype(3));  // text + two tool_use blocks, unchanged
    QCOMPARE(ac[1].toObject()["type"].toString(), QString("tool_use"));
    QCOMPARE(ac[1].toObject()["id"].toString(), QString("toolu_01A"));
    QCOMPARE(ac[1].toObject()["input"].toObject()["bar"].toInt(), 3);
    const auto user = messages[2].toObject();
    QCOMPARE(user["role"].toString(), QString("user"));
    const auto uc = user["content"].toArray();
    QCOMPARE(uc.size(), qsizetype(2));
    QCOMPARE(uc[0].toObject()["type"].toString(), QString("tool_result"));  // results first
    QCOMPARE(uc[0].toObject()["tool_use_id"].toString(), QString("toolu_01A"));
    QCOMPARE(uc[0].toObject()["content"].toString(), QString("Cm7"));
    QVERIFY(!uc[0].toObject().contains("is_error"));
    QCOMPARE(uc[1].toObject()["tool_use_id"].toString(), QString("toolu_01B"));
    QCOMPARE(uc[1].toObject()["is_error"].toBool(false), true);
}

void TestToolUseClaude::unknownToolOverTheWireRunsNothing() {
    MockHttpServer srv;
    const QByteArray body = toolUseMessage("run_shell", QJsonObject{{"cmd", "x"}});
    QVERIFY(body.contains("run_shell"));
    srv.bodies = {body, endTurnMessage()};
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(srv.port());
    c.model = "test-model";
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>("test-key-not-real-0000"); };
    c.consent = [] { return true; };
    ClaudeMessagesProvider p(c);
    int runs = 0;
    const auto r = runToolLoop(p, request(), tools(&runs));
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("tool.unknown"));
    QCOMPARE(runs, 0);
    QCOMPARE(srv.requests.size(), qsizetype(1));
}

void TestToolUseClaude::openAiCompatibleToolTurns() {
    MockHttpServer srv;
    const QByteArray call = R"({"id":"c1","model":"m","choices":[{"finish_reason":"tool_calls","message":{"content":"","tool_calls":[{"id":"call_1","type":"function","function":{"name":"suggest_chord","arguments":"{\"bar\":3}"}}]}}],"usage":{"prompt_tokens":5,"completion_tokens":5}})";
    const QByteArray done = R"({"id":"c2","model":"m","choices":[{"finish_reason":"stop","message":{"content":"Cm7"}}],"usage":{"prompt_tokens":9,"completion_tokens":2}})";
    srv.bodies = {call, done};
    LlmEndpointConfig c;
    c.baseUrl = srv.url("/v1");
    c.model = "m";
    c.network.mode = NetworkMode::LocalOnly;
    OpenAiCompatibleProvider p(c);
    int runs = 0;
    const auto r = runToolLoop(p, request(), tools(&runs));
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(runs, 1);
    const auto messages = QJsonDocument::fromJson(srv.lastBody()).object()["messages"].toArray();
    // system, user, assistant(tool_calls), tool
    QCOMPARE(messages.size(), qsizetype(4));
    QCOMPARE(messages[2].toObject()["tool_calls"].toArray().at(0).toObject()["id"].toString(), QString("call_1"));
    QCOMPARE(messages[3].toObject()["role"].toString(), QString("tool"));
    QCOMPARE(messages[3].toObject()["tool_call_id"].toString(), QString("call_1"));
    QCOMPARE(messages[3].toObject()["content"].toString(), QString("Cm7"));
}

MG_QTEST_GUILESS_MAIN(test_tool_use_claude, TestToolUseClaude)
#include "test_tool_use_claude.moc"
