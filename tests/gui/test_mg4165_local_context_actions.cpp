// MG-4165: Vary, Regenerate and Revise can use a connected local model, the person's way. An offscreen Studio 2.0 window
// over a real song workspace folder connects a local model from the start screen (a MOCK loopback server that lists one
// loaded model, and a labelled MOCK adapter behind the real provider chain: consent, budget, audit, privacy). Then:
//   - probeLocalBinding: prints what the action window offers after the connection (T001, the cause of the refusal);
//   - localRouteOffered (AC-1): each of the three actions offers the local model and stores one candidate naming its
//     provider profile;
//   - noPaidRoute (AC-2): with a Claude key stored, nothing is built or sent for Claude; a failed local answer ends the
//     action with its reason, nothing is resent, and the offline engine works only when the person chooses it;
//   - reasonShown (AC-3): with no model connected, and with a local provider chosen without a model id, the action window
//     says why no model can be used, and with none connected how to connect one;
//   - detectedIsNotChosen (FR-004a): a local model that was found and not taken is not used;
//   - localOnly (AC-4): local-only network mode, and every adapter built is the local one on the loopback stand-in.
// Every provider here is a MOCK, labelled as such; no network, no spend.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/mock_http_server.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/qt/providersettings.h"
#include "pianoroll_raster.h"  // LayeredRollWidget
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;
using mgtest::MockHttpServer;

namespace {

const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-mg4165-key-000000000000000");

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
    o.workspaceDir = d.filePath("local.mgworkspace");
    o.credentialStore = std::move(store);
    return o;
}

// MOCK loopback LM Studio listing one loaded model (the local connection's offer).
const QByteArray kLoadedV1 = R"({"models":[
 {"type":"llm","publisher":"test","key":"test/mock-local-27b","display_name":"Mock Local 27B",
  "loaded_instances":[{"id":"test/mock-local-27b","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144,
  "format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":true}}
]})";

// Scripted MOCK adapter: one Bass note inside bars 5-6 per answer; from request `failAt` on (0 = never) an "overloaded".
class AnswerMock : public ai::ModelProvider {
public:
    explicit AnswerMock(ai::ProviderKind k) : kind_(k) {}
    std::string name() const override { return "scripted-answer-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        // A local model on this computer reports the capabilities of one (loopback, no consent needed); Claude its own.
        return kind_ == ai::ProviderKind::LocalCompatible ? ai::localCompatibleCapabilities(false) : ai::claudeCapabilities();
    }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        const int n = ++calls;
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = kind_;
        out.isMock = true;
        out.model = r.model;
        if (failAt > 0 && n >= failAt) {
            out.failure = ai::makeFailure(ai::FailureKind::Overloaded, "mock.overloaded", "overloaded (mock 529)", 529);
            return out;
        }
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
    std::atomic<int> failAt{0};

private:
    ai::ProviderKind kind_;
};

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

std::size_t inboxPatches(ws::WorkspaceService& svc) {
    SessionService sessions(svc.store());
    auto inbox = buildApprovalInbox(svc, sessions);
    std::size_t n = 0;
    if (inbox.ok())
        for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
    return n;
}

// One window over a new song, the MOCK chain recorded: which adapters were built (kind and local address).
struct Rig {
    QTemporaryDir d;
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    MockHttpServer lm;
    std::shared_ptr<AnswerMock> local = std::make_shared<AnswerMock>(ai::ProviderKind::LocalCompatible);
    std::shared_ptr<AnswerMock> claude = std::make_shared<AnswerMock>(ai::ProviderKind::Claude);
    std::mutex m;
    std::vector<std::pair<ai::ProviderKind, QString>> built;  // adapter kind, local base URL
    std::unique_ptr<MainWindow> w;
    ws::WorkspaceService* svc = nullptr;
    ContextAiActions* acts = nullptr;

    Rig() {
        lm.status = 200;
        lm.reason = "OK";
        lm.body = kLoadedV1;
    }
    QString port() const { return QString::number(lm.server.serverPort()); }
    // Opens the window and stores the song; with `connect`, connects the detected local model from the start screen.
    void open(bool connect) {
        w = std::make_unique<MainWindow>(opts(d, store));
        StudioAiConnection* conn = findStudioAiConnection(w.get());
        QVERIFY(conn);
        conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
        conn->setDetectPorts({static_cast<int>(lm.server.serverPort())});
        w->providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> {
            {
                std::lock_guard<std::mutex> g(m);
                built.emplace_back(s.kind, s.local ? s.local->baseUrl : QString());
            }
            return std::make_unique<Forwarder>(s.kind == ai::ProviderKind::Claude ? std::shared_ptr<ai::ModelProvider>(claude)
                                                                                  : std::shared_ptr<ai::ModelProvider>(local));
        });
        w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        w->document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
        QString why;
        QVERIFY2(w->document()->flushAutosave(&why), qPrintable(why));
        svc = w->document()->workspaceService();
        QVERIFY(svc);
        if (connect) {
            StartScreenDialog* s = w->studioShell()->openStartScreen();
            QVERIFY(s);
            s->composeAiButton()->click();
            auto* offer = waitForChild<LocalModelOfferDialog>(w.get());
            QVERIFY2(offer, "the detected loopback model is offered");
            offer->useButton()->click();
            QTRY_VERIFY_WITH_TIMEOUT(!s->isVisible(), 10000);
            QCOMPARE(w->studioShell()->onlineOffer().mode(), ai::OfferMode::Connected);
        }
        acts = w->findChild<ContextAiActions*>("contextAiActions");
        QVERIFY(acts);
        std::vector<StableId> bass;
        for (const auto& t : svc->snapshot("main").value().envelope.score.tracks)
            if (t.name == "Bass")
                for (const auto& n : t.notes)
                    if (n.start >= 4 * mgtest::kModeBar && n.start < 6 * mgtest::kModeBar) bass.push_back(n.id);
        QVERIFY(!bass.empty());
        QVERIFY(w->studioShell()->selection().setNotes(bass));
    }
    ContextActionDialog* action(ContextActionKind kind, int route) {
        ContextActionDialog* dlg = acts->openAction(w->studioShell()->layeredRoll(), kind, ContextTargetKind::Selection);
        if (!dlg) return nullptr;
        dlg->routeBox()->setCurrentIndex(route);
        if (dlg->countBox()->isEnabled()) dlg->countBox()->setValue(1);
        dlg->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
        dlg->refreshPreview();
        return dlg;
    }
    QString localProfile() {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        auto p = qt::profileFromSettings(qt::loadProviderSettings(s));
        return p.ok() ? QString::fromStdString(p.value().id) : QString();
    }
    std::size_t builtOf(ai::ProviderKind k) {
        std::lock_guard<std::mutex> g(m);
        std::size_t n = 0;
        for (const auto& b : built) n += b.first == k ? 1 : 0;
        return n;
    }
};

}  // namespace

class TestMg4165LocalContextActions : public QObject {
    Q_OBJECT
private slots:
    void probeLocalBinding();
    void localRouteOffered();
    void noPaidRoute();
    void reasonShown();
    void localOnly();
    void detectedIsNotChosen();
};

void TestMg4165LocalContextActions::probeLocalBinding() {
    Rig r;
    r.open(true);
    if (QTest::currentTestFailed()) return;
    ContextActionDialog* dlg = r.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg);
    qInfo("mg4165 probe: providerAvailable=%d route item=\"%s\" status=\"%s\"", int(r.acts->providerAvailable()),
          qPrintable(dlg->routeBox()->itemText(1)), qPrintable(dlg->statusText()));
    dlg->close();
}

void TestMg4165LocalContextActions::localRouteOffered() {
    Rig r;
    r.open(true);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(r.acts->providerAvailable(), "the connected local model is offered to the context actions");
    const QString profile = r.localProfile();
    QVERIFY(!profile.isEmpty());
    std::size_t expected = inboxPatches(*r.svc);
    for (ContextActionKind kind : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
        const QString name = QString::fromStdString(std::string(contextActionName(kind)));
        ContextActionDialog* dlg = r.action(kind, 1);
        QVERIFY(dlg);
        QVERIFY2(dlg->routeBox()->itemText(1).contains(QStringLiteral("test/mock-local-27b")), qPrintable(dlg->routeBox()->itemText(1)));
        QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(name + ": " + dlg->statusText()));
        QVERIFY2(dlg->createCandidates(), qPrintable(name + ": " + dlg->statusText()));
        QCOMPARE(inboxPatches(*r.svc), ++expected);
        dlg->close();
    }
    QCOMPARE(r.local->calls.load(), 3);
    SessionService sessions(r.svc->store());
    ContextActionService actions(*r.svc, sessions);
    auto listed = actions.list();
    QVERIFY(listed.ok());
    int provider = 0;
    for (const auto& v : listed.value()) {
        if (v.route != ContextRoute::Provider) continue;
        ++provider;
        QVERIFY2(isValidProviderProfileId(v.providerProfile), v.providerProfile.c_str());
        QCOMPARE(QString::fromStdString(v.providerProfile), profile);
    }
    QCOMPARE(provider, 3);
    qInfo("mg4165 ac01: regenerate, vary and revise each stored one candidate through the local MOCK (%d requests), profile %s",
          r.local->calls.load(), qPrintable(profile));
}

void TestMg4165LocalContextActions::noPaidRoute() {
    Rig r;
    r.store->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] = kFakeKey;  // a paid route exists on this computer
    r.open(true);
    if (QTest::currentTestFailed()) return;
    QVERIFY(r.acts->providerAvailable());
    ContextActionDialog* ok = r.action(ContextActionKind::Regenerate, 1);
    QVERIFY(ok);
    QVERIFY2(ok->createCandidates(), qPrintable(ok->statusText()));
    ok->close();
    QCOMPARE(r.local->calls.load(), 1);

    // The local model fails: the action ends with the reason, nothing is resent and no other route is tried.
    r.local->failAt = 2;
    const std::size_t before = inboxPatches(*r.svc);
    ContextActionDialog* dlg = r.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg);
    dlg->countBox()->setValue(3);
    QVERIFY(!dlg->createCandidates());
    const QString status = dlg->statusText();
    QVERIFY2(status.contains(QStringLiteral("mock.overloaded")), qPrintable(status));
    QCOMPARE(r.local->calls.load(), 2);
    QCOMPARE(inboxPatches(*r.svc), before);

    // The person chooses the offline engine: it works and is marked offline; the model is not asked again.
    dlg->routeBox()->setCurrentIndex(0);
    dlg->countBox()->setValue(1);
    dlg->refreshPreview();
    QVERIFY2(dlg->createCandidates(), qPrintable(dlg->statusText()));
    QCOMPARE(inboxPatches(*r.svc), before + 1);
    QCOMPARE(r.local->calls.load(), 2);
    dlg->close();
    SessionService sessions(r.svc->store());
    ContextActionService actions(*r.svc, sessions);
    auto listed = actions.list();
    QVERIFY(listed.ok() && !listed.value().empty());
    QVERIFY(listed.value().back().route == ContextRoute::Offline);
    QVERIFY(listed.value().back().providerProfile.rfind("pp_", 0) != 0);  // no provider profile on the offline result

    QCOMPARE(r.claude->calls.load(), 0);
    QCOMPARE(r.builtOf(ai::ProviderKind::Claude), std::size_t(0));
    qInfo("mg4165 ac02: Claude key stored, 0 Claude adapters built and 0 Claude requests; local failure shown after 1 request, "
          "nothing resent; offline candidate stored only on the person's choice");
}

void TestMg4165LocalContextActions::reasonShown() {
    {
        Rig r;  // nothing connected
        r.open(false);
        if (QTest::currentTestFailed()) return;
        QVERIFY(!r.acts->providerAvailable());
        ContextActionDialog* dlg = r.action(ContextActionKind::Vary, 1);
        QVERIFY(dlg);
        const QString item = dlg->routeBox()->itemText(1);
        QVERIFY2(item.contains(QStringLiteral("none: no AI model is connected")), qPrintable(item));
        QVERIFY2(dlg->statusText().contains(QStringLiteral("no AI model is connected")), qPrintable(dlg->statusText()));
        // US3 scenario 1: the window also says how to connect one (reader K)
        QVERIFY2(item.contains(QStringLiteral("Connect AI")), qPrintable(item));
        QVERIFY2(dlg->statusText().contains(QStringLiteral("Connect AI")), qPrintable(dlg->statusText()));
        QVERIFY2(dlg->statusText().contains(QStringLiteral("offline engine")), qPrintable(dlg->statusText()));
        dlg->close();
    }
    {
        Rig r;  // a local provider chosen without a model id
        {
            QSettings s(r.d.filePath("settings.ini"), QSettings::IniFormat);
            qt::ProviderSettings ps = qt::loadProviderSettings(s);
            ps.provider = qt::ProviderChoice::LocalCompatible;
            ps.localEndpoint = QStringLiteral("http://127.0.0.1:%1/v1").arg(r.port());
            ps.localModel.clear();
            qt::saveProviderSettings(s, ps);
            qt::NetworkSettings net = qt::loadNetworkSettings(s);
            net.mode = qt::NetworkMode::LocalOnly;
            qt::saveNetworkSettings(s, net);
        }
        r.open(false);
        if (QTest::currentTestFailed()) return;
        QVERIFY(!r.acts->providerAvailable());
        ContextActionDialog* dlg = r.action(ContextActionKind::Regenerate, 1);
        QVERIFY(dlg);
        const QString item = dlg->routeBox()->itemText(1);
        QVERIFY2(item.contains(QStringLiteral("none: no model is selected for")), qPrintable(item));
        QVERIFY2(dlg->statusText().contains(QStringLiteral("no model is selected for")), qPrintable(dlg->statusText()));
        dlg->close();
        QCOMPARE(r.local->calls.load(), 0);
    }
    qInfo("mg4165 ac03: the route item and status line name the reason (no AI model is connected, with the way to connect one; no model is selected)");
}

void TestMg4165LocalContextActions::localOnly() {
    Rig r;
    r.open(true);
    if (QTest::currentTestFailed()) return;
    {
        QSettings s(r.d.filePath("settings.ini"), QSettings::IniFormat);
        QVERIFY(qt::loadNetworkSettings(s).mode == qt::NetworkMode::LocalOnly);
    }
    ContextActionDialog* dlg = r.action(ContextActionKind::Revise, 1);
    QVERIFY(dlg);
    QVERIFY2(dlg->createCandidates(), qPrintable(dlg->statusText()));
    dlg->close();
    QCOMPARE(r.local->calls.load(), 1);
    std::lock_guard<std::mutex> g(r.m);
    QVERIFY(!r.built.empty());
    const QString loopback = QStringLiteral("127.0.0.1:%1").arg(r.port());
    for (const auto& b : r.built) {
        QVERIFY(b.first == ai::ProviderKind::LocalCompatible);
        QVERIFY2(b.second.contains(loopback) || b.second.contains(QStringLiteral("localhost:%1").arg(r.port())), qPrintable(b.second));
    }
    QCOMPARE(r.claude->calls.load(), 0);
    qInfo("mg4165 ac04: local-only mode; %d adapters built, all local on %s; 0 other requests", int(r.built.size()), qPrintable(loopback));
}

// MG-4165 FR-004a: the look finds a running local model and the person doesn't take it: the actions have no model, and no
// provider is built for the one that was found.
void TestMg4165LocalContextActions::detectedIsNotChosen() {
    Rig r;
    r.open(false);
    if (QTest::currentTestFailed()) return;
    QVERIFY(r.w->studioShell()->connectAi());
    auto* offer = waitForChild<LocalModelOfferDialog>(r.w.get());
    QVERIFY2(offer, "the running local model was not found");
    QPointer<LocalModelOfferDialog> open = offer;
    offer->cancelButton()->click();
    QTRY_VERIFY(!open || !open->isVisible());
    QVERIFY(!r.acts->providerAvailable());
    ContextActionDialog* dlg = r.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg);
    const QString item = dlg->routeBox()->itemText(1);
    QVERIFY2(item.contains(QStringLiteral("none: ")) && !item.contains(QStringLiteral("test/mock-local-27b")), qPrintable(item));
    dlg->close();
    QCOMPARE(r.local->calls.load(), 0);
    QCOMPARE(r.builtOf(ai::ProviderKind::LocalCompatible), std::size_t(0));
}

MG_QTEST_MAIN(test_mg4165_local_context_actions, TestMg4165LocalContextActions)
#include "test_mg4165_local_context_actions.moc"
