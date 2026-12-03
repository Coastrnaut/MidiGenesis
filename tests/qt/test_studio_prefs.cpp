// MG-292 provider studio service layer: studio preferences (prices, budget, transcript retention, sharing; settings
// group studio/, no secrets) and the process-wide transport counters that prove "no background network". No
// network is used: the only transport call below is refused by the offline policy before any network object.
#include "mg_test_main.h"
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>

#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/qt/transport_counters.h"

using namespace mg;

class TestStudioPrefs : public QObject {
    Q_OBJECT
private slots:
    void defaults() {
        qt::StudioProviderPrefs p;
        QCOMPARE(p.version, qt::kStudioPrefsVersion);
        QCOMPARE(p.mockMode, false);
        QCOMPARE(p.transcriptRetentionDays, 0);
        QVERIFY(!p.inputPerMTok && !p.outputPerMTok);
        QCOMPARE(p.currency, QString("USD"));
        QCOMPARE(p.shareTitle, false);
        QCOMPARE(p.shareTrackNames, false);
        QVERIFY(qt::validateStudioProviderPrefs(p).ok());
    }
    void parsePrice() {
        auto blank = qt::parsePrice("  ");
        QVERIFY(blank.ok());
        QVERIFY(!blank.value().has_value());
        auto v = qt::parsePrice("15");
        QVERIFY(v.ok());
        QCOMPARE(*v.value(), 15.0);
        QCOMPARE(qt::parsePrice("abc").error().code, std::string("price.invalid"));
        QCOMPARE(qt::parsePrice("-1").error().code, std::string("price.range"));
        QCOMPARE(qt::parsePrice("1e7").error().code, std::string("price.range"));
        QCOMPARE(qt::parsePrice("inf").error().code, std::string("price.invalid"));
    }
    void validation() {
        qt::StudioProviderPrefs p;
        p.transcriptRetentionDays = 366;
        QCOMPARE(qt::validateStudioProviderPrefs(p).error().code, std::string("prefs.retention"));
        p = {};
        p.budgetMaxRequests = 10001;
        QCOMPARE(qt::validateStudioProviderPrefs(p).error().code, std::string("prefs.requests"));
        p = {};
        p.budgetMaxTotalTokens = 1000000001;
        QCOMPARE(qt::validateStudioProviderPrefs(p).error().code, std::string("prefs.tokens"));
        p = {};
        p.budgetMaxCost = -1;
        QCOMPARE(qt::validateStudioProviderPrefs(p).error().code, std::string("prefs.cost"));
        p = {};
        p.currency = "usd";
        QCOMPARE(qt::validateStudioProviderPrefs(p).error().code, std::string("prefs.currency"));
        p = {};
        p.outputPerMTok = -2;
        QCOMPARE(qt::validateStudioProviderPrefs(p).error().code, std::string("prefs.price"));
        p = {};
        p.priceModel = "bad model id!";
        QCOMPARE(qt::validateStudioProviderPrefs(p).error().code, std::string("prefs.model"));
    }
    void roundTripWithoutSecrets() {
        QTemporaryDir d;
        const QString file = d.filePath("s.ini");
        qt::StudioProviderPrefs p;
        p.mockMode = true;
        p.priceModel = "test-model";
        p.inputPerMTok = 3;
        p.outputPerMTok = 15;
        p.currency = "EUR";
        p.budgetMaxRequests = 5;
        p.budgetMaxTotalTokens = 9000;
        p.budgetMaxCost = 0.5;
        p.transcriptRetentionDays = 7;
        p.shareTitle = true;
        {
            QSettings s(file, QSettings::IniFormat);
            qt::saveStudioProviderPrefs(s, p);
        }
        QSettings s(file, QSettings::IniFormat);
        const auto q = qt::loadStudioProviderPrefs(s);
        QCOMPARE(q.mockMode, true);
        QCOMPARE(q.priceModel, QString("test-model"));
        QCOMPARE(*q.inputPerMTok, 3.0);
        QCOMPARE(*q.outputPerMTok, 15.0);
        QCOMPARE(q.currency, QString("EUR"));
        QCOMPARE(q.budgetMaxRequests, 5);
        QCOMPARE(q.budgetMaxTotalTokens, qint64(9000));
        QCOMPARE(q.budgetMaxCost, 0.5);
        QCOMPARE(q.transcriptRetentionDays, 7);
        QCOMPARE(q.shareTitle, true);
        QCOMPARE(q.shareTrackNames, false);
        for (const auto& k : s.allKeys()) {
            QVERIFY2(k.startsWith("studio/"), qPrintable(k));
            const bool secretLike = k.contains("key", Qt::CaseInsensitive) || k.contains("secret", Qt::CaseInsensitive) ||
                                    k.contains("password", Qt::CaseInsensitive) || (k.contains("token", Qt::CaseInsensitive) && k != "studio/budgetMaxTotalTokens");
            QVERIFY2(!secretLike, qPrintable(k));
        }
    }
    void invalidOrFutureLoadsDefaults() {
        QTemporaryDir d;
        QSettings s(d.filePath("s.ini"), QSettings::IniFormat);
        s.setValue("studio/version", 1);
        s.setValue("studio/transcriptRetentionDays", 9999);
        s.setValue("studio/outputPerMTok", "nonsense");
        s.setValue("studio/currency", "dollars!");
        auto p = qt::loadStudioProviderPrefs(s);
        QCOMPARE(p.transcriptRetentionDays, 0);
        QVERIFY(!p.outputPerMTok);
        QCOMPARE(p.currency, QString("USD"));
        s.setValue("studio/version", 99);
        s.setValue("studio/mockMode", true);
        p = qt::loadStudioProviderPrefs(s);
        QCOMPARE(p.mockMode, false);  // future version: defaults
    }
    void costText() {
        qt::StudioProviderPrefs p;
        QVERIFY(qt::worstCaseCostText(p, "test-model", 1000).startsWith("unknown"));
        p.priceModel = "test-model";
        p.outputPerMTok = 15;
        QVERIFY2(qt::worstCaseCostText(p, "test-model", 1000).startsWith("0.015000 USD"), qPrintable(qt::worstCaseCostText(p, "test-model", 1000)));
        QVERIFY(qt::worstCaseCostText(p, "other-model", 1000).startsWith("unknown"));  // the price row is for another model
        const auto table = qt::priceTableFor(p);
        QVERIFY(table.find("test-model").has_value());
        p.budgetMaxRequests = 3;
        p.budgetMaxCost = 0.25;
        const auto lim = qt::budgetLimitsFor(p);
        QCOMPARE(lim.maxRequests, 3);
        QCOMPARE(lim.maxCost, 0.25);
    }
    void transportCountersCountOnlyTheTransport() {
        const auto before = qt::transportCounters();
        qt::GuardedHttpRequest r;
        r.url = "https://api.anthropic.com/v1/messages";  // offline network settings: refused before any network object
        std::atomic<bool> cancel{false};
        auto res = qt::guardedPostJson(r, cancel);
        QVERIFY(!res.decision.allowed);
        const auto after = qt::transportCounters();
        QCOMPARE(after.attempts, before.attempts + 1);
        QCOMPARE(after.networkObjects, before.networkObjects);
        QCOMPARE(after.hostLookups, before.hostLookups);
    }
};

MG_QTEST_MAIN(test_studio_prefs, TestStudioPrefs)
#include "test_studio_prefs.moc"
