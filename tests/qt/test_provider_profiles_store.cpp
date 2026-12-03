// MG-483/MG-484 settings adapter: provider profiles derived from the provider settings, the profile registry and the
// role routing table persisted per user (INI in a temporary directory), never with secrets. Nothing is contacted.
#include "mg_test_main.h"
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::qt;

namespace {
QByteArray fileBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
}  // namespace

class ProviderProfilesStoreTest : public QObject {
    Q_OBJECT
private slots:
    void profileFromClaudeSettings() {
        ProviderSettings ps;
        ps.provider = ProviderChoice::Claude;
        ps.claudeModel = "claude-opus-5-5";
        ps.limits.maxOutputTokens = 2000;
        auto p = profileFromSettings(ps);
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
        QCOMPARE(p.value().kind, mg::ai::ProviderKind::Claude);
        QCOMPARE(QString::fromStdString(p.value().origin), QString("https://api.anthropic.com"));  // empty endpoint = official API
        QCOMPARE(QString::fromStdString(p.value().model), QString("claude-opus-5-5"));
        QVERIFY(p.value().caps.remote);
        QCOMPARE(p.value().caps.maxOutputTokens, 2000);
        ps.claudeModel.clear();
        QVERIFY(!profileFromSettings(ps).ok());
    }

    void profileFromLocalAndOfflineSettings() {
        ProviderSettings ps;
        ps.provider = ProviderChoice::LocalCompatible;
        ps.localModel = "qwen/qwen3.8-27b";
        ps.localEndpoint = "http://127.0.0.1:1234/v1";
        ps.local.contextTokens = 32768;
        auto p = profileFromSettings(ps);
        QVERIFY(p.ok());
        QCOMPARE(QString::fromStdString(p.value().origin), QString("http://127.0.0.1:1234"));
        QCOMPARE(p.value().caps.contextTokens, 32768);
        QVERIFY(!p.value().caps.remote);
        ProviderSettings off;
        QCOMPARE(profileFromSettings(off).value().id, mg::ai::offlineProviderProfile().id);
    }

    void registryRoundTripWithoutSecrets() {
        QTemporaryDir d;
        const QString file = d.filePath("settings.ini");
        ProviderSettings ps;
        ps.provider = ProviderChoice::Claude;
        ps.claudeModel = "claude-opus-5-5";
        ps.keyFilePath = "keys.txt";  // a key-file path is a setting, never part of a profile
        auto p = profileFromSettings(ps).value();
        {
            QSettings s(file, QSettings::IniFormat);
            mg::ai::ProviderProfileRegistry reg;
            QVERIFY(reg.add(p).ok());
            saveProviderProfiles(s, reg);
        }
        QSettings s(file, QSettings::IniFormat);
        const auto loaded = loadProviderProfiles(s);
        QVERIFY(loaded.find(p.id) != nullptr);
        QVERIFY(loaded.find(mg::ai::offlineProviderProfile().id) != nullptr);
        const QByteArray bytes = fileBytes(file);
        QVERIFY(bytes.contains(QByteArray::fromStdString(p.id)));
        QVERIFY(!bytes.contains("sk-ant"));
        QVERIFY(!bytes.contains("keys.txt"));
    }

    void corruptRegistryLoadsOfflineOnly() {
        QTemporaryDir d;
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue("providerProfiles/version", 1);
        s.setValue("providerProfiles/json", "{not json");
        const auto loaded = loadProviderProfiles(s);
        QCOMPARE(loaded.all().size(), std::size_t(1));
        s.setValue("providerProfiles/version", 99);
        s.setValue("providerProfiles/json", "{}");
        QCOMPARE(loadProviderProfiles(s).all().size(), std::size_t(1));
    }

    void routingTableRoundTrip() {
        QTemporaryDir d;
        const QString file = d.filePath("settings.ini");
        ProviderSettings ps;
        ps.provider = ProviderChoice::LocalCompatible;
        ps.localModel = "qwen/qwen3.8-27b";
        ps.localEndpoint = "http://127.0.0.1:1234/v1";
        const auto p = profileFromSettings(ps).value();
        {
            QSettings s(file, QSettings::IniFormat);
            mg::orch::RoutingTable t;
            QVERIFY(t.setRole("percussion_specialist", mg::orch::RouteTarget::profile(p.id)).ok());
            QVERIFY(t.setTask("chorus.drums", mg::orch::RouteTarget::off()).ok());
            saveRoutingTable(s, t);
        }
        QSettings s(file, QSettings::IniFormat);
        const auto t = loadRoutingTable(s);
        QCOMPARE(QString::fromStdString(t.select("percussion_specialist", "verse.drums").value().target.profileId), QString::fromStdString(p.id));
        QVERIFY(t.select("percussion_specialist", "chorus.drums").value().target.offline);
        s.setValue("routing/json", R"({"version":1,"roles":{"reviewer":{"profile":")" + QString::fromStdString(p.id) + R"("}}})");
        QVERIFY(loadRoutingTable(s).select("percussion_specialist", "x").value().target.offline);  // invalid: default table
        QVERIFY(!fileBytes(file).contains("sk-ant"));
    }
};

MG_QTEST_GUILESS_MAIN(test_provider_profiles_store, ProviderProfilesStoreTest)
#include "test_provider_profiles_store.moc"
