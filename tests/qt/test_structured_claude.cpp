// MG-173: structured plan requests through the Claude Messages adapter against a 127.0.0.1 mock server. The mock's
// bodies are hand-written in the documented response shape; the fake key never leaves the loopback mock. No real
// network call; a real Claude call is MG-181.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/qt/claude.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const char* kGoodPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},
 "sections":[{"label":"intro","bars":8,"energy":0.3}],"tracks":[{"role":"lead","engine":"contour_wave"}]})";

QByteArray message(const QString& text) {
    QJsonObject o{{"id", "msg_01"}, {"type", "message"}, {"role", "assistant"}, {"model", "test-model"},
                  {"content", QJsonArray{QJsonObject{{"type", "text"}, {"text", text}}}}, {"stop_reason", "end_turn"},
                  {"usage", QJsonObject{{"input_tokens", 10}, {"output_tokens", 20}}}};
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

ClaudeConfig cfgFor(const MockHttpServer& s) {
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
    c.model = "test-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>("test-key-not-real-0000"); };
    c.consent = [] { return true; };
    return c;
}
}  // namespace

class TestStructuredClaude : public QObject {
    Q_OBJECT
private slots:
    void requestCarriesOutputFormat();
    void semanticallyInvalidPlanFailsOverTheWire();
};

void TestStructuredClaude::requestCarriesOutputFormat() {
    MockHttpServer srv;
    srv.body = message(kGoodPlan);
    ClaudeMessagesProvider p(cfgFor(srv));
    StructuredResult rep;
    auto plan = requestPlanStructured(p, "a calm synthwave plan", {}, &rep);
    QVERIFY2(plan.ok(), plan.ok() ? "" : plan.error().message.c_str());
    QVERIFY(rep.constrained);
    QCOMPARE(srv.requests.size(), qsizetype(1));
    const auto body = QJsonDocument::fromJson(srv.lastBody()).object();
    const auto format = body["output_config"].toObject()["format"].toObject();
    QCOMPARE(format["type"].toString(), QString("json_schema"));
    const auto schema = format["schema"].toObject();
    QCOMPARE(schema["additionalProperties"].toBool(true), false);
    QVERIFY(schema["required"].toArray().contains(QString("genre")));
    QVERIFY(schema["properties"].toObject()["genre"].toObject()["enum"].toArray().contains(QString("synthwave")));
    // The wire schema never carries constraints the provider documents as unsupported.
    QVERIFY(!srv.lastBody().contains("\"minimum\""));
    QVERIFY(!srv.lastBody().contains("\"maxLength\""));
    QVERIFY(!body.contains("output_format"));  // deprecated parameter name is not used
    QVERIFY(plan.value().provenance.find("claude@127.0.0.1") != std::string::npos);
}

void TestStructuredClaude::semanticallyInvalidPlanFailsOverTheWire() {
    MockHttpServer srv;
    std::string bad = kGoodPlan;
    bad.replace(bad.find("\"tempo\":100"), 11, "\"tempo\":999");
    srv.body = message(QString::fromStdString(bad));
    ClaudeMessagesProvider p(cfgFor(srv));
    StructuredResult rep;
    auto plan = requestPlanStructured(p, "plan", {}, &rep);
    QVERIFY(!plan.ok());
    QCOMPARE(plan.error().code, std::string("structured.semantic"));
    QCOMPARE(srv.requests.size(), qsizetype(2));  // one bounded repair, then failure
    const auto messages = QJsonDocument::fromJson(srv.lastBody()).object()["messages"].toArray();
    QCOMPARE(messages.size(), qsizetype(3));
    QCOMPARE(messages.last().toObject()["role"].toString(), QString("user"));
    QVERIFY(messages.last().toObject()["content"].toArray().at(0).toObject()["text"].toString().contains("plan.tempo"));
}

MG_QTEST_GUILESS_MAIN(test_structured_claude, TestStructuredClaude)
#include "test_structured_claude.moc"
