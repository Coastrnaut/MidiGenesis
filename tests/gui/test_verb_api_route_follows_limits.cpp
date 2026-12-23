// MG-4106: the studio's kept Claude API verb route session is current only while the cost cap, prices, output-token limit
// and Claude model it was built from equal the stored ones (and the network settings, MG-4071); an unrelated change keeps
// it. The person's way in the window: a Claude connection whose key store is a double in memory (an invented key built at
// run time) and whose adapter is a scripted MOCK behind the real factory chain (no network); the price or the cap is
// changed in the settings, then the next session previews the new figures, refuses over the cap with 0 provider calls,
// and the old session refuses route.api.retired. Not a real model.
#include "mg_test_main.h"
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

#include "ai_connection.h"
#include "mainwindow.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"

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
        std::lock_guard<std::mutex> l(m_);
        ++calls_;
        ai::StructuredResponse out;
        out.ok = true;
        out.isMock = true;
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

}  // namespace

class TestVerbApiRouteFollowsLimits : public QObject {
    Q_OBJECT
private slots:
    void eachLimitMakesTheSessionOld();
    void unrelatedChangeKeepsIt();
    void networkStillCounts();
    void priceShowsInNextPreview();
    void windowPriceAndCapFollow();
    void windowOfflineRetiresSession();  // MG-4071 FR-005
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

// US1 scenario 2, SC-002: streaming, the request timeout and the request budget are not what the session is built from.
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
    const ar::SendOutcome stale = old->send(kProject, kText);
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
    const ar::SendOutcome refused = low->send(kProject, kText);
    QVERIFY2(!refused.ok && refused.failureCode.rfind("journal.over", 0) == 0, refused.failureCode.c_str());
    QVERIFY(!refused.providerCalled);
    QCOMPARE(adapter->calls(), 0);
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
    const ar::SendOutcome stale = old->send(kProject, kText);
    QCOMPARE(QString::fromStdString(stale.failureCode), QString("route.api.retired"));
    QVERIFY(!stale.providerCalled);
    // A click while offline: either nothing is built, or what is built is refused by the chain's own offline policy and
    // nothing reaches the adapter (providerCalled only says the route handed the request to its provider chain).
    if (conn->buildVerbApiRoute().isEmpty()) {
        const auto off = conn->verbApiRoute();
        QVERIFY(off && off != old);
        (void)off->grantConsent(kProject);
        const ar::SendOutcome o2 = off->send(kProject, kText);
        QVERIFY2(!o2.ok, o2.failureCode.c_str());
        QVERIFY2(!o2.failureCode.empty(), "an offline send failed without a code");
        QCOMPARE(adapter->calls(), 0);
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

MG_QTEST_MAIN(test_verb_api_route_follows_limits, TestVerbApiRouteFollowsLimits)
#include "test_verb_api_route_follows_limits.moc"
