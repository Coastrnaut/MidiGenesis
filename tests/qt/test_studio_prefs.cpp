// MG-292 provider studio service layer: studio preferences (prices, budget, transcript retention, sharing; settings
// group studio/, no secrets) and the process-wide transport counters that prove "no background network". No
// network is used: the only transport call below is refused by the offline policy before any network object.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimeZone>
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
    // MG-4173 (reader a44, fault 1): the old loader turned every unreadable case into 0 ("off"), and 0 deleted every
    // transcript at start. The strict reader trusts a retention only when a valid value is really stored under a known
    // version and the file was read without error; every other case names its reason.
    void storedRetentionIsTrustedOnlyWhenReallyStored() {
        using State = qt::RetentionState;
        struct Case {
            const char* name;
            QByteArray ini;  // raw file content; empty = no file
            State expected;
        };
        const Case cases[] = {
            {"no file", {}, State::NotStored},
            {"retention key missing", "[studio]\nversion=1\nshareTitle=true\n", State::NotStored},
            {"version missing", "[studio]\ntranscriptRetentionDays=0\n", State::UnknownVersion},
            {"future version", "[studio]\nversion=2\ntranscriptRetentionDays=0\n", State::UnknownVersion},
            {"damaged version", "[studio]\nversion=one\ntranscriptRetentionDays=0\n", State::UnknownVersion},
            {"damaged value", "[studio]\nversion=1\ntranscriptRetentionDays=abc\n", State::Damaged},
            {"fractional value", "[studio]\nversion=1\ntranscriptRetentionDays=7.5\n", State::Damaged},
            {"empty value", "[studio]\nversion=1\ntranscriptRetentionDays=\n", State::Damaged},
            {"above range", "[studio]\nversion=1\ntranscriptRetentionDays=400\n", State::OutOfRange},
            {"below range", "[studio]\nversion=1\ntranscriptRetentionDays=-1\n", State::OutOfRange},
            {"unreadable file", "[studio\nversion=1\ntranscriptRetentionDays=0\n", State::Unreadable},
        };
        for (const auto& c : cases) {
            QTemporaryDir d;
            const QString path = d.filePath("s.ini");
            if (!c.ini.isEmpty()) {
                QFile f(path);
                QVERIFY(f.open(QIODevice::WriteOnly));
                f.write(c.ini);
            }
            QSettings s(path, QSettings::IniFormat);
            if (c.expected == State::Unreadable)
                QVERIFY2(s.status() != QSettings::NoError, "precondition: Qt reports the planted file as unreadable");
            const auto r = qt::readStoredRetention(s);
            QVERIFY2(r.state == c.expected, c.name);
            QVERIFY2(!r.stored(), c.name);
            QVERIFY2(!r.reason().isEmpty(), c.name);
            QCOMPARE(qt::loadStudioProviderPrefs(s).transcriptRetentionDays, 0);  // the old reading, for contrast
        }
        {  // a folder where the file should be cannot be read either
            QTemporaryDir d;
            QVERIFY(QDir(d.path()).mkdir("s.ini"));
            QSettings s(d.filePath("s.ini"), QSettings::IniFormat);
            const auto r = qt::readStoredRetention(s);
            QVERIFY2(!r.stored(), "a folder in place of the settings file");
        }
        for (const int days : {0, 7, 365}) {  // what the studio writes is trusted
            QTemporaryDir d;
            QSettings s(d.filePath("s.ini"), QSettings::IniFormat);
            qt::StudioProviderPrefs p;
            p.transcriptRetentionDays = days;
            qt::saveStudioProviderPrefs(s, p);
            const auto r = qt::readStoredRetention(s);
            QVERIFY(r.stored());
            QCOMPARE(r.days, days);
            QVERIFY(r.reason().isEmpty());
            QVERIFY(!r.confirmedDays && !r.declinedDays);  // as left by the build before MG-4173: nothing confirmed
        }
    }
    // The studio opens its settings many times. Qt names the damage only to the first QSettings that reads the file, so the
    // strict reader must find it itself, every time.
    void damagedFileIsUnreadableForEveryReader() {
        const QByteArray damaged[] = {
            "[studio\nversion=1\ntranscriptRetentionDays=0\ntranscriptRetentionConfirmedDays=0\n",
            "[studio]\nversion=1\ntranscriptRetentionDays=0\ntranscriptRetentionConfirmedDays=0\nshareTi\n",
        };
        for (const auto& ini : damaged) {
            QTemporaryDir d;
            const QString path = d.filePath("s.ini");
            {
                QFile f(path);
                QVERIFY(f.open(QIODevice::WriteOnly));
                f.write(ini);
            }
            for (int reader = 1; reader <= 3; ++reader) {
                QSettings s(path, QSettings::IniFormat);
                const int before = int(s.status());
                const QString value = s.value("studio/transcriptRetentionDays").toString();
                qInfo("reader %d: Qt status %d, retention '%s', status after reading %d", reader, before, qPrintable(value), int(s.status()));
                QSettings fresh(path, QSettings::IniFormat);
                QVERIFY(qt::readStoredRetention(fresh).state == qt::RetentionState::Unreadable);
            }
        }
        QTemporaryDir d;  // comments, empty lines and a file from another editor are no damage
        const QString path = d.filePath("s.ini");
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("\xEF\xBB\xBF; a note\r\n\r\n[studio]\r\nversion=1\r\ntranscriptRetentionDays=7\r\n");
        }
        QSettings s(path, QSettings::IniFormat);
        const auto r = qt::readStoredRetention(s);
        QVERIFY(r.stored());
        QCOMPARE(r.days, 7);
    }
    // MG-4173 (ruling 3): the person's answer is kept per setting. A yes confirms it and clears an earlier no; a no is
    // remembered for that setting only; saving the other preferences keeps both answers.
    void retentionAnswerIsKeptPerSetting() {
        QTemporaryDir d;
        QSettings s(d.filePath("s.ini"), QSettings::IniFormat);
        qt::StudioProviderPrefs p;
        p.transcriptRetentionDays = 7;
        qt::saveStudioProviderPrefs(s, p);
        const QDateTime saidNo(QDate(2026, 12, 22), QTime(21, 30, 5, 250), QTimeZone::utc());
        qt::saveRetentionAnswer(s, 7, false, saidNo);
        auto r = qt::readStoredRetention(s);
        QCOMPARE(r.declinedDays, std::optional<int>(7));
        QCOMPARE(r.declinedAt, std::optional<QDateTime>(saidNo));  // lead ruling 4: the time of the no is kept
        QVERIFY(!r.confirmedDays);
        p.shareTitle = true;
        qt::saveStudioProviderPrefs(s, p);  // another preference changes: the answer stays
        r = qt::readStoredRetention(s);
        QCOMPARE(r.declinedDays, std::optional<int>(7));
        s.setValue("studio/transcriptRetentionDeclinedAt", "not a time");  // an unreadable time: no time, deletes nothing
        r = qt::readStoredRetention(s);
        QCOMPARE(r.declinedDays, std::optional<int>(7));
        QVERIFY(!r.declinedAt);
        qt::saveRetentionAnswer(s, 7, true);
        r = qt::readStoredRetention(s);
        QCOMPARE(r.confirmedDays, std::optional<int>(7));
        QVERIFY(!r.declinedDays && !r.declinedAt);
        s.setValue("studio/transcriptRetentionConfirmedDays", "seven");  // a damaged answer confirms nothing
        r = qt::readStoredRetention(s);
        QVERIFY(!r.confirmedDays);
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
