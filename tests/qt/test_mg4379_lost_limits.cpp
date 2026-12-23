// MG-4379, rows 3 and 5: a stored limit that is lost or makes no sense is not "no limit", and a lost "show the payload" is not
// "do not show it". Only functions that were there before the repair are used, so this file also builds on the code before it:
// there every slot marked (red before) fails. Both stores (see mg4379_stores.h); the person's settings are never opened.
// The limits of the store go into the real budget layer in front of a MOCK model that counts the requests reaching it.
// Cases:
//   lostLimitSendsNothing       (red before) each limit: line gone, no number, out of range, a list
//   unreadableVersionSendsNothing (red before) the version line makes no sense or is newer: no limit of it is known
//   lostPayloadChoiceShows      (red before) "show the payload" gone or no yes/no: it is shown
//   newInstallationAsBefore     was right before: nothing stored, no limit, no payload question
//   oldSettingsAsBefore         was right before: complete settings of an earlier build, without any new mark
//   zeroStaysNoLimit            was right before: a stored 0 is the person's "no limit"
#include "mg_test_main.h"
#include <QSettings>
#include <QtTest>

#include "../support/mg4379_stores.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/studioprefs.h"

using namespace mg;
using mgtest::Store4379;

namespace {
struct CountingMock : ai::ModelProvider {
    int sends = 0;
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "ok";
        r.model = "test-model";
        r.usage.reported = true;
        r.usage.inputTokens = r.usage.outputTokens = 1;
        return r;
    }
};
// What reaches the model with the limits kept in `store`.
int sendsWith(const Store4379& store) {
    const auto s = store.open();
    const qt::StudioProviderPrefs p = qt::loadStudioProviderPrefs(*s);
    CountingMock model;
    ai::BudgetedProvider budget(model, qt::studioChainLimits(p), qt::priceTableFor(p));
    ai::StructuredRequest r;
    r.model = "test-model";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 8;
    (void)budget.send(r);
    return model.sends;
}
void enter(const Store4379& store, int requests, qint64 tokens, double cost, bool showPayload) {
    qt::StudioProviderPrefs p;
    p.priceModel = "test-model";
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    p.budgetMaxRequests = requests;
    p.budgetMaxTotalTokens = tokens;
    p.budgetMaxCost = cost;
    p.inspectPayload = showPayload;
    const auto s = store.open();
    qt::saveStudioProviderPrefs(*s, p);
}
const char* const kLimits[] = {"studio/budgetMaxRequests", "studio/budgetMaxTotalTokens", "studio/budgetMaxCost"};
}  // namespace

class TestMg4379LostLimits : public QObject {
    Q_OBJECT
private slots:
    void lostLimitSendsNothing_data() { Store4379::rows(); }
    void lostLimitSendsNothing() {
        QFETCH(bool, registry);
        const QVariant nonsense[] = {QStringLiteral("abc"), QString(), -1, QStringLiteral("99999999999999999999"), QStringList{"5", "3"}};
        for (const char* key : kLimits) {
            Store4379 store(registry);
            enter(store, 100, 100000, 5.0, false);
            QCOMPARE(sendsWith(store), 1);  // complete: the request fits the limits
            store.lose(key);
            QVERIFY2(sendsWith(store) == 0, qPrintable(QString("%1 is gone and counts as no limit").arg(key)));
            for (const QVariant& v : nonsense) {
                enter(store, 100, 100000, 5.0, false);
                store.put(key, v);
                QVERIFY2(sendsWith(store) == 0, qPrintable(QString("%1 = %2 counts as no limit").arg(key, v.toStringList().join('+'))));
            }
        }
    }
    void unreadableVersionSendsNothing_data() { Store4379::rows(); }
    void unreadableVersionSendsNothing() {
        QFETCH(bool, registry);
        const QVariant versions[] = {QStringLiteral("abc"), QString(), 0, 2};
        for (const QVariant& v : versions) {
            Store4379 store(registry);
            enter(store, 100, 100000, 5.0, true);
            store.put("studio/version", v);
            QVERIFY2(sendsWith(store) == 0, qPrintable("version = " + v.toString()));
            QVERIFY(qt::loadStudioProviderPrefs(*store.open()).inspectPayload);
        }
    }
    void lostPayloadChoiceShows_data() { Store4379::rows(); }
    void lostPayloadChoiceShows() {
        QFETCH(bool, registry);
        Store4379 store(registry);
        enter(store, 0, 0, 0, true);
        store.lose("studio/inspectPayload");
        QVERIFY2(qt::loadStudioProviderPrefs(*store.open()).inspectPayload, "the lost choice reads as 'do not show the payload'");
        const QVariant nonsense[] = {QStringLiteral("maybe"), QString(), 7, QStringList{"true", "false"}};
        for (const QVariant& v : nonsense) {
            store.put("studio/inspectPayload", v);
            QVERIFY2(qt::loadStudioProviderPrefs(*store.open()).inspectPayload, qPrintable("inspectPayload = " + v.toStringList().join('+')));
        }
        store.put("studio/inspectPayload", false);  // the person's own "no" stays a no
        QVERIFY(!qt::loadStudioProviderPrefs(*store.open()).inspectPayload);
    }
    void newInstallationAsBefore_data() { Store4379::rows(); }
    void newInstallationAsBefore() {
        QFETCH(bool, registry);
        Store4379 store(registry);
        QCOMPARE(sendsWith(store), 1);
        QVERIFY(!qt::loadStudioProviderPrefs(*store.open()).inspectPayload);
    }
    void oldSettingsAsBefore_data() { Store4379::rows(); }
    void oldSettingsAsBefore() {
        QFETCH(bool, registry);
        Store4379 store(registry);
        // As MG-292 wrote them, before "show the payload" and the later lines existed: complete for their time.
        const std::pair<const char*, QVariant> lines[] = {{"version", 1}, {"mockMode", false}, {"priceModel", "test-model"},
            {"inputPerMTok", "3"}, {"outputPerMTok", "15"}, {"currency", "USD"}, {"budgetMaxRequests", 0}, {"budgetMaxTotalTokens", 0},
            {"budgetMaxCost", 0.0}, {"transcriptRetentionDays", 0}, {"shareTitle", false}, {"shareTrackNames", false}};
        for (const auto& [key, value] : lines) store.put(QStringLiteral("studio/") + key, value);
        QCOMPARE(sendsWith(store), 1);
        QVERIFY(!qt::loadStudioProviderPrefs(*store.open()).inspectPayload);
        store.put("studio/budgetMaxRequests", 1);
        QCOMPARE(qt::loadStudioProviderPrefs(*store.open()).budgetMaxRequests, 1);
        QCOMPARE(sendsWith(store), 1);
    }
    void zeroStaysNoLimit_data() { Store4379::rows(); }
    void zeroStaysNoLimit() {
        QFETCH(bool, registry);
        Store4379 store(registry);
        enter(store, 0, 0, 0, false);
        QCOMPARE(sendsWith(store), 1);
    }
};

MG_QTEST_MAIN(test_mg4379_lost_limits, TestMg4379LostLimits)
#include "test_mg4379_lost_limits.moc"
