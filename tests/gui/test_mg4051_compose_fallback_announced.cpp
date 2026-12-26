// MG-4051 (MG-2570): Compose with Claude and Compose with the local model fall back to the offline planner when the
// plan request fails. The person's way: the studio window offscreen, a scripted MOCK adapter behind the window's real
// provider chain (setAdapterBuilder), Compose on each route. The notice center and the status bar must name the failure,
// say the song was made offline and that nothing was sent again; the MOCK counts the requests. Keys are fake; nothing
// is contacted. Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QScopeGuard>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/paid_work_gate.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/shell/notifications.h"
#include "notification_area.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kFakeKey = "sk-ant-api03-FAKEFAKEFAKE-mg4051-fallback-0000000000000-QE01";

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        auto v = qt::validateApiKey(s);
        if (!v) return v.error();
        items[t] = v.value();
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");  // the person's studio: its notification centre holds the notice
    o.workspaceDir = d.filePath("compose.mgworkspace");
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg4051-memory";
    return o;
}
// The finished handler runs on the window's thread after the job thread ends (a queued signal): wait for its status line.
bool composeShown(MainWindow& w) {
    for (int i = 0; i < 500; ++i) {
        if (w.statusBar()->currentMessage().startsWith(QStringLiteral("Compose done"))) return true;
        QTest::qWait(20);
    }
    return false;
}

// MOCK adapter: every request fails with the scripted failure; it counts the requests that reached it.
struct FailingMock : ai::ModelProvider {
    FailingMock(ai::ProviderCapabilities c, ai::ProviderFailure f, std::atomic<int>& n) : caps(c), failure(std::move(f)), sends(n) {}
    std::string name() const override { return "mock-failing"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return caps; }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        ai::StructuredResponse r;
        r.ok = false;
        r.failure = failure;
        return r;
    }
    ai::ProviderCapabilities caps;
    ai::ProviderFailure failure;
    std::atomic<int>& sends;
};

// MOCK adapter (T013): every request is answered, but with text that is not a plan; it counts the requests.
struct NotAPlanMock : ai::ModelProvider {
    NotAPlanMock(ai::ProviderCapabilities c, std::atomic<int>& n) : caps(c), sends(n) {}
    std::string name() const override { return "mock-not-a-plan"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return caps; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++sends;
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.model = req.model;
        r.providerKind = caps.kind;
        r.text = "Sure! An ambient piece in C major sounds lovely (mock prose, not a plan).";
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }
    ai::ProviderCapabilities caps;
    std::atomic<int>& sends;
};

void installNotAPlan(MainWindow& w, std::atomic<int>& sends) {
    w.providerFactory().setAdapterBuilder([&sends](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
        auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
        caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;
        return std::make_unique<NotAPlanMock>(caps, sends);
    });
}

void installFailing(MainWindow& w, ai::ProviderFailure f, std::atomic<int>& sends) {
    w.providerFactory().setAdapterBuilder([f, &sends](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
        auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
        caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;
        return std::make_unique<FailingMock>(caps, f, sends);
    });
}

void readyForClaude(ModelManager* m) {
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint("http://127.0.0.1:9");  // never contacted: the adapter is a MOCK
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    QVERIFY(m->saveApiKey(kFakeKey));
}
void readyForLocal(ModelManager* m) {
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    m->setProvider(qt::ProviderChoice::LocalCompatible);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint("http://127.0.0.1:9/v1");
    m->setEndpoint("http://127.0.0.1:9/v1");
    m->setModelName("test-model");
}

std::string noticeText(const shell::Notice& n) { return n.title + " " + n.happened + " " + n.safe + " " + n.notSaved + " " + n.details; }
// The notices that announce an offline plan after a failed AI plan.
std::vector<std::string> planFallbackNotices(MainWindow& w) {
    std::vector<std::string> out;
    auto* hub = w.findChild<NotificationHub*>();
    if (!hub) return out;
    for (const auto& n : hub->center().notices()) {
        const std::string t = noticeText(n);
        if (t.find("Compose: the AI plan failed") != std::string::npos) out.push_back(t);  // not the status-line copy
    }
    return out;
}
bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }
}  // namespace

class TestMg4051ComposeFallbackAnnounced : public QObject {
    Q_OBJECT
private slots:
    // MG-4707 FR-001, FR-007: with the open song's save failing, Compose with Claude asks no consent and sends nothing, and
    // the status says why; once saving works nothing is sent by itself; the next Compose sends.
    void composePausedWhileSavingFails() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        if (!w.document()->attached()) QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());
        std::atomic<int> sends{0};
        installFailing(w, ai::makeFailure(ai::FailureKind::Timeout, "mock.timeout", "no reply in time (mock)"), sends);
        readyForClaude(w.models());
        int prompts = 0;
        w.setConsentPrompter([&prompts](const qt::ConsentRequest&) { ++prompts; return qt::ConsentScope::Session; });
        QVERIFY(w.document()->saveTracker());
        w.document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        QCOMPARE(w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3), -1);
        QCOMPARE(sends.load(), 0);
        QCOMPARE(prompts, 0);
        const QString status = w.statusBar()->currentMessage();
        QVERIFY2(status.contains("saving the song is failing"), qPrintable(status));
        w.document()->saveTracker()->clearFailure();
        QTest::qWait(50);
        QCOMPARE(sends.load(), 0);  // FR-007: nothing resent by itself
        const int id = w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
        QVERIFY(id > 0);
        QVERIFY(w.jobs()->waitFor(id, 60000));
        QCOMPARE(sends.load(), 1);
    }
    // MG-4707 (research: the repair of Generate > Compose had no new save check): saving starts failing after the first
    // answer. The repair request is held right before its send (the request's last check, saving first, then the locks),
    // nothing more is sent, no offline song is made in its place, and the window says why in the pause's own words.
    void composeRepairHeldWhileSavingFails() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        std::atomic<int> sends{0};
        installNotAPlan(w, sends);
        readyForClaude(w.models());
        w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        static int owner = 0;  // the test's own check: saving "fails" once the first answer has arrived
        qt::setPaidWorkCheck([&sends]() -> std::optional<std::string> {
            if (sends.load() == 0) return std::nullopt;
            return std::string("saving the song is failing (planted), so paid requests wait until a save succeeds.");
        }, &owner);
        const auto restore = qScopeGuard([] { qt::clearPaidWorkCheck(&owner); });
        const int id = w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
        QVERIFY(id > 0);
        QVERIFY(w.jobs()->waitFor(id, 60000));
        QTest::qWait(100);
        QCOMPARE(sends.load(), 1);  // the repair was not sent
        QVERIFY(!composeShown(w));  // and no song was made in its place
        QCOMPARE(planFallbackNotices(w).size(), std::size_t(0));
        const QString status = w.statusBar()->currentMessage();
        QVERIFY2(status.contains("it was not asked again") && status.contains("saving the song is failing (planted)") &&
                     status.contains("No song was made in its place"),
                 qPrintable(status));
    }
    void claudeFailureAnnounced() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        std::atomic<int> sends{0};
        installFailing(w, ai::makeFailure(ai::FailureKind::Timeout, "mock.timeout", "no reply in time (mock)"), sends);
        readyForClaude(w.models());
        w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        const int id = w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
        QVERIFY(id > 0);
        QVERIFY(w.jobs()->waitFor(id, 60000));
        QVERIFY(composeShown(w));
        QCOMPARE(w.jobs()->state(id), QString("done"));
        QCOMPARE(sends.load(), 1);  // never sent again
        const auto notes = planFallbackNotices(w);
        QCOMPARE(notes.size(), std::size_t(1));
        QVERIFY2(has(notes[0], "mock.timeout") && has(notes[0], "timeout"), notes[0].c_str());
        QVERIFY2(has(notes[0], "made offline") && has(notes[0], "nothing was sent again") && has(notes[0], "1 request(s)"), notes[0].c_str());
        const QString status = w.statusBar()->currentMessage();
        QVERIFY2(status.contains("made offline: the AI plan failed"), qPrintable(status));
        qInfo("mg4051 claude: 1 MOCK request (timeout), 1 notice: %s", notes[0].c_str());
    }

    // T013 (US1 AC2): Claude answers with text that is not a plan; the bounded repair may ask again, then the song is
    // made offline. One notice names the rejected plan with its code, the requests really sent, the offline making and
    // that nothing was sent again after that. The MG-4051 plant (no notice) fails it.
    void claudeNotAPlanAnnounced() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        std::atomic<int> sends{0};
        installNotAPlan(w, sends);
        readyForClaude(w.models());
        w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        const int id = w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
        QVERIFY(id > 0);
        QVERIFY(w.jobs()->waitFor(id, 60000));
        QVERIFY(composeShown(w));
        QCOMPARE(w.jobs()->state(id), QString("done"));
        QVERIFY(sends.load() >= 1);
        const auto notes = planFallbackNotices(w);
        QCOMPARE(notes.size(), std::size_t(1));
        const std::string& n = notes[0];
        const auto at = n.find("plan rejected (");
        QVERIFY2(at != std::string::npos, n.c_str());
        const auto codeEnd = n.find(',', at);
        QVERIFY2(codeEnd != std::string::npos && codeEnd > at + 15, n.c_str());  // a code names the rejection
        const std::string sent = std::to_string(sends.load()) + " request(s)";
        QVERIFY2(has(n, sent.c_str()), n.c_str());  // the count is the number of requests the model received
        QVERIFY2(has(n, "made offline") && has(n, "nothing was sent again"), n.c_str());
        QVERIFY2(w.statusBar()->currentMessage().contains("made offline: the AI plan failed"), qPrintable(w.statusBar()->currentMessage()));
        qInfo("mg4051 claude not-a-plan: %d MOCK request(s), 1 notice: %s", sends.load(), n.c_str());
    }

    void localFailureAnnounced() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        std::atomic<int> sends{0};
        installFailing(w, ai::makeFailure(ai::FailureKind::Overloaded, "mock.overloaded", "overloaded (mock 529)", 529), sends);
        readyForLocal(w.models());
        QVERIFY(w.models()->approvedLlm().has_value());
        const int id = w.composeWithLocalLlm("ambient at 70 bpm in C major, 1 minute", 3);
        QVERIFY(id > 0);
        QVERIFY(w.jobs()->waitFor(id, 60000));
        QVERIFY(composeShown(w));
        QCOMPARE(w.jobs()->state(id), QString("done"));
        QCOMPARE(sends.load(), 1);
        const auto notes = planFallbackNotices(w);
        QCOMPARE(notes.size(), std::size_t(1));
        QVERIFY2(has(notes[0], "overloaded") && has(notes[0], "made offline") && has(notes[0], "nothing was sent again"), notes[0].c_str());
        const QString status = w.statusBar()->currentMessage();
        QVERIFY2(status.contains("made offline: the AI plan failed"), qPrintable(status));
        qInfo("mg4051 local: 1 MOCK request (overloaded), 1 notice: %s", notes[0].c_str());
    }

    // SC-003: a plan the provider made, and a song with no provider configured, post no fallback notice.
    // Reader finding (q-read-saving.md): a request refused on this computer before it was sent (here a MOCK in the
    // adapter's place stands in for the local budget layer: budget.requests, no HTTP status) is not counted as sent,
    // on either route; claudeFailureAnnounced and localFailureAnnounced count the one that was sent.
    void claudeRefusedLocallyNotCounted() { refusedLocallyNotCounted(false); }
    void localRefusedLocallyNotCounted() { refusedLocallyNotCounted(true); }

    void noNoticeOnSuccess() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        for (const auto& [prov, note] : std::vector<std::pair<std::string, std::string>>{
                 {"llm:mock (nondeterministic)", "structured plan from llm:mock after 1 attempt(s)"},
                 {"algorithmic", "no provider configured; algorithmic planner"}}) {
            w.statusBar()->clearMessage();
            const int id = w.startComposeJob("Compose", [prov = prov, note = note](JobContext) -> Result<Composition> {
                gen::ComposeRequest req;
                req.seed = 5;
                auto c = gen::composeSong(req);
                if (!c) return c;
                Composition out = c.value();
                out.metadata["planProvenance"] = prov;
                out.metadata["planNote"] = note;
                return out;
            });
            QVERIFY(id > 0);
            QVERIFY(w.jobs()->waitFor(id, 60000));
            QVERIFY(composeShown(w));
            QCOMPARE(w.jobs()->state(id), QString("done"));
            QVERIFY(!w.statusBar()->currentMessage().contains("made offline"));
        }
        QCOMPARE(planFallbackNotices(w).size(), std::size_t(0));
    }

private:
    void refusedLocallyNotCounted(bool local) {
        QTemporaryDir d;
        MainWindow w(opts(d));
        std::atomic<int> reached{0};
        installFailing(w, ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.requests",
                                          "requests limit 0 (used 0, this attempt up to 1): not approved, nothing was sent"),
                       reached);
        if (local) readyForLocal(w.models());
        else readyForClaude(w.models());
        w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        const int id = local ? w.composeWithLocalLlm("ambient at 70 bpm in C major, 1 minute", 3) : w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
        QVERIFY(id > 0);
        QVERIFY(w.jobs()->waitFor(id, 60000));
        QVERIFY(composeShown(w));
        QCOMPARE(w.jobs()->state(id), QString("done"));
        QCOMPARE(reached.load(), 1);  // the one request, refused before it was sent
        const auto notes = planFallbackNotices(w);
        QCOMPARE(notes.size(), std::size_t(1));
        QVERIFY2(has(notes[0], "budget.requests") || has(notes[0], "requests limit"), notes[0].c_str());
        QVERIFY2(has(notes[0], "0 request(s)") && !has(notes[0], "1 request(s)"), notes[0].c_str());
        qInfo("mg4051 %s refused locally: 1 MOCK refusal, 1 notice: %s", local ? "local" : "claude", notes[0].c_str());
    }
};

MG_QTEST_MAIN(test_mg4051_compose_fallback_announced, TestMg4051ComposeFallbackAnnounced)
#include "test_mg4051_compose_fallback_announced.moc"
