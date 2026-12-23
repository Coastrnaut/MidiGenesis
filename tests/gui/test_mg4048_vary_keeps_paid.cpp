// MG-4048: "Vary with AI" keeps every answer that was already paid for, the person's way. An offscreen Studio 2.0 window
// over a real song workspace folder connects Claude through the start screen (a scripted MOCK models list and a scripted
// MOCK adapter behind the real factory chain: consent, budget, audit, privacy). The person selects Bass notes of bars
// 5-6, opens Vary with AI, picks the provider route and three alternatives and creates them. The MOCK answers good, good,
// then "overloaded":
//   - while the third request is being sent, the first two answers are already stored candidates in the song folder;
//   - two candidates wait in Approvals, the song itself is unchanged, and the dialog says "2 of 3" and names the failure;
//   - the action's record counts three requests and names the failure;
//   - a new window on the same folder lists both candidates and sends nothing by itself.
// Every provider here is a MOCK, labelled as such; no network, no spend.
#include "mg_test_main.h"
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <deque>
#include <map>
#include <memory>
#include <mutex>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/mock_http_server.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "connect_claude_dialog.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/qt/providersettings.h"
#include "pianoroll_raster.h"  // LayeredRollWidget
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;
using mgtest::MockHttpServer;

namespace {

const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-mg4048-key-000000000000000");

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

MainWindow::Options opts(QTemporaryDir& d, std::shared_ptr<qt::CredentialStore> store) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("vary.mgworkspace");
    o.credentialStore = std::move(store);
    return o;
}

QByteArray claudeList() {  // scripted MOCK model list: one MOCK Opus
    return R"({"data":[{"id":"claude-opus-mock-8","display_name":"Claude Opus Mock 8","created_at":"2026-11-20T00:00:00Z","line":"opus",)"
           R"("lifecycle":"active","max_input_tokens":200000,"max_tokens":64000}],"has_more":false,"last_id":null})";
}
struct MockModels : ai::ClaudeModelsPort {  // scripted MOCK: never a real connection
    std::atomic<int> calls{0};
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++calls;
        return {ai::ProviderFailure{}, claudeList().toStdString()};
    }
    bool isMock() const override { return true; }
};

// Scripted MOCK Claude adapter: answers 1 and 2 are one Bass note each inside bars 5-6, answer 3 is "overloaded". At the
// third request it reads how many candidates the song folder already holds.
class VaryMock : public ai::ModelProvider {
public:
    std::function<std::size_t()> storedNow;
    std::string name() const override { return "scripted-claude-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        const int n = ++calls;
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        if (n == 3) {
            if (storedNow) storedAtThird = static_cast<int>(storedNow());
            out.failure = ai::makeFailure(ai::FailureKind::Overloaded, "mock.overloaded", "overloaded (mock 529)", 529);
            return out;
        }
        if (n > 3) {
            out.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, "mock.unscripted", "no scripted reply (mock)");
            return out;
        }
        NotePatch p;
        p.add = {NoteAdd{"Bass", 40 + n, 4 * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};
        out.ok = true;
        out.text = roleResultDocument("scripted mock answer", {}, p).dump();
        out.stopReason = ai::StopReason::EndTurn;
        out.usage.inputTokens = 500;
        out.usage.outputTokens = 80;
        out.usage.reported = true;
        return out;
    }
    void cancel() override {}
    std::atomic<int> calls{0};
    std::atomic<int> storedAtThird{-1};
};
// A MOCK that answers every request with one Bass note inside bars 5-6 (each action in the binding check).
class AnswerMock : public ai::ModelProvider {
public:
    explicit AnswerMock(ai::ProviderKind k) : kind_(k) {}
    std::string name() const override { return "scripted-answer-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = kind_;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        const int n = ++calls;
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = kind_;
        out.isMock = true;
        out.model = r.model;
        NotePatch p;
        p.add = {NoteAdd{"Bass", 40 + (n % 20), 4 * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};
        out.ok = true;
        out.text = roleResultDocument("scripted mock answer", {}, p).dump();
        out.stopReason = ai::StopReason::EndTurn;
        out.usage.inputTokens = 400;
        out.usage.outputTokens = 60;
        out.usage.reported = true;
        return out;
    }
    void cancel() override {}
    std::atomic<int> calls{0};

private:
    ai::ProviderKind kind_;
};

// MOCK: a good first answer, then a second reply that ends the action (not one result object, cut off at the output
// limit, or refused on this computer before it was sent, as the budget layer refuses it: LimitExceeded with no HTTP
// status); any later request is answered well, so a third send would store a second candidate.
enum class SecondReply { Malformed, CutOff, RefusedLocally };
class SecondReplyMock : public ai::ModelProvider {
public:
    explicit SecondReplyMock(SecondReply kind) : kind_(kind) {}
    std::string name() const override { return "scripted-second-reply-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        const int n = ++calls;
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        out.ok = true;
        out.stopReason = ai::StopReason::EndTurn;
        out.usage.inputTokens = 400;
        out.usage.outputTokens = 60;
        out.usage.reported = true;
        NotePatch p;
        p.add = {NoteAdd{"Bass", 40 + n, 4 * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};
        const std::string good = roleResultDocument("scripted mock answer", {}, p).dump();
        if (n == 2 && kind_ == SecondReply::RefusedLocally) {
            out.ok = false;
            out.usage = {};
            out.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.requests",
                                          "the session's request limit is reached; nothing was sent", 0);
        } else if (n == 2 && kind_ == SecondReply::Malformed) {
            out.text = "Here are some ideas for the bass (mock, not one result object)";
        } else if (n == 2) {
            out.text = good.substr(0, good.size() / 2);  // the reply stopped at the output limit
            out.stopReason = ai::StopReason::MaxTokens;
        } else {
            out.text = good;
        }
        return out;
    }
    void cancel() override {}
    std::atomic<int> calls{0};

private:
    SecondReply kind_;
};

// MOCK loopback LM Studio listing one loaded model (the local connection's offer).
const QByteArray kLoadedV1 = R"({"models":[
 {"type":"llm","publisher":"test","key":"test/mock-local-27b","display_name":"Mock Local 27B",
  "loaded_instances":[{"id":"test/mock-local-27b","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144,
  "format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":true}}
]})";

class Forwarder : public ai::ModelProvider {
public:
    explicit Forwarder(std::shared_ptr<ai::ModelProvider> p) : p_(std::move(p)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return p_->send(r); }
    void cancel() override { p_->cancel(); }

private:
    std::shared_ptr<ai::ModelProvider> p_;
};

template <class T>
T* waitForChild(QObject* root) {
    T* found = nullptr;
    for (int i = 0; i < 300 && !found; ++i) {
        for (auto* c : root->findChildren<T*>())
            if (c->isVisible()) found = c;
        if (!found) QTest::qWait(20);
    }
    return found;
}

std::size_t candidateEvents(ws::WorkspaceService& svc) {
    auto rd = svc.store().read();
    if (!rd.ok()) return 0;
    auto evs = rd.value()->events(100000);
    std::size_t n = 0;
    if (evs.ok())
        for (const auto& e : evs.value()) n += e.kind == kCandidateStoredEvent ? 1 : 0;
    return n;
}

std::size_t inboxPatches(ws::WorkspaceService& svc) {
    SessionService sessions(svc.store());
    auto inbox = buildApprovalInbox(svc, sessions);
    std::size_t n = 0;
    if (inbox.ok())
        for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
    return n;
}

}  // namespace

class TestMg4048VaryKeepsPaid : public QObject {
    Q_OBJECT
private slots:
    void varyKeepsPaidAnswers();
    // MG-4048 follow-up (lead): every contextual AI action through the studio's connection binding, with a connected
    // Claude and a connected local model (MOCK stand-ins): the request names a provider profile id the validation
    // accepts, so Create is available and one candidate is stored per action. Planted fault: the binding passes the
    // consent name ("claude@host:port") again.
    void everyActionClaude() { everyAction(false); }
    void everyActionLocal() { everyAction(true); }
    // MG-4048 T014 (FR-002, US1 AC2): a second reply that is not one result object, or one cut off at the output limit,
    // ends the action: the first answer stays stored, no third request is sent, and the record says requests 2 and names
    // the reason. Planted fault (scratch slot7-plant-4048-second.patch): the seam reads on past such a reply.
    void malformedSecondReply() { secondReplyEnds(SecondReply::Malformed); }
    void cutOffSecondReply() { secondReplyEnds(SecondReply::CutOff); }
    // Reader recheck (q-read of b0badd016d): a second request refused on this computer before it was sent ends the action
    // too, and is not counted: the record says 1 request (one really sent), not 2. Planted fault (scratch
    // slot7-plant-4048-count.patch): every attempt counted as a request.
    void refusedLocallySecondNotCounted() { secondReplyEnds(SecondReply::RefusedLocally); }

private:
    void everyAction(bool local);
    void secondReplyEnds(SecondReply kind);
};

void TestMg4048VaryKeepsPaid::secondReplyEnds(SecondReply kind) {
    const bool cutOff = kind == SecondReply::CutOff;
    const bool refused = kind == SecondReply::RefusedLocally;
    const QString code = cutOff ? QStringLiteral("ctx.reply_cut_off") : refused ? QStringLiteral("budget.requests") : QStringLiteral("ctx.reply_malformed");
    const std::int64_t sent = refused ? 1 : 2;  // the refused attempt never left the computer
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer noLocal;  // MOCK loopback port without a model server (the local probe finds nothing)
    noLocal.status = 404;
    noLocal.reason = "Not Found";
    noLocal.body = "{}";
    auto models = std::make_shared<MockModels>();
    auto adapter = std::make_shared<SecondReplyMock>(kind);
    auto w = std::make_unique<MainWindow>(opts(d, store));
    StudioAiConnection* conn = findStudioAiConnection(w.get());
    QVERIFY(conn);
    conn->setDetectPorts({static_cast<int>(noLocal.server.serverPort())});
    conn->setModelsPortFactory([models] { return models; });
    w->providerFactory().setAdapterBuilder([adapter](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<Forwarder>(adapter);
    });
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    w->document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
    QString why;
    QVERIFY2(w->document()->flushAutosave(&why), qPrintable(why));
    ws::WorkspaceService* svc = w->document()->workspaceService();
    QVERIFY(svc);
    const std::string head = svc->snapshot("main").value().revision.id.str();

    // Connect Claude the person's way, then Vary with AI on the Bass notes of bars 5-6, count 3.
    StartScreenDialog* s = w->studioShell()->openStartScreen();
    QVERIFY(s);
    s->composeAiButton()->click();
    auto* connect = waitForChild<ConnectClaudeDialog>(w.get());
    QVERIFY(connect);
    connect->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    connect->startConnect();
    QTRY_VERIFY_WITH_TIMEOUT(!s->isVisible(), 10000);
    auto* acts = w->findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(acts && acts->providerAvailable());
    const Composition stored = svc->snapshot("main").value().envelope.score;
    std::vector<StableId> bass;
    for (const auto& t : stored.tracks)
        if (t.name == "Bass")
            for (const auto& n : t.notes)
                if (n.start >= 4 * mgtest::kModeBar && n.start < 6 * mgtest::kModeBar) bass.push_back(n.id);
    QVERIFY(!bass.empty());
    QVERIFY(w->studioShell()->selection().setNotes(bass));
    ContextActionDialog* dlg = acts->openAction(w->studioShell()->layeredRoll(), ContextActionKind::Vary, ContextTargetKind::Selection);
    QVERIFY(dlg);
    dlg->routeBox()->setCurrentIndex(1);
    dlg->countBox()->setValue(3);
    dlg->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
    QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(dlg->statusText()));
    QVERIFY2(dlg->createCandidates(), qPrintable(dlg->statusText()));

    QCOMPARE(adapter->calls.load(), 2);  // no third request after the reply that ended the action
    QCOMPARE(inboxPatches(*svc), std::size_t(1));  // the first answer waits in Approvals
    QCOMPARE(svc->snapshot("main").value().revision.id.str(), head);  // the song itself is unchanged
    const QString status = dlg->statusText();
    QVERIFY2(status.contains(QStringLiteral("1 of 3")) && status.contains(code) && status.contains(QStringLiteral("nothing was sent again")),
             qPrintable(status));
    QVERIFY2(status.contains(QStringLiteral("after %1 request(s)").arg(sent)), qPrintable(status));
    SessionService sessions(svc->store());
    ContextActionService actions(*svc, sessions);
    auto listed = actions.list();
    QVERIFY(listed.ok() && !listed.value().empty());
    const ContextActionView& v = listed.value().back();
    QVERIFY(v.state == ContextActionState::Stored);
    QCOMPARE(v.candidates.size(), std::size_t(1));
    QCOMPARE(v.requests, sent);
    QCOMPARE(QString::fromStdString(v.failure), code);
    dlg->close();
    qInfo("mg4048 T014 %s: 2 MOCK calls (good, %s), 1 candidate stored, record requests %lld failure %s",
          cutOff ? "cut-off" : refused ? "refused-locally" : "malformed", cutOff ? "cut off" : refused ? "refused before sending" : "not one object",
          static_cast<long long>(sent), qPrintable(code));
}

void TestMg4048VaryKeepsPaid::everyAction(bool local) {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer lm;  // MOCK loopback port: a loaded model for the local case, nothing for the Claude case
    if (local) {
        lm.status = 200;
        lm.reason = "OK";
        lm.body = kLoadedV1;
    } else {
        lm.status = 404;
        lm.reason = "Not Found";
        lm.body = "{}";
    }
    auto models = std::make_shared<MockModels>();
    auto adapter = std::make_shared<AnswerMock>(local ? ai::ProviderKind::LocalCompatible : ai::ProviderKind::Claude);
    auto w = std::make_unique<MainWindow>(opts(d, store));
    StudioAiConnection* conn = findStudioAiConnection(w.get());
    QVERIFY(conn);
    conn->setDetectPorts({static_cast<int>(lm.server.serverPort())});
    conn->setModelsPortFactory([models] { return models; });
    w->providerFactory().setAdapterBuilder([adapter](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<Forwarder>(adapter);
    });
    w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    w->document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
    QString why;
    QVERIFY2(w->document()->flushAutosave(&why), qPrintable(why));
    ws::WorkspaceService* svc = w->document()->workspaceService();
    QVERIFY(svc);

    // Connect the person's way from the start screen.
    StartScreenDialog* s = w->studioShell()->openStartScreen();
    QVERIFY(s);
    s->composeAiButton()->click();
    if (local) {
        auto* offer = waitForChild<LocalModelOfferDialog>(w.get());
        QVERIFY2(offer, "the detected loopback model is offered");
        offer->useButton()->click();
    } else {
        auto* connect = waitForChild<ConnectClaudeDialog>(w.get());
        QVERIFY(connect);
        connect->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
        connect->startConnect();
    }
    QTRY_VERIFY_WITH_TIMEOUT(!s->isVisible(), 10000);
    QCOMPARE(w->studioShell()->onlineOffer().mode(), ai::OfferMode::Connected);

    auto* acts = w->findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(acts);
    if (local) {
        // Contextual AI actions are bound to the Claude route only; with a connected local model they offer the offline
        // engine and nothing reaches the model (an open scope question for the lead, not part of this fix).
        QVERIFY(!acts->providerAvailable());
        QCOMPARE(adapter->calls.load(), 0);
        qInfo("mg4048 binding (local): contextual actions offer the offline engine only; 0 MOCK requests");
        return;
    }
    QVERIFY(acts->providerAvailable());
    const Composition stored = svc->snapshot("main").value().envelope.score;
    std::vector<StableId> bass;
    for (const auto& t : stored.tracks)
        if (t.name == "Bass")
            for (const auto& n : t.notes)
                if (n.start >= 4 * mgtest::kModeBar && n.start < 6 * mgtest::kModeBar) bass.push_back(n.id);
    QVERIFY(!bass.empty());
    std::size_t expected = inboxPatches(*svc);
    QVERIFY(w->studioShell()->selection().setNotes(bass));
    for (ContextActionKind kind : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
        ContextActionDialog* dlg = acts->openAction(w->studioShell()->layeredRoll(), kind, ContextTargetKind::Selection);
        QVERIFY(dlg);
        dlg->routeBox()->setCurrentIndex(1);  // the connected model (a MOCK behind the connection)
        if (dlg->countBox()->isEnabled()) dlg->countBox()->setValue(1);
        dlg->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
        const std::string name(contextActionName(kind));
        QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(QString::fromStdString(name) + ": " + dlg->statusText()));
        QVERIFY2(dlg->createCandidates(), qPrintable(QString::fromStdString(name) + ": " + dlg->statusText()));
        ++expected;
        QCOMPARE(inboxPatches(*svc), expected);
        dlg->close();
    }
    SessionService sessions(svc->store());
    ContextActionService actions(*svc, sessions);
    auto listed = actions.list();
    QVERIFY(listed.ok() && listed.value().size() >= 3);
    for (const auto& v : listed.value()) {
        if (v.route != ContextRoute::Provider) continue;
        QVERIFY2(isValidProviderProfileId(v.providerProfile), v.providerProfile.c_str());
    }
    qInfo("mg4048 binding (%s): regenerate, vary and revise each stored one candidate; %d MOCK requests; profile %s",
          local ? "local" : "claude", adapter->calls.load(), listed.value().back().providerProfile.c_str());
}

void TestMg4048VaryKeepsPaid::varyKeepsPaidAnswers() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer noLocal;  // MOCK loopback port without a model server (the local probe finds nothing)
    noLocal.status = 404;
    noLocal.reason = "Not Found";
    noLocal.body = "{}";
    auto models = std::make_shared<MockModels>();
    auto adapter = std::make_shared<VaryMock>();

    auto w = std::make_unique<MainWindow>(opts(d, store));
    StudioAiConnection* conn = findStudioAiConnection(w.get());
    QVERIFY(conn);
    conn->setDetectPorts({static_cast<int>(noLocal.server.serverPort())});
    conn->setModelsPortFactory([models] { return models; });
    w->providerFactory().setAdapterBuilder([adapter](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<Forwarder>(adapter);
    });
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));

    // The person's song: the fixture's Bass part, stored in the song folder.
    w->document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
    QString why;
    QVERIFY2(w->document()->flushAutosave(&why), qPrintable(why));
    ws::WorkspaceService* svc = w->document()->workspaceService();
    QVERIFY(svc);
    const std::string head = svc->snapshot("main").value().revision.id.str();
    adapter->storedNow = [svc] { return candidateEvents(*svc); };

    // Connect Claude the person's way: start screen -> Compose with AI -> Connect Claude -> paste the key.
    StartScreenDialog* s = w->studioShell()->openStartScreen();
    QVERIFY(s);
    s->composeAiButton()->click();
    auto* connect = waitForChild<ConnectClaudeDialog>(w.get());
    QVERIFY(connect);
    connect->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    connect->startConnect();
    QTRY_VERIFY_WITH_TIMEOUT(!s->isVisible(), 10000);
    QCOMPARE(w->studioShell()->onlineOffer().mode(), ai::OfferMode::Connected);
    QCOMPARE(adapter->calls.load(), 0);

    // Select the Bass notes of bars 5-6 and open Vary with AI from the layered roll.
    auto* acts = w->findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(acts && acts->providerAvailable());
    const Composition stored = svc->snapshot("main").value().envelope.score;
    std::vector<StableId> bass;
    for (const auto& t : stored.tracks)
        if (t.name == "Bass")
            for (const auto& n : t.notes)
                if (n.start >= 4 * mgtest::kModeBar && n.start < 6 * mgtest::kModeBar) bass.push_back(n.id);
    QVERIFY(!bass.empty());
    QVERIFY(w->studioShell()->selection().setNotes(bass));
    ContextActionDialog* dlg = acts->openAction(w->studioShell()->layeredRoll(), ContextActionKind::Vary, ContextTargetKind::Selection);
    QVERIFY(dlg);
    dlg->routeBox()->setCurrentIndex(1);  // the AI provider (the MOCK behind the connection)
    dlg->countBox()->setValue(3);
    dlg->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
    QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(dlg->statusText()));
    QVERIFY2(dlg->createCandidates(), qPrintable(dlg->statusText()));

    // Three requests, the first two answers stored before the third was sent.
    QCOMPARE(adapter->calls.load(), 3);
    QCOMPARE(adapter->storedAtThird.load(), 2);
    QCOMPARE(inboxPatches(*svc), std::size_t(2));
    QCOMPARE(svc->snapshot("main").value().revision.id.str(), head);  // the song itself is unchanged
    const QString status = dlg->statusText();
    QVERIFY2(status.contains(QStringLiteral("2 of 3")), qPrintable(status));
    QVERIFY2(status.contains(QStringLiteral("mock.overloaded")), qPrintable(status));
    QVERIFY2(status.contains(QStringLiteral("nothing was sent again")), qPrintable(status));
    {
        SessionService sessions(svc->store());
        ContextActionService actions(*svc, sessions);
        auto listed = actions.list();
        QVERIFY(listed.ok() && !listed.value().empty());
        const ContextActionView& v = listed.value().back();
        QVERIFY(v.state == ContextActionState::Stored);
        QCOMPARE(v.candidates.size(), std::size_t(2));
        QCOMPARE(v.requests, std::int64_t(3));
        QCOMPARE(QString::fromStdString(v.failure), QStringLiteral("mock.overloaded"));
        QVERIFY(v.mock);
    }
    dlg->close();

    // A new window on the same folder: both candidates are listed and nothing is sent by itself.
    w.reset();
    auto w2 = std::make_unique<MainWindow>(opts(d, store));
    w2->providerFactory().setAdapterBuilder([adapter](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<Forwarder>(adapter);
    });
    w2->show();
    QVERIFY(QTest::qWaitForWindowExposed(w2.get()));
    QTest::qWait(200);
    ws::WorkspaceService* svc2 = w2->document()->workspaceService();
    QVERIFY(svc2);
    QCOMPARE(inboxPatches(*svc2), std::size_t(2));
    QCOMPARE(adapter->calls.load(), 3);
    qInfo("mg4048 ac01 studio: 3 MOCK requests (good, good, overloaded), 2 candidates stored before the third, record requests 3 "
          "failure mock.overloaded; reopened: 2 listed, 0 requests sent");
}

MG_QTEST_MAIN(test_mg4048_vary_keeps_paid, TestMg4048VaryKeepsPaid)
#include "test_mg4048_vary_keeps_paid.moc"
