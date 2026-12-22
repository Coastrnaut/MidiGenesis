// MG-4106: the studio's kept Claude API verb route session is current only while the cost cap, prices, output-token limit
// and Claude model it was built from equal the stored ones (and the network settings, MG-4071); an unrelated change keeps
// it. A session rebuilt after a price change previews the new price; the route's own cap refusal (journal.over*, 0 provider
// calls) is checked in core.api_verb_route. Scripted MOCK provider only: no key, no network, not a real model.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>
#include <filesystem>
#include <functional>
#include <memory>
#include <vector>

#include "ai_connection.h"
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

}  // namespace

class TestVerbApiRouteFollowsLimits : public QObject {
    Q_OBJECT
private slots:
    void eachLimitMakesTheSessionOld();
    void unrelatedChangeKeepsIt();
    void networkStillCounts();
    void priceShowsInNextPreview();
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

MG_QTEST_MAIN(test_verb_api_route_follows_limits, TestVerbApiRouteFollowsLimits)
#include "test_verb_api_route_follows_limits.moc"
