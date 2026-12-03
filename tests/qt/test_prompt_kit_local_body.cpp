// MG-625 local reasoning control on the OpenAI-compatible body (LM Studio and similar). Only the request body builder
// and the pre-send refusal are exercised: no server, no model, no connection (the refused request never reaches the
// network). Whether a given local server honours the fields is not verified here (documented limitation).
#include "mg_test_main.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"

using namespace mg;
using namespace mg::qt;

namespace {
ai::StructuredRequest request(std::string reasoning) {
    ai::StructuredRequest r;
    r.system = "plan";
    r.turns.push_back(ai::ChatTurn{"user", "brief", {}, {}});
    r.maxTokens = 512;
    r.reasoning = std::move(reasoning);
    return r;
}
QJsonObject localBody(const ai::StructuredRequest& r) {
    return QJsonDocument::fromJson(buildChatCompletionsBody(r, "test-model", 0.7, 0.9)).object();
}
}  // namespace

class TestPromptKitLocalBody : public QObject {
    Q_OBJECT
private slots:
    void unsetSendsNothing() {
        const auto b = localBody(request(""));
        QVERIFY(!b.contains("reasoning_effort"));
        QVERIFY(!b.contains("chat_template_kwargs"));
        // byte-identical to a request built before the field existed (default-constructed field)
        ai::StructuredRequest plain;
        plain.system = "plan";
        plain.turns.push_back(ai::ChatTurn{"user", "brief", {}, {}});
        plain.maxTokens = 512;
        QCOMPARE(buildChatCompletionsBody(request(""), "test-model", 0.7, 0.9), buildChatCompletionsBody(plain, "test-model", 0.7, 0.9));
    }
    void effortLevels() {
        for (const char* level : {"low", "medium", "high"}) {
            const auto b = localBody(request(level));
            QCOMPARE(b.value("reasoning_effort").toString(), QString::fromLatin1(level));
            QVERIFY(!b.contains("chat_template_kwargs"));
        }
    }
    void thinkingOff() {
        const auto b = localBody(request("off"));
        QVERIFY(!b.contains("reasoning_effort"));
        QCOMPARE(b.value("chat_template_kwargs").toObject().value("enable_thinking").toBool(true), false);
    }
    void claudeIgnoresIt() {
        const QByteArray body = buildMessagesBody(request("off"), "claude-test", false, {});
        QVERIFY(!body.contains("reasoning_effort"));
        QVERIFY(!body.contains("enable_thinking"));
        QCOMPARE(body, buildMessagesBody(request(""), "claude-test", false, {}));
    }
    void invalidRefusedBeforeSending() {
        LlmEndpointConfig c;
        c.baseUrl = "http://127.0.0.1:9/v1";  // never contacted: the request is refused first
        c.model = "test-model";
        c.network.mode = NetworkMode::LocalOnly;
        OpenAiCompatibleProvider p(c);
        const auto r = p.send(request("xhigh"));
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, ai::FailureKind::InvalidRequest);
        QCOMPARE(QString::fromStdString(r.failure.code), QString("compatible.reasoning_invalid"));
    }
};

MG_QTEST_GUILESS_MAIN(test_prompt_kit_local_body, TestPromptKitLocalBody)
#include "test_prompt_kit_local_body.moc"
