// MG-4314: through the real provider chain a text goes out whole or the request is refused before the send. Stand-in
// servers on 127.0.0.1 count the connections and keep each body; a song folder in memory holds the bookings. The longest
// text that may be sent has 400000 bytes. No real model, no spend.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
#include <memory>
#include <set>
#include <vector>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/orchestration/prompt_kit.h"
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
    r.content = ai::SongContent::noSong();  // MG-4338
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

    // Every entry of the provider factory, with the routes of specs/4314.../research.md section 2 that use it (R14, the batch,
    // has no chain: core.never_cut.records). Whole at 20001 bytes and at the limit; one byte more never reaches the adapter.
    void everyRouteEntry() {
        using E = ProviderEntryPoint;
        enum class To { Claude, Local, ClaudeCode };
        struct Row {
            const char* routes;
            E entry;
            To to;
            std::size_t ownLimit;  // 0: the default of the chain
        };
        const std::vector<Row> rows = {
            {"R1 AI verbs, R2 New song with AI (Claude API)", E::StudioVerbApi, To::Claude, 0},
            {"R3 AI verbs and New song with AI (Claude Code)", E::StudioClaudeCli, To::ClaudeCode, static_cast<std::size_t>(ai::kCliMaxRequestBytes)},
            {"R4 song batches (Claude Code)", E::ExperimentCli, To::ClaudeCode, std::size_t(1) << 20},
            {"R5 Compose with AI, R6 Generate > Compose, R8 Regenerate, Vary, Revise (Claude API)", E::StudioComposeClaude, To::Claude, 0},
            {"R5 Compose with AI, R7 Generate > Compose, R8 Regenerate, Vary, Revise (local model)", E::StudioComposeLocal, To::Local, 0},
            {"R9, R10 Composer roles (Claude API)", E::ComposerSession, To::Claude, 0},
            {"R9, R10 Composer roles (local model)", E::ComposerSession, To::Local, 0},
            {"R11 studio critique run, R12 studio critique s5a", E::StudioCliCritic, To::Local, orch::kS5aUserTextBound},
            {"R13 Check status (Claude API)", E::ProviderStudioCheck, To::Claude, 0},
            {"R13 Check status (local model)", E::ProviderStudioCheck, To::Local, 0},
            {"R13 test of a local server", E::ModelsConnectionTest, To::Local, 0},
            {"developer tool", E::SmokeTool, To::Claude, 0},
            {"developer tool", E::HybridRunTool, To::Local, 0},
            {"research tool", E::PairwiseJudge, To::Claude, 0},
            {"tests", E::Test, To::Claude, 0},
        };
        std::set<std::string> named;
        for (const auto& row : rows) named.insert(entryPointName(row.entry));
        for (int i = 0; entryPointName(static_cast<E>(i)) != "unknown"; ++i)
            QVERIFY2(named.count(entryPointName(static_cast<E>(i))) == 1, entryPointName(static_cast<E>(i)).c_str());  // a new entry needs a row

        struct Keeper : ai::ScriptedModelProvider {
            Keeper(std::vector<std::string>& seen, const ai::ProviderCapabilities& c) : ai::ScriptedModelProvider("inside", c, {}), seen_(seen) {}
            ai::StructuredResponse send(const ai::StructuredRequest& r) override {
                seen_.push_back(r.turns.back().text);
                ai::StructuredResponse a;
                a.ok = true;
                a.text = "OK";
                a.model = r.model;
                a.stopReason = ai::StopReason::EndTurn;
                a.isMock = true;
                return a;
            }
            std::vector<std::string>& seen_;
        };
        for (const auto& row : rows) {
            const QByteArray what = QByteArray(row.routes) + " / " + QByteArray::fromStdString(entryPointName(row.entry));
            const MockHttpServer nobody;  // only an address; the adapter below is a scripted MOCK
            std::vector<std::string> seen;
            ProviderFactory f;
            f.setAdapterBuilder([&](const AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
                return std::make_unique<Keeper>(seen, row.to == To::Local ? ai::localCompatibleCapabilities(false) : ai::claudeCapabilities());
            });
            ProviderChainOptions o;
            std::string model = "test-model";
            if (row.to == To::ClaudeCode) {
                ClaudeCodeCliConfig cli;
                cli.model = "claude-test-model";
                cli.fake = true;
                cli.support.helpNotAsked = true;  // MG-4116: no help is asked in this test
                cli.consent = [] { return true; };
                o.claudeCli = cli;
                model = "claude-test-model";
            } else {
                o = options(row.to == To::Claude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible, nobody);
            }
            o.entry = row.entry;
            if (row.ownLimit > 0) {
                o.privacy = defaultPrivacyPolicy();
                o.privacy->maxTurnChars = row.ownLimit;
            }
            auto chain = f.build(std::move(o));
            QVERIFY2(chain.ok(), (what + ": " + (chain ? "" : chain.error().message.c_str())).constData());
            const std::size_t limit = row.ownLimit > 0 ? row.ownLimit : kLimit;
            for (const std::size_t bytes : {std::size_t(20001), limit}) {
                auto r = request(textOf(bytes));
                r.model = model;
                const auto a = chain.value()->send(r);
                QVERIFY2(a.ok, (what + ": " + a.failure.message.c_str()).constData());
                QVERIFY2(!seen.empty() && seen.back() == r.turns[0].text, (what + ": a byte is missing").constData());
            }
            const std::size_t reached = seen.size();
            auto r = request(textOf(limit + 1));
            r.model = model;
            const auto a = chain.value()->send(r);
            QVERIFY2(!a.ok && a.failure.code == "privacy.text_too_long", (what + ": " + a.failure.code.c_str()).constData());
            QVERIFY2(seen.size() == reached && reached == 2, (what + ": the adapter was asked").constData());
        }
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
        chain.value()->stateContent(ai::SongContent::noSong());  // MG-4338: a prompt that the person typed
        ai::StructuredOptions typed;
        typed.content = ai::SongContent::noSong();
        ai::FallbackReport report;
        const auto plan = ai::planWithStructuredFallback(chain.value().get(), "ambient at 70 bpm in C major " + textOf(kLimit), 3, &report, typed);
        QVERIFY(plan.ok());
        QVERIFY(!report.usedProvider);
        QVERIFY2(report.note.rfind("provider ", 0) == 0 && report.note.find("privacy.text_too_long") != std::string::npos, report.note.c_str());
        QVERIFY2(report.note.find("the text is too long to send") != std::string::npos, report.note.c_str());
        QVERIFY2(report.note.find("after 0 request(s)") != std::string::npos, report.note.c_str());
        QCOMPARE(server.connections, 0);

        MockHttpServer localServer;  // the local model route plans through the other planner entry
        auto local = f.build(options(ai::ProviderKind::LocalCompatible, localServer));
        QVERIFY(local.ok());
        local.value()->stateContent(ai::SongContent::noSong());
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
