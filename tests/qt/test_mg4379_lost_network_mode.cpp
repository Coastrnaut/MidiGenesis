// MG-4379, rows 1 and 2: a stored network mode that is lost is not "never chosen". Only functions that were there before the
// repair are used, so this file also builds on the code before it: there every slot marked (red before) fails.
// Both stores: a settings text file, and on Windows the registry under a test key of its own that is removed again. The
// person's settings are never opened. No network, no provider.
// Cases:
//   lostModeCountsAsStored       (red before) the line network/mode is gone: a mode was still chosen, and Offline is used
//   refusalNamesLostMode         (red before) the refusal says that the stored mode cannot be read and where to choose it
//   lostModeStopsKeyCheck        (red before) the same for the live check of the Claude key check
//   damagedTextStopsKeyCheck     (red before) a damaged text file stops it for the first and every later reader
//   damagedTextIsOffline         (red before) a damaged text file is never judged by the mode that is left in it
//   nonsenseModeIsOffline        was right before: a text that is no mode is Offline
//   neverChosenStaysAsItWas      was right before: a new installation, and host lists without a mode
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <memory>

#include "midigenesis/qt/netpolicy.h"
#include "../support/mg4379_stores.h"

using namespace mg::qt;
using mgtest::Store4379;

namespace {
NetworkSettings remoteSetup() {
    NetworkSettings n;
    n.mode = NetworkMode::ApprovedRemote;
    n.allowlist = knownProviderEntries();
    return n;
}
NetworkMode judged(const NetworkSettingsSource& source) { return source().value_or(NetworkSettings{}).mode; }
void chooseMode(QSettings& s, NetworkMode m) {
    NetworkSettings n = remoteSetup();
    n.mode = m;
    saveNetworkSettings(s, n);
    s.sync();
}
}  // namespace

class TestMg4379LostNetworkMode : public QObject {
    Q_OBJECT
private slots:
    void lostModeCountsAsStored_data() { Store4379::rows(); }
    void lostModeCountsAsStored() {
        QFETCH(bool, registry);
        Store4379 store(registry);
        for (const NetworkMode m : {NetworkMode::Offline, NetworkMode::LocalOnly, NetworkMode::ApprovedRemote}) {
            chooseMode(*store.open(), m);
            store.lose("network/mode");
            const auto s = store.open();
            QVERIFY2(networkModeStored(*s), "a lost network mode reads as 'never chosen', so Claude Code goes online");
            QVERIFY(loadNetworkSettings(*s).mode == NetworkMode::Offline);
        }
    }
    void refusalNamesLostMode_data() { Store4379::rows(); }
    void refusalNamesLostMode() {
        QFETCH(bool, registry);
        Store4379 store(registry);
        chooseMode(*store.open(), NetworkMode::ApprovedRemote);
        store.lose("network/mode");
        const auto d = evaluateEndpoint("https://api.anthropic.com/v1/messages", loadNetworkSettings(*store.open()));
        QVERIFY(!d.allowed);
        QCOMPARE(d.code, QString("net.offline"));
        QVERIFY2(d.reason.contains("network mode cannot be read") && d.reason.contains("Models > Network mode"), qPrintable(d.reason));
    }
    void lostModeStopsKeyCheck_data() { Store4379::rows(); }
    void lostModeStopsKeyCheck() {
        QFETCH(bool, registry);
        Store4379 store(registry);
        chooseMode(*store.open(), NetworkMode::Offline);
        const auto live = offlineStopsSource([&store] { return store.open(); }, remoteSetup());
        QVERIFY(judged(live) == NetworkMode::Offline);  // stored and readable: stopped, before and after the repair
        store.lose("network/mode");
        QVERIFY2(judged(live) == NetworkMode::Offline, "the key check goes on although the stored Offline was lost");
    }
    void damagedTextStopsKeyCheck_data() {
        QTest::addColumn<QByteArray>("text");
        QTest::newRow("section line without [") << QByteArray("[studio]\nversion=1\n\nnetwork]\nmode=offline\n");
        QTest::newRow("mode line without =") << QByteArray("[network]\nmode\nallowlist=[]\n");
        QTest::newRow("cut off in the mode line") << QByteArray("[studio]\nversion=1\n\n[network]\nmo");
        QTest::newRow("zero bytes") << QByteArray(64, '\0');
    }
    void damagedTextStopsKeyCheck() {
        QFETCH(QByteArray, text);
        QTemporaryDir d;
        const QString file = d.filePath("settings.ini");
        Store4379::write(file, text);
        const auto live = offlineStopsSource(
            [file] { return std::make_unique<QSettings>(file, QSettings::IniFormat); }, remoteSetup());
        for (int reader = 1; reader <= 3; ++reader)
            QVERIFY2(judged(live) == NetworkMode::Offline, qPrintable(QString("reader %1 goes on").arg(reader)));
    }
    void damagedTextIsOffline() {
        QTemporaryDir d;
        const QString file = d.filePath("settings.ini");
        const QByteArray text = "[network]\nmode=remote\nallowlist=[]\n\n[ui]\nthe\n";
        Store4379::write(file, text);
        for (int reader = 1; reader <= 3; ++reader) {
            QSettings s(file, QSettings::IniFormat);
            QVERIFY2(loadNetworkSettings(s).mode == NetworkMode::Offline, qPrintable(QString("reader %1 trusts a damaged file").arg(reader)));
        }
        QCOMPARE(Store4379::read(file), text);  // reading wrote nothing
    }
    void nonsenseModeIsOffline_data() { Store4379::rows(); }
    void nonsenseModeIsOffline() {
        QFETCH(bool, registry);
        Store4379 store(registry);
        const QVariant values[] = {QStringLiteral("turbo"), QString(), 7, QStringList{"remote", "offline"}};
        for (const QVariant& v : values) {
            chooseMode(*store.open(), NetworkMode::ApprovedRemote);
            store.put("network/mode", v);
            const auto s = store.open();
            QVERIFY(networkModeStored(*s));
            QVERIFY(loadNetworkSettings(*s).mode == NetworkMode::Offline);
            QVERIFY(judged(offlineStopsSource([&store] { return store.open(); }, remoteSetup())) == NetworkMode::Offline);
        }
    }
    void neverChosenStaysAsItWas_data() { Store4379::rows(); }
    void neverChosenStaysAsItWas() {
        QFETCH(bool, registry);
        Store4379 store(registry);
        const auto live = offlineStopsSource([&store] { return store.open(); }, remoteSetup());
        QVERIFY(!networkModeStored(*store.open()));
        QVERIFY(judged(live) == NetworkMode::ApprovedRemote);
        saveNetworkLists(*store.open(), remoteSetup());  // hosts entered, no mode picked (MG-4110)
        QVERIFY(!networkModeStored(*store.open()));
        QVERIFY(judged(live) == NetworkMode::ApprovedRemote);
    }
};

MG_QTEST_MAIN(test_mg4379_lost_network_mode, TestMg4379LostNetworkMode)
#include "test_mg4379_lost_network_mode.moc"
