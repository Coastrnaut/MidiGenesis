// MG-4106: the studio's kept Claude API verb route session is current only while the cost cap, prices, output-token limit
// and Claude model it was built from equal the stored ones (and the network settings, MG-4071); an unrelated change keeps
// it. The person's way in the window: a Claude connection whose key store is a double in memory (an invented key built at
// run time) and whose adapter is a scripted MOCK behind the real factory chain (no network); the price or the cap is
// changed in the settings, then the next session previews the new figures, refuses over the cap with 0 provider calls,
// and the old session refuses route.api.retired. Not a real model.
// MG-4106 (reader's gaps of af3cac54eb): a preview prepared in the verb panel, then a change of the cap or a price in the
// Provider Studio, of the model in the Models panel, of the connection (configurationChanged) or of the settings by another
// writer: the person's Send is refused with route.api.retired and the adapter gets 0 calls; the kept session is retired at
// once on the first three.
// MG-2576: a saved model that retires after the preview (the key check read a newer list, or its date passed, also while the
// consent question is open) holds this session too: 0 calls, no call record, and the hold is said.
#include "mg_test_main.h"
#include <QTimer>
#include <QDir>
#include <QDirIterator>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSettings>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

#include "accessible_alerts.h"
#include "ai_answer_box.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_transport.h"
#include "brief_editor.h"
#include "connection_status_indicator.h"
#include "document.h"
#include "mainwindow.h"
#include "panels.h"
#include "provider_studio.h"
#include "simple_compose_page.h"
#include "studio_shell.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/connect_reopen.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/qt/transcript_cipher.h"

using namespace mg;
using namespace mg::gui;
namespace ar = mg::ai::apiroute;

namespace {

class SilentMock : public ai::ModelProvider {  // never sent to here: previews only
public:
    int calls = 0;
    std::string name() const override { return "mock-claude"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        ai::ProviderCapabilities c;
        c.kind = ai::ProviderKind::Claude;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++calls;
        return {};
    }
};

qt::StudioProviderPrefs prefs() {
    qt::StudioProviderPrefs p;
    p.priceModel = "claude-test-model";
    p.inputPerMTok = 10.0;
    p.outputPerMTok = 50.0;
    p.cacheWritePerMTok = 12.5;
    p.cacheReadPerMTok = 1.0;
    p.budgetMaxCost = 5.0;
    return p;
}
qt::ProviderSettings settings() {
    qt::ProviderSettings s;
    s.provider = qt::ProviderChoice::Claude;
    s.claudeModel = "claude-test-model";
    s.limits.maxOutputTokens = 1000;
    return s;
}

// The same options buildVerbApiRoute makes from the stored values.
std::shared_ptr<ar::ApiVerbRoute> build(const std::shared_ptr<SilentMock>& m, const qt::StudioProviderPrefs& p,
                                        const qt::ProviderSettings& s, const QString& folder) {
    ar::Options o;
    o.model = s.claudeModel.toStdString();
    o.keyLabel = "studio";
    o.capMicros = static_cast<std::int64_t>(p.budgetMaxCost * 1e6);
    o.maxOutputTokens = s.limits.maxOutputTokens;
    o.prices = qt::priceTableFor(p);
    o.folder = std::filesystem::path(folder.toStdWString());
    auto r = ar::ApiVerbRoute::create(m, std::move(o));
    return r.ok() ? r.value() : nullptr;
}

class MemoryStore : public qt::CredentialStore {  // the key store double: memory only
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& v) override {
        items[t] = v;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

class CountingClaude : public ai::ModelProvider {  // scripted MOCK adapter behind the real chain
public:
    std::string name() const override { return "scripted-claude-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        {
            std::lock_guard<std::mutex> l(m_);
            ++calls_;
        }
        for (int i = 0; i < 2000 && hold && !stopped; ++i) QThread::msleep(10);
        ai::StructuredResponse out;
        out.isMock = true;
        if (stopped) {
            out.failure = ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled");
            return out;
        }
        out.ok = true;
        out.model = r.model;
        out.text = "CHART (mock)";
        out.stopReason = ai::StopReason::EndTurn;
        out.usage.reported = true;
        out.usage.inputTokens = 100;
        out.usage.outputTokens = 100;
        return out;
    }
    int calls() const {
        std::lock_guard<std::mutex> l(m_);
        return calls_;
    }
    void cancel() override {
        ++cancels;
        stopped = true;
    }
    void resetCancel() override { stopped = false; }
    std::atomic<bool> hold{false}, stopped{false};  // hold: the answer waits until it is let go, or stopped
    std::atomic<int> cancels{0};

private:
    mutable std::mutex m_;
    int calls_ = 0;
};
class Forwarder : public ai::ModelProvider {
public:
    explicit Forwarder(std::shared_ptr<ai::ModelProvider> p) : p_(std::move(p)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return p_->send(r); }
    void cancel() override { p_->cancel(); }
    void resetCancel() override { p_->resetCancel(); }

private:
    std::shared_ptr<ai::ModelProvider> p_;
};

void storePrefs(const QString& ini, const qt::StudioProviderPrefs& p) {
    QSettings s(ini, QSettings::IniFormat);
    qt::saveStudioProviderPrefs(s, p);
    s.sync();
}

const std::string kProject = "project-limits";
const std::string kText = "Create a funk song at 100 BPM.";

// MG-4106: the studio window with a Claude connection (invented key built at run time in a memory store, the counting MOCK
// adapter behind the real chain, consent granted for the session) and a verb panel on a song in memory.
struct Studio {
    QTemporaryDir d;
    std::shared_ptr<CountingClaude> adapter = std::make_shared<CountingClaude>();
    std::unique_ptr<MainWindow> w;
    StudioAiConnection* conn = nullptr;
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::unique_ptr<AiVerbPanel> panel;
    std::shared_ptr<ar::ApiVerbRoute> session;  // the session the panel's preview was prepared on

    QString ini() const { return d.filePath("settings.ini"); }
    bool open(bool withSong = true) {
        {
            QSettings s(ini(), QSettings::IniFormat);
            qt::saveProviderSettings(s, settings());
            qt::NetworkSettings n;
            n.mode = qt::NetworkMode::ApprovedRemote;
            n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
            qt::saveNetworkSettings(s, n);
            s.sync();
        }
        storePrefs(ini(), prefs());
        auto keys = std::make_shared<MemoryStore>();
        keys->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] =
            QStringLiteral("sk-ant-api03-") + QStringLiteral("invented").repeated(5);  // built at run time, never real
        MainWindow::Options o;
        o.settingsFile = ini();
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = keys;
        o.shell = QStringLiteral("studio2");
        if (withSong) o.workspaceDir = d.filePath("preview.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        conn = findStudioAiConnection(w.get());
        if (!conn || !w->providerStudio() || !w->models()) return false;
        auto a = adapter;
        w->providerFactory().setAdapterBuilder(
            [a](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forwarder>(a); });
        w->consentStore().grant(qt::consentRequestFor(conn->providerSettings()), qt::ConsentScope::Session);
        conn->setVerbApiConsentRunner([](const ar::Preview&, const QString&) { return true; });
        svc.emplace(ws::WorkspaceService::create(store, "limits-preview").take());
        return true;
    }
    // The person's click and the verb panel's preview: the session is built, the panel prepares a Create on it.
    bool prepare() {
        if (!conn->buildVerbApiRoute().isEmpty()) return false;
        session = conn->verbApiRoute();
        auto t = currentVerbTransport();
        if (!session || !t || !t->label().startsWith(QStringLiteral("Claude API"))) return false;
        panel = std::make_unique<AiVerbPanel>(*svc, "main");
        panel->setTransport(t);
        panel->setVerb(ai::verbs::Verb::Create);
        panel->setSentence("a funk song at 100 BPM");
        return panel->prepare();
    }
    // The person presses Send on that preview; true when it was refused as an old session and nothing reached the adapter.
    bool sendRefusedAsRetired(const int callsBefore) {
        if (!panel->confirmSend()) return false;
        if (!QTest::qWaitFor([this] { return !panel->busy(); }, 10000)) return false;
        return adapter->calls() == callsBefore && panel->statusText().contains(QStringLiteral("route.api.retired"));
    }
};

// MG-4260 FR-020: what one song's record holds.
struct Kept {
    int rows = 0, transcripts = 0;
};
Kept keptIn(ws::WorkspaceStore& store) {
    const auto rows = ws::ProviderAuditLog(store).entries(100);
    const auto transcripts = ws::TranscriptVault(store).list();
    return {rows.ok() ? int(rows.value().size()) : -1, transcripts.ok() ? int(transcripts.value().size()) : -1};
}
class PlainCipher : public ws::TranscriptCipher {  // NOT encryption: lets the planted writer work on every platform
public:
    std::string scheme() const override { return "test-only-v1"; }
    Result<std::string> protect(std::string_view t) override { return std::string(t.rbegin(), t.rend()); }
    Result<std::string> unprotect(std::string_view t) override { return std::string(t.rbegin(), t.rend()); }
};
// The planted fault: a second writer beside the chain, as the panel itself was before MG-4207 came.
class SecondWriter : public VerbTransport {
public:
    SecondWriter(std::shared_ptr<VerbTransport> inner, StudioDocument::WorkerStoreFactory open) : inner_(std::move(inner)), open_(std::move(open)) {}
    QString label() const override { return inner_->label(); }
    bool isMock() const override { return inner_->isMock(); }
    void cancel() override { inner_->cancel(); }
    void recordOutcome(const ai::verbs::VerbOutcome& o) override { inner_->recordOutcome(o); }
    void setProject(const std::string& id, const QString& dir) override { inner_->setProject(id, dir); }
    VerbSendResult send(const ai::verbs::VerbRequest& request) override {
        VerbSendResult r = inner_->send(request);
        auto store = open_();
        if (!store.ok()) return r;
        ws::ProviderAuditLog log(*store.value());
        const auto rows = log.entries(100);
        if (!rows.ok() || rows.value().empty()) return r;
        ws::ProviderAuditRecord again = rows.value().front();
        again.seq = 0;
        again.attempt.reset();
        PlainCipher cipher;
        const auto seq = log.append(again);
        if (seq.ok()) (void)ws::keepExchangeTranscript(*store.value(), seq.value(), {request.text, r.reply}, cipher);
        return r;
    }

private:
    std::shared_ptr<VerbTransport> inner_;
    StudioDocument::WorkerStoreFactory open_;
};

}  // namespace

class TestVerbApiRouteFollowsLimits : public QObject {
    Q_OBJECT
private slots:
    void eachLimitMakesTheSessionOld();
    void unrelatedChangeKeepsIt();
    void networkStillCounts();
    void priceShowsInNextPreview();
    void windowPriceAndCapFollow();
    void limitIsNotedAndGoes();
    void windowOfflineRetiresSession();  // MG-4071 FR-005
    void closingTheWindowAfterAPreview();
    void windowStudioCapOrPriceRetiresPreview();
    void windowModelOrConnectionRetiresPreview();
    void windowOtherWriterRefusedAtSend();
    void oneAnswerGivesOneRowAndOneTranscript();  // MG-4260 FR-020
    void newSongWindowNamesTheSongThatKeepsACopy();  // MG-4260 FR-021
    void openSongPanelSaysTheCopyBeforeSending();    // MG-4260 FR-021
    void changedSettingsLeaveTheRunningRequest_data();  // MG-4260 FR-032
    void changedSettingsLeaveTheRunningRequest();
    void newSongWithoutAPlaceForTheAnswer();     // ruling 488
    void searchForClaudeCodeSendsNothingToTheApi();
    void briefPartNamesTheSettingThatStopped();  // MG-4260 FR-032, reader HH 1
    void cancelledApiRequestSaysItWent();      // MG-4865
    void windowNetworkChangeRetiresPreview();  // MG-4105 FR-001: another network mode (not Offline) in the Models panel
    void retiredModelIsHeldAtEverySend_data();  // MG-2576 FR-001, FR-003, FR-009
    void retiredModelIsHeldAtEverySend();
    void windowUnrelatedChangeKeepsPreview();  // MG-4106 FR-004
};

// US1, SC-001: the cap, each price, the output limit and the model (4 kinds, 8 values).
void TestVerbApiRouteFollowsLimits::eachLimitMakesTheSessionOld() {
    const QString net = QStringLiteral("net-a");
    const QString built = verbApiLimitsKey(prefs(), settings());
    QVERIFY(verbApiSessionCurrent(net, built, net, verbApiLimitsKey(prefs(), settings())));
    struct Change {
        const char* what;
        std::function<void(qt::StudioProviderPrefs&, qt::ProviderSettings&)> apply;
    };
    const std::vector<Change> changes = {
        {"cap lowered", [](auto& p, auto&) { p.budgetMaxCost = 0.000001; }},
        {"input price", [](auto& p, auto&) { p.inputPerMTok = 11.0; }},
        {"output price", [](auto& p, auto&) { p.outputPerMTok = 75.0; }},
        {"cache write price", [](auto& p, auto&) { p.cacheWritePerMTok.reset(); }},
        {"cache read price", [](auto& p, auto&) { p.cacheReadPerMTok = 2.0; }},
        {"price model", [](auto& p, auto&) { p.priceModel = "claude-other"; }},
        {"output limit", [](auto&, auto& s) { s.limits.maxOutputTokens = 2000; }},
        {"model", [](auto&, auto& s) { s.claudeModel = "claude-other"; }},
    };
    for (const auto& c : changes) {
        auto p = prefs();
        auto s = settings();
        c.apply(p, s);
        QVERIFY2(!verbApiSessionCurrent(net, built, net, verbApiLimitsKey(p, s)), c.what);
    }
}

// US1 scenario 2, SC-002: streaming and the request timeout are not what the session is built from. The number of requests is not in
// this key; the window adds it (MG-4735 FR-001), see windowStudioCapOrPriceRetiresPreview.
void TestVerbApiRouteFollowsLimits::unrelatedChangeKeepsIt() {
    const QString built = verbApiLimitsKey(prefs(), settings());
    auto s = settings();
    s.streaming = !s.streaming;
    s.limits.timeoutSeconds = 120;
    auto p = prefs();
    p.budgetMaxRequests = 7;
    QVERIFY(verbApiSessionCurrent("n", built, "n", verbApiLimitsKey(p, s)));
}

// MG-4071 still holds: equal limits, other network settings, not current.
void TestVerbApiRouteFollowsLimits::networkStillCounts() {
    const QString k = verbApiLimitsKey(prefs(), settings());
    QVERIFY(!verbApiSessionCurrent("net-a", k, "net-b", k));
}

// US2 scenario 1, AC-2: the session rebuilt after the output price changed previews the new price.
void TestVerbApiRouteFollowsLimits::priceShowsInNextPreview() {
    QTemporaryDir d;
    auto m = std::make_shared<SilentMock>();
    auto before = build(m, prefs(), settings(), d.filePath("a"));
    QVERIFY(before);
    auto changed = prefs();
    changed.outputPerMTok = 75.0;
    QVERIFY(!verbApiSessionCurrent("n", verbApiLimitsKey(prefs(), settings()), "n", verbApiLimitsKey(changed, settings())));
    auto after = build(m, changed, settings(), d.filePath("b"));
    QVERIFY(after);
    const auto a = before->preview("Create a funk song.");
    const auto b = after->preview("Create a funk song.");
    QVERIFY(a.ok() && b.ok());
    QVERIFY2(b.value().worstMicros > a.value().worstMicros, "the new output price is in the new preview");
    QCOMPARE(m->calls, 0);
}

// AC-1, AC-2 on the person's way: the window's Claude connection, the settings changed between two clicks.
void TestVerbApiRouteFollowsLimits::windowPriceAndCapFollow() {
    QTemporaryDir d;
    const QString ini = d.filePath("settings.ini");
    {
        QSettings s(ini, QSettings::IniFormat);
        qt::saveProviderSettings(s, settings());
        qt::NetworkSettings n;
        n.mode = qt::NetworkMode::ApprovedRemote;
        n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
        qt::saveNetworkSettings(s, n);
        s.sync();
    }
    storePrefs(ini, prefs());
    auto store = std::make_shared<MemoryStore>();
    store->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] =
        QStringLiteral("sk-ant-api03-") + QStringLiteral("invented").repeated(5);  // built at run time, never real
    MainWindow::Options o;
    o.settingsFile = ini;
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = store;
    o.shell = QStringLiteral("studio2");  // the studio shell installs the AI connection
    o.workspaceDir = d.filePath("limits.mgworkspace");
    MainWindow w(o);
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    auto adapter = std::make_shared<CountingClaude>();
    w.providerFactory().setAdapterBuilder(
        [adapter](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forwarder>(adapter); });
    w.consentStore().grant(qt::consentRequestFor(conn->providerSettings()), qt::ConsentScope::Session);

    QVERIFY2(conn->buildVerbApiRoute().isEmpty(), qPrintable(conn->verbApiUnavailable()));
    const auto old = conn->verbApiRoute();
    QVERIFY(old);
    const auto before = old->preview(kText);
    QVERIFY(before.ok());
    QCOMPARE(before.value().capMicros, std::int64_t{5'000'000});

    // The output price changes: the kept session is not handed out; the next click previews the new price.
    auto pricier = prefs();
    pricier.outputPerMTok = 75.0;
    storePrefs(ini, pricier);
    QVERIFY(!conn->verbApiRoute());
    QVERIFY2(conn->buildVerbApiRoute().isEmpty(), qPrintable(conn->verbApiUnavailable()));
    const auto next = conn->verbApiRoute();
    QVERIFY(next && next != old);
    const auto after = next->preview(kText);
    QVERIFY(after.ok() && after.value().worstMicros > before.value().worstMicros);
    // A preview made before still holds the old session: its send is refused, nothing sent.
    const ar::SendOutcome stale = old->send(kProject, kText, mg::ai::SongContent::noSong());
    QCOMPARE(QString::fromStdString(stale.failureCode), QString("route.api.retired"));
    QVERIFY(!stale.providerCalled);

    // The cap is lowered below the next request's worst case (1000 output tokens at 75/MTok > 0.01): refused, 0 calls.
    auto capped = pricier;
    capped.budgetMaxCost = 0.01;
    storePrefs(ini, capped);
    QVERIFY2(conn->buildVerbApiRoute().isEmpty(), qPrintable(conn->verbApiUnavailable()));
    const auto low = conn->verbApiRoute();
    QVERIFY(low && low != next);
    QCOMPARE(low->preview(kText).value().capMicros, std::int64_t{10'000});
    QVERIFY(low->grantConsent(kProject).ok());
    const ar::SendOutcome refused = low->send(kProject, kText, mg::ai::SongContent::noSong());
    QVERIFY2(!refused.ok && refused.failureCode.rfind("journal.over", 0) == 0, refused.failureCode.c_str());
    QVERIFY(!refused.providerCalled);
    QCOMPARE(adapter->calls(), 0);
}

// MG-4866: a send of the AI panel that the cost limit stops. The panel says it; the status bar notes it beside the state of the
// connected AI, which here is another one, announces nothing, and drops the note when it no longer holds.
void TestVerbApiRouteFollowsLimits::limitIsNotedAndGoes() {
    QTemporaryDir d;
    const QString ini = d.filePath("settings.ini");
    {
        QSettings s(ini, QSettings::IniFormat);
        qt::saveProviderSettings(s, settings());
        qt::NetworkSettings n;
        n.mode = qt::NetworkMode::ApprovedRemote;
        n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
        qt::saveNetworkSettings(s, n);
        s.sync();
    }
    auto small = prefs();
    small.budgetMaxCost = 0.01;
    storePrefs(ini, small);
    auto store = std::make_shared<MemoryStore>();
    store->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] =
        QStringLiteral("sk-ant-api03-") + QStringLiteral("invented").repeated(5);  // built at run time, never real
    MainWindow::Options o;
    o.settingsFile = ini;
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = store;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("noted.mgworkspace");
    MainWindow w(o);
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    auto adapter = std::make_shared<CountingClaude>();
    w.providerFactory().setAdapterBuilder(
        [adapter](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forwarder>(adapter); });
    w.consentStore().grant(qt::consentRequestFor(conn->providerSettings()), qt::ConsentScope::Session);
    QVERIFY2(conn->buildVerbApiRoute().isEmpty(), qPrintable(conn->verbApiUnavailable()));
    ws::WorkspaceService* song = w.document()->workspaceService();
    QVERIFY(song);
    QVERIFY(conn->verbApiRoute()->grantConsent(song->info().id.str()).ok());

    auto* status = w.findChild<ConnectionStatusIndicator*>();
    QVERIFY(status);
    status->onConnectRequested(int(ai::ProviderKind::LocalCompatible), QStringLiteral("LM Studio"), QStringLiteral("local-model"));
    status->onConnected(QStringLiteral("local-model"));
    const QString local = status->text(), note = QStringLiteral("; AI panel: cost limit reached");
    QVERIFY2(local.startsWith(QStringLiteral("AI: connected, LM Studio")) && !local.contains(note), qPrintable(local));
    const auto alertsBefore = w.alertCenter()->history().size();

    AiVerbPanel panel(*song, "main");
    panel.setTransport(currentVerbTransport());
    panel.setVerb(ai::verbs::Verb::Create);
    panel.setSentence(QStringLiteral("an industrial metal song at 140 BPM with a half-time bridge"));
    QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
    QVERIFY(panel.confirmSend());
    QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
    QVERIFY2(panel.statusText().startsWith(QStringLiteral("Nothing was sent (journal.over_pot): your cost limit has no room")), qPrintable(panel.statusText()));
    QCOMPARE(adapter->calls(), 0);
    QTRY_COMPARE(status->text(), local + note);
    QCOMPARE(status->toolTip(), local + note);
    QCOMPARE(status->accessibleDescription(), local + note);
    QCOMPARE(int(status->status().provider), int(ai::ProviderKind::LocalCompatible));
    QCOMPARE(w.alertCenter()->history().size(), alertsBefore);

    // A refusal of the session that is dropped before its message arrives says nothing about the new session.
    ai::verbs::VerbRequest late;
    late.text = kText;
    late.content = mg::ai::SongContent::noSong();
    auto before = currentVerbTransport();
    QVERIFY(before);
    before->setProject(song->info().id.str(), {});
    const auto lateResult = before->send(late);
    QVERIFY2(lateResult.failureCode == "journal.over_pot", lateResult.failureCode.c_str());
    auto other = small;
    other.budgetMaxCost = 0.011;
    storePrefs(ini, other);
    QVERIFY(!conn->verbApiRoute());
    QVERIFY2(conn->buildVerbApiRoute().isEmpty(), qPrintable(conn->verbApiUnavailable()));
    QCoreApplication::processEvents();
    QCOMPARE(status->text(), local);

    status->setPanelLimitReached(true);
    auto more = small;  // a higher limit: the note says nothing about the next request
    more.budgetMaxCost = 5.0;
    storePrefs(ini, more);
    conn->verbApiLimitsChanged();  // as the window that stores the limit does
    QVERIFY(!conn->verbApiRoute());
    QCOMPARE(status->text(), local);

    status->setPanelLimitReached(true);  // and a request that has room takes it away as well
    QVERIFY2(conn->buildVerbApiRoute().isEmpty(), qPrintable(conn->verbApiUnavailable()));
    QVERIFY(conn->verbApiRoute()->grantConsent(song->info().id.str()).ok());
    panel.setTransport(currentVerbTransport());
    QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
    QVERIFY(panel.confirmSend());
    QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
    QCOMPARE(adapter->calls(), 1);
    QTRY_VERIFY2(!status->text().contains(note), qPrintable(status->text()));
}

// MG-4071 FR-005: the Claude API verb route session built online is not handed out once Offline is chosen in the Models
// panel; a preview made before cannot send through it; the next click online builds a new session. The adapter is the
// counting MOCK (never a real model); the key is invented at run time in a memory store.
void TestVerbApiRouteFollowsLimits::windowOfflineRetiresSession() {
    QTemporaryDir d;
    const QString ini = d.filePath("settings.ini");
    {
        QSettings s(ini, QSettings::IniFormat);
        qt::saveProviderSettings(s, settings());
        qt::NetworkSettings n;
        n.mode = qt::NetworkMode::ApprovedRemote;
        n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
        qt::saveNetworkSettings(s, n);
        s.sync();
    }
    storePrefs(ini, prefs());
    auto store = std::make_shared<MemoryStore>();
    store->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] =
        QStringLiteral("sk-ant-api03-") + QStringLiteral("invented").repeated(5);  // built at run time, never real
    MainWindow::Options o;
    o.settingsFile = ini;
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = store;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("offline.mgworkspace");
    MainWindow w(o);
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn && w.models());
    auto adapter = std::make_shared<CountingClaude>();
    w.providerFactory().setAdapterBuilder(
        [adapter](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forwarder>(adapter); });
    w.consentStore().grant(qt::consentRequestFor(conn->providerSettings()), qt::ConsentScope::Session);

    QVERIFY2(conn->buildVerbApiRoute().isEmpty(), qPrintable(conn->verbApiUnavailable()));
    const auto old = conn->verbApiRoute();
    QVERIFY(old);
    QVERIFY(old->preview(kText).ok());  // the preview the person reads while online
    QVERIFY(old->grantConsent(kProject).ok());

    w.models()->setNetworkMode(qt::NetworkMode::Offline);
    QVERIFY2(!conn->verbApiRoute(), "the session built online was handed out after Offline was chosen");
    const ar::SendOutcome stale = old->send(kProject, kText, mg::ai::SongContent::noSong());
    QCOMPARE(QString::fromStdString(stale.failureCode), QString("route.api.retired"));
    QVERIFY(!stale.providerCalled);
    // A click while offline builds nothing or a new session, never the old one. A send on a new session is refused by the
    // Claude adapter's own offline policy at its transport; this test replaces that adapter with a counting stand-in, so it
    // does not send here (the transport refusal is checked in the Qt network-policy tests).
    if (conn->buildVerbApiRoute().isEmpty()) {
        const auto off = conn->verbApiRoute();
        QVERIFY(off && off != old);
    }
    QCOMPARE(adapter->calls(), 0);

    // Online again: the next click builds a new session.
    w.models()->setNetworkMode(qt::NetworkMode::ApprovedRemote);
    QVERIFY2(conn->buildVerbApiRoute().isEmpty(), qPrintable(conn->verbApiUnavailable()));
    const auto next = conn->verbApiRoute();
    QVERIFY(next && next != old);
    QVERIFY(next->preview(kText).ok());
    QCOMPARE(adapter->calls(), 0);
}

// MG-4260 FR-020: one answer of the AI panel over the Claude API gives one row and one transcript in the open song, in a studio
// window with the real chain (its adapter is a MOCK). With transcripts off: one row, no transcript. Planted fault: a second
// writer beside the chain; the same count finds it.
void TestVerbApiRouteFollowsLimits::oneAnswerGivesOneRowAndOneTranscript() {
    const auto cipher = qt::makePlatformTranscriptCipher();
    const bool encrypts = cipher && cipher->scheme() != "unavailable";
    Studio st;
    QVERIFY(st.open());
    ws::WorkspaceService* song = st.w->document()->workspaceService();
    const auto open = st.w->document()->workerStoreFactory();
    QVERIFY(song && open);
    QVERIFY2(st.conn->buildVerbApiRoute().isEmpty(), qPrintable(st.conn->verbApiUnavailable()));
    const auto transport = currentVerbTransport();
    QVERIFY(transport);

    AiVerbPanel panel(*song, "main");
    panel.answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    panel.setVerb(ai::verbs::Verb::Create);
    panel.setSentence("a funk song at 100 BPM");
    const auto sendOnce = [&](std::shared_ptr<VerbTransport> t) {  // what one send added to the song's record
        const Kept before = keptIn(song->store());
        const int calls = st.adapter->calls();
        panel.setTransport(std::move(t));
        if (!panel.prepare() || !panel.confirmSend() || !QTest::qWaitFor([&] { return !panel.busy(); }, 20000)) return Kept{-1, -1};
        if (st.adapter->calls() != calls + 1) return Kept{-2, -2};
        const Kept after = keptIn(song->store());
        return Kept{after.rows - before.rows, after.transcripts - before.transcripts};
    };
    const Kept off = sendOnce(transport);
    QVERIFY2(off.rows == 1 && off.transcripts == 0, qPrintable(QStringLiteral("%1 rows, %2 transcripts: %3").arg(off.rows).arg(off.transcripts).arg(panel.statusText())));
    QVERIFY(!panel.answerBox()->whereText().contains("encrypted"));

    QVERIFY(ws::TranscriptVault(song->store()).configure(true, 30).ok());
    const Kept on = sendOnce(transport);
    QVERIFY2(on.rows == 1 && on.transcripts == (encrypts ? 1 : 0), qPrintable(QStringLiteral("%1 rows, %2 transcripts").arg(on.rows).arg(on.transcripts)));
    QVERIFY2(panel.answerBox()->whereText().contains(encrypts ? "An encrypted copy is in this song's transcripts." : "No encrypted copy was kept."),
             qPrintable(panel.answerBox()->whereText()));

    const Kept twice = sendOnce(std::make_shared<SecondWriter>(transport, open));
    QCOMPARE(twice.rows, 2);
    QCOMPARE(twice.transcripts, encrypts ? 2 : 1);
}

// MG-4260 FR-021: the new-song window works on a song in memory, but the studio keeps its calls in the record of the open
// song. With transcripts on there, the preview names that song before anything is sent; otherwise it says nothing. A song
// opened, or transcripts switched on, after the preview: Send sends nothing until the line is up to date.
void TestVerbApiRouteFollowsLimits::newSongWindowNamesTheSongThatKeepsACopy() {
    const auto cipher = qt::makePlatformTranscriptCipher();
    const bool encrypts = cipher && cipher->scheme() != "unavailable";
    Studio st;
    QVERIFY(st.open(false));
    StudioDocument* doc = st.w->document();
    QVERIFY(!doc->workspaceService());
    AiNewSongWindow window(doc, [folder = st.d.filePath("songs")] { return folder; });
    AiVerbPanel* panel = window.panel();
    panel->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    auto* line = panel->findChild<QLabel*>(QStringLiteral("aiVerbCopyNotice"));
    auto* briefLine = panel->findChild<QLabel*>(QStringLiteral("proofECopyNotice"));
    QVERIFY(line && briefLine);
    const auto prepare = [&] {
        window.prepareCreate(QStringLiteral("a funk song at 100 BPM"));
        return !panel->outboundText().isEmpty();
    };
    const auto idle = [&] { return QTest::qWaitFor([&] { return !panel->busy(); }, 20000); };

    // No song is open: nothing is kept anywhere, nothing is said.
    QVERIFY2(prepare(), qPrintable(panel->statusText()));
    QVERIFY2(line->isHidden() && line->text().isEmpty(), qPrintable(line->text()));

    // A song with transcripts is opened after that preview: Send refuses the old session, 0 calls.
    const QString title = QStringLiteral("Harbour Lights Test");
    QVERIFY(QDir().mkpath(st.d.filePath("open.mgworkspace")));
    QVERIFY(doc->attachWorkspace(st.d.filePath("open.mgworkspace"), title).ok());
    ws::WorkspaceService* song = doc->workspaceService();
    QVERIFY(song);
    QVERIFY(ws::TranscriptVault(song->store()).configure(true, 30).ok());
    QVERIFY(panel->confirmSend());
    QVERIFY(idle());
    QCOMPARE(st.adapter->calls(), 0);
    QVERIFY2(panel->statusText().contains(QStringLiteral("route.api.retired")), qPrintable(panel->statusText()));

    // Transcripts on: the song is named before the send.
    const QString expected = encrypts ? QStringLiteral("Transcripts are on for the open song \"%1\": an encrypted copy of what you send and of "
                                                       "the answer will be kept in that song.").arg(title)
                                      : QString();
    QVERIFY2(prepare(), qPrintable(panel->statusText()));
    QCOMPARE(line->text(), expected);
    QCOMPARE(line->isHidden(), !encrypts);
    QCOMPARE(st.adapter->calls(), 0);
    // The same window's brief part has its own Send.
    panel->proofE()->setSentence(QStringLiteral("a funk song at 100 BPM"));
    QVERIFY2(panel->proofE()->prepareAiBrief(), qPrintable(panel->proofE()->statusText()));
    QCOMPARE(briefLine->text(), expected);

    // What the line says is what happens: one row and one transcript in that song.
    const Kept before = keptIn(song->store());
    QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
    QVERIFY(idle());
    QCOMPARE(st.adapter->calls(), 1);
    const Kept after = keptIn(song->store());
    QCOMPARE(after.rows - before.rows, 1);
    QCOMPARE(after.transcripts - before.transcripts, encrypts ? 1 : 0);
    QVERIFY2(panel->answerBox()->whereText().contains(title), qPrintable(panel->answerBox()->whereText()));

    // Transcripts off: nothing is said.
    QVERIFY(ws::TranscriptVault(song->store()).configure(false, 30).ok());
    QVERIFY2(prepare(), qPrintable(panel->statusText()));
    QVERIFY2(line->isHidden() && line->text().isEmpty(), qPrintable(line->text()));

    // Switched on after the preview: the first Send only shows the line, the second one sends.
    QVERIFY(ws::TranscriptVault(song->store()).configure(true, 30).ok());
    if (encrypts) {
        QVERIFY(!panel->confirmSend());
        QCOMPARE(st.adapter->calls(), 1);
        QCOMPARE(line->text(), expected);
    }
    QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
    QVERIFY(idle());
    QCOMPARE(st.adapter->calls(), 2);
}

// The AI verbs panel of the open song, as the studio itself makes it, and its brief part. Planted fault: the line without a
// song set by the window stays empty.
void TestVerbApiRouteFollowsLimits::openSongPanelSaysTheCopyBeforeSending() {
    const auto cipher = qt::makePlatformTranscriptCipher();
    const bool encrypts = cipher && cipher->scheme() != "unavailable";
    Studio st;
    QVERIFY(st.open());
    ws::WorkspaceService* song = st.w->document()->workspaceService();
    QVERIFY(song && ws::TranscriptVault(song->store()).configure(true, 30).ok());
    QVERIFY(st.conn->buildVerbApiRoute().isEmpty());
    auto* page = st.w->studioShell()->composePage();
    page->promptEdit()->setPlainText(QStringLiteral("a funk song at 100 BPM"));
    QVERIFY(page->create());
    auto* panel = st.w->findChild<AiVerbPanel*>();
    QVERIFY(panel);
    panel->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    QVERIFY2(!panel->outboundText().isEmpty(), qPrintable(panel->statusText()));
    auto* line = panel->findChild<QLabel*>(QStringLiteral("aiVerbCopyNotice"));
    auto* briefLine = panel->findChild<QLabel*>(QStringLiteral("proofECopyNotice"));
    QVERIFY(line && briefLine);
    const QString title = QString::fromStdString(song->info().title.empty() ? song->info().id.str() : song->info().title);
    const QString expected = encrypts ? QStringLiteral("Transcripts are on for the open song \"%1\": an encrypted copy of what you send and of "
                                                       "the answer will be kept in that song.").arg(title)
                                      : QString();
    QCOMPARE(st.adapter->calls(), 0);
    QCOMPARE(line->text(), expected);
    QCOMPARE(line->isHidden(), !encrypts);
    panel->proofE()->setSentence(QStringLiteral("a funk song at 100 BPM"));
    QVERIFY2(panel->proofE()->prepareAiBrief(), qPrintable(panel->proofE()->statusText()));
    QCOMPARE(briefLine->text(), expected);

    // What the line says is what happens.
    const Kept before = keptIn(song->store());
    QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
    QVERIFY(QTest::qWaitFor([&] { return !panel->busy(); }, 20000));
    QCOMPARE(st.adapter->calls(), 1);
    const Kept after = keptIn(song->store());
    QCOMPARE(after.rows - before.rows, 1);
    QCOMPARE(after.transcripts - before.transcripts, encrypts ? 1 : 0);

    // Transcripts off: nothing is said. Switched on after the preview: the first Send only shows the line.
    QVERIFY(ws::TranscriptVault(song->store()).configure(false, 30).ok());
    QVERIFY2(panel->prepare(), qPrintable(panel->statusText()));
    QVERIFY2(line->isHidden() && line->text().isEmpty(), qPrintable(line->text()));
    QVERIFY(ws::TranscriptVault(song->store()).configure(true, 30).ok());
    if (encrypts) {
        QVERIFY(!panel->confirmSend());
        QCOMPARE(st.adapter->calls(), 1);
        QCOMPARE(line->text(), expected);
    }
}

// The studio is closed after an API request was prepared in the AI verbs panel. The panel and the connection hold the provider
// chain, whose consent gate leaves the consent store when it is destroyed: the store must still be there. Planted fault: the
// window frees the store before its panels (heap corruption when the program closes).
void TestVerbApiRouteFollowsLimits::closingTheWindowAfterAPreview() {
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.conn->buildVerbApiRoute().isEmpty());
    auto* page = st.w->studioShell()->composePage();
    page->promptEdit()->setPlainText(QStringLiteral("a funk song at 100 BPM"));
    QVERIFY(page->create());  // opens the panel with the request prepared
    auto* panel = st.w->findChild<AiVerbPanel*>();
    QVERIFY(panel);
    QVERIFY2(!panel->outboundText().isEmpty(), qPrintable(panel->statusText()));
    auto token = std::make_shared<int>(0);  // lives as long as the store
    const std::weak_ptr<int> store = token;
    st.w->consentStore().addRevocationListener([token](const QString&) {});
    token.reset();
    bool forPanel = false, forConnection = false;
    connect(panel, &QObject::destroyed, this, [&] { forPanel = !store.expired(); });
    connect(st.conn, &QObject::destroyed, this, [&] { forConnection = !store.expired(); });
    st.w->close();
    st.w.reset();
    QVERIFY2(forPanel, "the consent store was gone before the AI verbs panel");
    QVERIFY2(forConnection, "the consent store was gone before the AI connection");
    QVERIFY(store.expired());
    QCOMPARE(st.adapter->calls(), 0);
}

// MG-4106 gap 1: the cap lowered (still above this request's worst case), then the output price raised, then another number of
// requests (MG-4735 FR-001) in the Provider Studio after the panel's preview: the kept session is retired at once and Send is
// refused, 0 adapter calls.
void TestVerbApiRouteFollowsLimits::windowStudioCapOrPriceRetiresPreview() {
    Studio st;
    QVERIFY(st.open());
    const auto p = prefs();
    QVERIFY(st.prepare());
    QCOMPARE(st.adapter->calls(), 0);
    QVERIFY(st.w->providerStudio()->setBudget(p.budgetMaxRequests, p.budgetMaxTotalTokens, 4.0));
    QVERIFY2(st.session->retired(), "the session was kept after the cap was lowered in the Provider Studio");
    QVERIFY2(st.sendRefusedAsRetired(0), qPrintable(st.panel->statusText()));

    QVERIFY(st.prepare());
    QVERIFY(st.w->providerStudio()->setPrices(p.priceModel, QStringLiteral("10"), QStringLiteral("75"), p.currency));
    QVERIFY2(st.session->retired(), "the session was kept after the output price was raised in the Provider Studio");
    QVERIFY2(st.sendRefusedAsRetired(0), qPrintable(st.panel->statusText()));

    QVERIFY(st.prepare());
    QVERIFY(st.w->providerStudio()->setBudget(p.budgetMaxRequests + 7, p.budgetMaxTotalTokens, 4.0));  // the cap stays as set above
    QVERIFY2(st.session->retired(), "the session was kept after the number of requests was changed in the Provider Studio");
    QVERIFY2(st.sendRefusedAsRetired(0), qPrintable(st.panel->statusText()));
}

// MG-4106 gap 2: the model chosen in the Models panel, and a configuration change (what the connect dialog, the local offer
// and the AI settings page signal), after the panel's preview: the session is retired at once, Send refused, 0 calls.
void TestVerbApiRouteFollowsLimits::windowModelOrConnectionRetiresPreview() {
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.prepare());
    st.conn->configurationChanged();
    QVERIFY2(st.session->retired(), "configurationChanged() dropped the session without retiring it");
    QVERIFY2(st.sendRefusedAsRetired(0), qPrintable(st.panel->statusText()));

    QVERIFY(st.prepare());
    QVERIFY(st.w->models()->setProviderModel(QStringLiteral("claude-test-model-2")));
    QVERIFY2(st.session->retired(), "the session was kept after another model was chosen in the Models panel");
    QVERIFY2(st.sendRefusedAsRetired(0), qPrintable(st.panel->statusText()));
}

// MG-4106: the cap written by another writer (another window, no signal here) after the preview: Send itself finds the
// session old, retires it and refuses, 0 calls.
void TestVerbApiRouteFollowsLimits::windowOtherWriterRefusedAtSend() {
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.prepare());
    auto lower = prefs();
    lower.budgetMaxCost = 4.0;
    storePrefs(st.ini(), lower);
    QVERIFY2(st.sendRefusedAsRetired(0), qPrintable(st.panel->statusText()));
    QVERIFY(st.session->retired());
}

namespace {
// MOCK model list: one scripted page, no network.
struct OneList : ai::ClaudeModelsPort {
    std::string body;
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override { return {{}, body}; }
    bool isMock() const override { return true; }
};
struct ModelClock {  // the real time again after each case
    ~ModelClock() { qt::setSavedModelClockForTests(std::nullopt); }
};
std::string modelList(const std::string& retiresAt) {
    return R"({"data":[{"id":"claude-test-model","display_name":"Test","created_at":"2026-05-01T00:00:00Z","line":"opus","lifecycle":"active","retires_at":")" +
           retiresAt + R"(","type":"model"}],"has_more":false,"first_id":"claude-test-model","last_id":"claude-test-model"})";
}
}  // namespace

void TestVerbApiRouteFollowsLimits::retiredModelIsHeldAtEverySend_data() {
    QTest::addColumn<QString>("when");
    for (const char* c : {"key check", "date", "during the question", "write"}) QTest::newRow(c) << QString::fromLatin1(c);
}

void TestVerbApiRouteFollowsLimits::retiredModelIsHeldAtEverySend() {
    QFETCH(QString, when);
    ModelClock clock;
    Studio st;
    QVERIFY(st.open());
    auto list = std::make_shared<OneList>();
    st.conn->setModelsPortFactory([list] { return list; });
    st.conn->noteClaudeAccepted();
    const auto keyCheck = [&](const std::string& retiresAt) {  // the product's check of the key, which keeps the list that it reads
        list->body = modelList(retiresAt);
        return st.conn->claudeChecker()().ok;
    };
    if (when != "key check") QVERIFY(keyCheck("2031-03-01T00:00:00Z"));
    const auto datePasses = [] { qt::setSavedModelClockForTests(ai::parseRfc3339("2031-03-02T00:00:00Z")); };
    if (when == "during the question")
        st.conn->setVerbApiConsentRunner([datePasses](const ar::Preview&, const QString&) { return datePasses(), true; });
    QVERIFY(st.prepare());
    if (when == "key check") QVERIFY(keyCheck("2026-06-01T00:00:00Z"));
    if (when == "date" || when == "write") datePasses();
    QString said;
    if (when == "write") {
        ProofEPanel* write = st.panel->proofE();
        QVERIFY(write);
        write->setSentence(QStringLiteral("a funk song at 100 BPM"));
        QVERIFY2(write->prepareAiBrief(), qPrintable(write->statusText()));
        QVERIFY(!write->confirmSend());
        said = write->statusText();
    } else {
        QVERIFY(st.panel->confirmSend());
        QVERIFY(QTest::qWaitFor([&] { return !st.panel->busy(); }, 10000));
        said = st.panel->statusText();
    }
    QCOMPARE(st.adapter->calls(), 0);
    QVERIFY2(said.contains(QLatin1String(ai::kSavedModelRetired)) && said.contains(QStringLiteral("Nothing was sent")) && said.contains(QStringLiteral("Connect again to choose a model.")), qPrintable(said));
    QDirIterator records(st.d.path(), {QStringLiteral("calls.jsonl"), QStringLiteral("budget-journal.jsonl")}, QDir::Files, QDirIterator::Subdirectories);
    QVERIFY2(!records.hasNext(), "a held send left a call record or a booking");
    // The next click makes no new session on that model and says why.
    QVERIFY(st.conn->buildVerbApiRoute().contains(QLatin1String(ai::kSavedModelRetired)));
    QVERIFY(!st.conn->verbApiRoute());
}

// MG-4260 FR-032: a request of the AI panel runs, and the person changes a setting. A cap, a price, the model, the connection or
// a host more: it finishes, the panel says under which settings, and its session sends nothing more. Offline, Local only, its own
// host taken off the list or a withdrawn consent: it is stopped at once, also when another change came first. Planted faults:
// the change cancels it; Offline after another change doesn't reach it any more.
void TestVerbApiRouteFollowsLimits::changedSettingsLeaveTheRunningRequest_data() {
    QTest::addColumn<QStringList>("changes");
    QTest::addColumn<bool>("stops");
    for (const char* c : {"cap", "price", "model", "connection", "another writer", "host added"}) QTest::newRow(c) << QStringList{c} << false;
    for (const char* c : {"offline", "local only", "host removed", "consent"}) QTest::newRow(c) << QStringList{c} << true;
    QTest::newRow("cap, then offline") << QStringList{"cap", "offline"} << true;
}

void TestVerbApiRouteFollowsLimits::changedSettingsLeaveTheRunningRequest() {
    QFETCH(QStringList, changes);
    QFETCH(bool, stops);
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.conn->buildVerbApiRoute().isEmpty());
    const auto session = st.conn->verbApiRoute();
    auto* page = st.w->studioShell()->composePage();
    page->promptEdit()->setPlainText(QStringLiteral("a funk song at 100 BPM"));
    QVERIFY(page->create());
    auto* panel = st.w->findChild<AiVerbPanel*>();
    QVERIFY(panel);
    panel->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    st.adapter->hold = true;
    QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
    QTRY_COMPARE_WITH_TIMEOUT(st.adapter->calls(), 1, 10000);

    const auto p = prefs();
    for (const QString& c : changes) {
        QCOMPARE(st.adapter->cancels, 0);
        if (c == "cap") QVERIFY(st.w->providerStudio()->setBudget(p.budgetMaxRequests, p.budgetMaxTotalTokens, 4.0));
        if (c == "price") QVERIFY(st.w->providerStudio()->setPrices(p.priceModel, QStringLiteral("10"), QStringLiteral("75"), p.currency));
        if (c == "model") QVERIFY(st.w->models()->setProviderModel(QStringLiteral("claude-test-model-2")));
        if (c == "connection") st.conn->configurationChanged();
        if (c == "another writer") {
            auto lower = p;
            lower.budgetMaxCost = 4.0;
            storePrefs(st.ini(), lower);
            (void)currentVerbTransport();  // any look at the AI finds the session old
        }
        if (c.startsWith("host")) {
            QSettings s(st.ini(), QSettings::IniFormat);
            auto n = qt::loadNetworkSettings(s);
            if (c == "host removed") n.allowlist.clear();
            else n.allowlist.push_back({QStringLiteral("api.example.com"), 443, QStringLiteral("another host"), true});
            qt::saveNetworkSettings(s, n);
            s.sync();
            st.conn->networkSettingsChanged();
        }
        if (c == "offline") st.w->models()->setNetworkMode(qt::NetworkMode::Offline);
        if (c == "local only") st.w->models()->setNetworkMode(qt::NetworkMode::LocalOnly);
        if (c == "consent") st.w->consentStore().revokeAll();
    }
    const QString finishes = QStringLiteral("This request finishes under the settings it was sent with; the new ones count from the next request.");
    if (stops) {
        QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
        QVERIFY(st.adapter->cancels > 0);
        QVERIFY2(!panel->statusText().contains(finishes), qPrintable(panel->statusText()));
        // MG-4260 (reader AA 8): a setting that stops the request is named, never the person's Cancel.
        // [planted: retire() without its reason in stopForbiddenVerbApiSends (src/gui/ai_connection.cpp)]
        const QString last = changes.back();
        const QString why = last == "offline"      ? QStringLiteral("the AI connection was set to Offline")
                            : last == "local only" ? QStringLiteral("the network was set to Local only")
                            : last == "host removed" ? QStringLiteral("the network settings no longer allow this host")
                                                     : QString();
        if (!why.isEmpty())
            QVERIFY2(panel->statusText().startsWith(QStringLiteral("Stopped (route.api.stopped_by_settings): ") + why), qPrintable(panel->statusText()));
        QVERIFY2(!panel->statusText().startsWith(QStringLiteral("Cancelled.")), qPrintable(panel->statusText()));
        QVERIFY(panel->answerBox()->bytes().empty());
    } else {
        QTest::qWait(100);
        QVERIFY(panel->busy() && st.adapter->cancels == 0);
        QVERIFY2(panel->statusText().endsWith(finishes), qPrintable(panel->statusText()));
        st.adapter->hold = false;
        QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
        QCOMPARE(panel->answerBox()->bytes(), std::string("CHART (mock)"));
        QVERIFY(session->retired());
        QCOMPARE(QString::fromStdString(session->send(kProject, kText, mg::ai::SongContent::noSong()).failureCode), QString("route.api.retired"));
    }
    QCOMPARE(st.adapter->calls(), 1);
}

// Ruling 488: the new-song window with no song open, by way of the Claude API, and the place for the answer can't be written: no consent
// question, nothing sent; the sentence names that place. Once it can be written, one request goes.
void TestVerbApiRouteFollowsLimits::newSongWithoutAPlaceForTheAnswer() {
    Studio st;
    QVERIFY(st.open(false));
    int asked = 0;
    st.conn->setVerbApiConsentRunner([&asked](const ar::Preview&, const QString&) { return ++asked, true; });
    AiNewSongWindow window(st.w->document(), [folder = st.d.filePath("songs")] { return folder; });
    AiVerbPanel* panel = window.panel();
    panel->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    window.prepareCreate(QStringLiteral("a funk song at 100 BPM"));
    QVERIFY2(!panel->outboundText().isEmpty(), qPrintable(panel->statusText()));
    const auto route = st.conn->verbApiRoute();
    QVERIFY(route);
    const auto projects = route->options().folder / "projects";
    std::error_code ec;
    std::filesystem::remove_all(projects, ec);
    std::filesystem::create_directories(projects.parent_path(), ec);
    { std::ofstream f(projects); QVERIFY(f.good()); }  // a file where the folder should be
    const auto idle = [&] { return QTest::qWaitFor([&] { return !panel->busy(); }, 20000); };
    QVERIFY(panel->confirmSend());
    QVERIFY(idle());
    const QString said = panel->statusText();
    QVERIFY2(said.contains("route.api.answer_folder_unwritable") && said.contains(QStringLiteral("claude-api")) && said.contains(QStringLiteral("replies")) &&
                 !said.contains("Save the song"),
             qPrintable(said));
    QCOMPARE(st.adapter->calls(), 0);
    QCOMPARE(asked, 0);
    QVERIFY(std::filesystem::remove(projects, ec));
    window.prepareCreate(QStringLiteral("a funk song at 100 BPM"));
    QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
    QVERIFY(idle());
    QCOMPARE(st.adapter->calls(), 1);
    QCOMPARE(asked, 1);
}

// MG-4260 FR-032 (reader HH 1): the brief part of the panel names the setting that stopped its running request, as the AI
// verbs do, never "cancelled after it started". One call, nothing sent again.
// [planted: the brief part's dispatcher drops the words of a stop by a setting (src/gui/brief_editor.cpp)]
void TestVerbApiRouteFollowsLimits::briefPartNamesTheSettingThatStopped() {
    Studio st;
    QVERIFY(st.open(false));
    AiNewSongWindow window(st.w->document(), [folder = st.d.filePath("songs")] { return folder; });
    window.panel()->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    window.prepareCreate(QStringLiteral("a funk song at 100 BPM"));  // connects the window to the studio's AI
    QVERIFY2(!window.panel()->outboundText().isEmpty(), qPrintable(window.panel()->statusText()));
    ProofEPanel* brief = window.panel()->proofE();
    brief->setSentence(QStringLiteral("a funk song at 100 BPM"));
    QVERIFY2(brief->prepareAiBrief(), qPrintable(brief->statusText()));
    st.adapter->hold = true;
    QTimer offline;
    offline.setInterval(10);
    QObject::connect(&offline, &QTimer::timeout, [&] {
        if (st.adapter->calls() < 1) return;
        offline.stop();
        st.w->models()->setNetworkMode(qt::NetworkMode::Offline);
    });
    offline.start();
    (void)brief->confirmSend();
    QTRY_VERIFY_WITH_TIMEOUT(!offline.isActive(), 10000);
    QTRY_VERIFY_WITH_TIMEOUT(brief->statusText().contains(QStringLiteral("the AI connection was set to Offline")), 10000);
    QVERIFY2(brief->statusText().contains(QStringLiteral("proof_e.send_stopped_by_settings")), qPrintable(brief->statusText()));
    QVERIFY2(!brief->statusText().contains(QStringLiteral("cancelled after it started")), qPrintable(brief->statusText()));
    QVERIFY(st.adapter->cancels > 0);
    QCOMPARE(st.adapter->calls(), 1);
}

// MG-4865 US2.4: the person cancels a request that has gone out. The panel says that it was sent, before "nothing will be resent".
void TestVerbApiRouteFollowsLimits::cancelledApiRequestSaysItWent() {
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.prepare());
    st.panel->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    st.adapter->hold = true;
    QVERIFY2(st.panel->confirmSend(), qPrintable(st.panel->statusText()));
    QTRY_COMPARE_WITH_TIMEOUT(st.adapter->calls(), 1, 10000);
    st.panel->cancel();
    QTRY_VERIFY_WITH_TIMEOUT(!st.panel->busy(), 10000);
    QVERIFY2(st.panel->statusText().startsWith(QStringLiteral("Cancelled. The request had been sent to the Claude API (api-call-1) and may be charged. "
                                                              "Nothing was written and nothing will be resent.")),
             qPrintable(st.panel->statusText()));
    QCOMPARE(st.adapter->calls(), 1);
}

// MG-4844: "Use Claude Code" is stored before its program is found, and the search may take over a minute. A request prepared for the
// paid API meanwhile stays unsent.
void TestVerbApiRouteFollowsLimits::searchForClaudeCodeSendsNothingToTheApi() {
    Studio st;
    QVERIFY(st.open(false));
    AiNewSongWindow window(st.w->document(), [folder = st.d.filePath("songs")] { return folder; });
    window.panel()->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    window.prepareCreate(QStringLiteral("a funk song at 100 BPM"));
    ProofEPanel* brief = window.panel()->proofE();
    brief->setSentence(QStringLiteral("a funk song at 100 BPM"));
    QVERIFY2(brief->prepareAiBrief(), qPrintable(brief->statusText()));
    auto* wiring = st.w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
    QVERIFY(wiring);
    QVERIFY(wiring->cliRoute()->choose(true).ok());  // the settings page then searches; no program is known yet
    QVERIFY(!currentVerbTransport());
    QVERIFY(!brief->confirmSend());
    qInfo("%s", qPrintable(brief->statusText()));
    QCOMPARE(st.adapter->calls(), 0);
    QVERIFY2(brief->statusText().contains("no AI can be used now"), qPrintable(brief->statusText()));
}

// MG-4105 FR-001, FR-002: Approved remote changed to Local only in the Models panel after the preview: the kept Claude API
// session is retired at the change itself (not only at the next Send), and Send is refused, 0 adapter calls.
void TestVerbApiRouteFollowsLimits::windowNetworkChangeRetiresPreview() {
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.prepare());
    st.w->models()->setNetworkMode(qt::NetworkMode::LocalOnly);
    QVERIFY2(st.session->retired(), "the session built under Approved remote was not retired when Local only was chosen");
    QVERIFY2(st.sendRefusedAsRetired(0), qPrintable(st.panel->statusText()));
}

// MG-4106 FR-004, SC-002: how long transcripts are kept, saved in the Provider Studio after the preview, is not what the session is
// built from: it is kept, and the prepared request goes out on it, once. (The number of requests is, since MG-4735 FR-001.)
void TestVerbApiRouteFollowsLimits::windowUnrelatedChangeKeepsPreview() {
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.prepare());
    QSignalSpy saved(st.w->providerStudio(), &ProviderStudio::prefsChanged);
    QVERIFY(st.w->providerStudio()->setTranscriptRetention(30));
    QCOMPARE(saved.count(), 1);  // the window's connection was told
    QVERIFY2(!st.session->retired(), "a change that has nothing to do with the session retired it");
    QVERIFY(st.conn->verbApiRoute() == st.session);
    QVERIFY(!st.sendRefusedAsRetired(0));
    QTRY_COMPARE_WITH_TIMEOUT(st.adapter->calls(), 1, 10000);
}

MG_QTEST_MAIN(test_verb_api_route_follows_limits, TestVerbApiRouteFollowsLimits)
#include "test_verb_api_route_follows_limits.moc"
