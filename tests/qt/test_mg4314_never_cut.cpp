// MG-4314: through the real provider chain a text goes out whole or the request is refused before the send. Stand-in
// servers on 127.0.0.1 count the connections and keep each body; a song folder in memory holds the bookings. The longest
// text that may be sent has 400000 bytes. No real model, no spend.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
#include <memory>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
constexpr std::size_t kLimit = 400000;
const std::string kEnd = "END-OF-THE-SONG";
const QByteArray kClaudeAnswer = R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"OK"}],)"
                                 R"("stop_reason":"end_turn","usage":{"input_tokens":300,"output_tokens":5}})";
const QByteArray kLocalAnswer = R"({"model":"test-model","choices":[{"message":{"role":"assistant","content":"OK"},"finish_reason":"stop"}],)"
                                R"("usage":{"prompt_tokens":300,"completion_tokens":5}})";

ProviderChainOptions options(ai::ProviderKind kind, const MockHttpServer& server) {
    NetworkSettings net;
    net.mode = NetworkMode::LocalOnly;
    const QString url = QString("http://127.0.0.1:%1").arg(server.port());
    ProviderChainOptions o;
    if (kind == ai::ProviderKind::Claude) {
        ClaudeConfig c;
        c.baseUrl = url;
        c.model = "test-model";
        c.timeoutMs = 20000;
        c.network = net;
        c.credential = [] { return std::optional<QString>("test-key-not-real-0000"); };
        c.consent = [] { return true; };
        o.claude = c;
    } else {
        LlmEndpointConfig c;
        c.baseUrl = url + "/v1";
        c.model = "test-model";
        c.timeoutMs = 20000;
        c.network = net;
        c.consent = [] { return true; };
        o.local = c;
    }
    return o;
}

// `bytes` bytes of short words with letters of one, two and three bytes, ending with kEnd.
std::string textOf(std::size_t bytes) {
    const std::string part = "la \xC3\xA9t\xC3\xA9 \xE2\x99\xAA ";
    std::string s;
    while (s.size() + part.size() + kEnd.size() <= bytes) s += part;
    while (s.size() + kEnd.size() < bytes) s += ((s.size() % 5) == 4) ? ' ' : 'o';
    return s + kEnd;
}

ai::StructuredRequest request(const std::string& text) {
    ai::StructuredRequest r;
    r.model = "test-model";
    r.turns = {{"user", text, {}, {}}};
    r.maxTokens = 16;
    return r;
}

// The text of the last message in a request that a stand-in server received.
std::string lastMessage(const QByteArray& raw) {
    const auto body = QJsonDocument::fromJson(raw.mid(raw.indexOf("\r\n\r\n") + 4)).object();
    const auto messages = body.value("messages").toArray();
    const auto content = messages.isEmpty() ? QJsonValue() : messages.last().toObject().value("content");
    if (content.isString()) return content.toString().toStdString();
    std::string all;
    const auto blocks = content.toArray();
    for (const auto& b : blocks) all += b.toObject().value("text").toString().toStdString();
    return all;
}
}  // namespace

class TestMg4314NeverCut : public QObject {
    Q_OBJECT
private slots:
    void wholeTextArrives() {
        for (auto kind : {ai::ProviderKind::Claude, ai::ProviderKind::LocalCompatible}) {
            for (std::size_t bytes : {std::size_t(20000), std::size_t(20001), std::size_t(61234), kLimit}) {
                MockHttpServer server;
                server.body = kind == ai::ProviderKind::Claude ? kClaudeAnswer : kLocalAnswer;
                ProviderFactory f;
                auto chain = f.build(options(kind, server));
                QVERIFY2(chain.ok(), chain ? "" : chain.error().message.c_str());
                const std::string text = textOf(bytes);
                QCOMPARE(text.size(), bytes);
                const auto r = chain.value()->send(request(text));
                QVERIFY2(r.ok, r.failure.message.c_str());
                QCOMPARE(server.requests.size(), 1);
                const std::string arrived = lastMessage(server.requests.first());
                QCOMPARE(arrived.size(), bytes);
                QVERIFY(arrived == text);
            }
        }
    }

    void tooLongIsRefusedBeforeAnyConnection() {
        for (auto kind : {ai::ProviderKind::Claude, ai::ProviderKind::LocalCompatible}) {
            MockHttpServer server;
            auto store = std::make_shared<ws::MemoryWorkspaceStore>();
            auto song = ws::WorkspaceService::create(*store, "never-cut");
            QVERIFY(song.ok());
            QVERIFY(ws::ProviderBudgetLedger(*store).openSession("never-cut", ws::BudgetLimitValues{}).ok());
            auto o = options(kind, server);
            o.persistentBudget = ProviderChainOptions::PersistentBudget{std::make_shared<ws::DirectBudgetPort>(*store), "never-cut", "melody", "prof_test"};
            o.persistentAudit = ProviderChainOptions::PersistentAudit{std::make_shared<ws::DirectAuditPort>(*store), "never-cut", "melody", "prof_test"};
            ProviderFactory f;
            auto chain = f.build(std::move(o));
            QVERIFY2(chain.ok(), chain ? "" : chain.error().message.c_str());
            const auto req = request(textOf(kLimit + 1));
            const auto before = chain.value()->refusalBeforeSend(req);
            QVERIFY(before.has_value());
            const auto r = chain.value()->send(req);
            QVERIFY(!r.ok);
            QCOMPARE(r.failure.code, std::string("privacy.text_too_long"));
            QCOMPARE(before->code, r.failure.code);
            QCOMPARE(before->message, r.failure.message);
            QVERIFY2(r.failure.message.find("400001 bytes") != std::string::npos && r.failure.message.find("nothing was sent") != std::string::npos,
                     r.failure.message.c_str());
            QTest::qWait(50);
            QCOMPARE(server.connections, 0);
            const auto booked = ws::ProviderBudgetLedger(*store).attempts("never-cut");
            QVERIFY(booked.ok());
            QCOMPARE(booked.value().size(), std::size_t(0));
            QCOMPARE(chain.value()->budgetLedger().attempts().size(), std::size_t(0));
            const auto rows = ws::ProviderAuditLog(*store).entries(10);
            QVERIFY(rows.ok());
            QCOMPARE(rows.value().size(), std::size_t(1));
            QVERIFY(!rows.value()[0].attempt.has_value());  // linked to no booking
        }
    }

    void claudeCodeRouteRefusesToo() {
        ProviderFactory f;
        int reached = 0;
        struct Counting : ai::ScriptedModelProvider {
            Counting(int& n) : ai::ScriptedModelProvider("inside", ai::claudeCapabilities(), {}), n_(n) {}
            ai::StructuredResponse send(const ai::StructuredRequest& r) override {
                ++n_;
                return ai::ScriptedModelProvider::send(r);
            }
            int& n_;
        };
        f.setAdapterBuilder([&reached](const AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Counting>(reached); });
        ClaudeCodeCliConfig c;
        c.model = "claude-test-model";
        c.fake = true;
        c.support.helpNotAsked = true;  // MG-4116: no help is asked in this test
        c.consent = [] { return true; };
        ProviderChainOptions o;
        o.claudeCli = c;
        o.entry = ProviderEntryPoint::ExperimentCli;
        auto chain = f.build(std::move(o));
        QVERIFY2(chain.ok(), chain ? "" : chain.error().message.c_str());
        const auto r = chain.value()->send(request(textOf(kLimit + 1)));
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.code, std::string("privacy.text_too_long"));
        QCOMPARE(reached, 0);
    }

    void previewSaysThatItWouldBeRefused() {
        MockHttpServer server;
        ProviderFactory f;
        auto chain = f.build(options(ai::ProviderKind::Claude, server));
        QVERIFY(chain.ok());
        const QString fits = renderPayloadPreview(chain.value()->previewPayload(request(textOf(30000))));
        QVERIFY(fits.contains(QString::fromStdString(kEnd)));
        QVERIFY(!fits.contains("would be refused") && !fits.contains("shortened"));
        const QString refused = renderPayloadPreview(chain.value()->previewPayload(request(textOf(kLimit + 1))));
        QVERIFY2(refused.contains("a text has 400001 bytes, over the limit of 400000: this request would be refused, not cut"),
                 qPrintable(refused.left(1500)));
        QCOMPARE(server.connections, 0);
    }

    // Generate > Compose: the plan request is refused, the song's note says why and that no request was sent.
    void composeNoteSaysWhy() {
        MockHttpServer server;
        ProviderFactory f;
        auto chain = f.build(options(ai::ProviderKind::Claude, server));
        QVERIFY(chain.ok());
        ai::FallbackReport report;
        const auto plan = ai::planWithStructuredFallback(chain.value().get(), "ambient at 70 bpm in C major " + textOf(kLimit), 3, &report);
        QVERIFY(plan.ok());
        QVERIFY(!report.usedProvider);
        QVERIFY2(report.note.rfind("provider ", 0) == 0 && report.note.find("privacy.text_too_long") != std::string::npos, report.note.c_str());
        QVERIFY2(report.note.find("the text is too long to send") != std::string::npos, report.note.c_str());
        QVERIFY2(report.note.find("after 0 request(s)") != std::string::npos, report.note.c_str());
        QCOMPARE(server.connections, 0);

        MockHttpServer localServer;  // the local model route plans through the other planner entry
        auto local = f.build(options(ai::ProviderKind::LocalCompatible, localServer));
        QVERIFY(local.ok());
        ai::FallbackReport second;
        QVERIFY(ai::planWithFallback(local.value().get(), "ambient at 70 bpm in C major " + textOf(kLimit), 2, 3, &second).ok());
        QVERIFY2(second.note.rfind("provider ", 0) == 0 && second.note.find("privacy.text_too_long") != std::string::npos &&
                     second.note.find("the text is too long to send") != std::string::npos && second.note.find("after 0 request(s)") != std::string::npos,
                 second.note.c_str());
        QCOMPARE(localServer.connections, 0);
    }
};

MG_QTEST_MAIN(test_mg4314_never_cut, TestMg4314NeverCut)
#include "test_mg4314_never_cut.moc"
