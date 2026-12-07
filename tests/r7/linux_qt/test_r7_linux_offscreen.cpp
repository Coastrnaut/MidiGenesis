// MG-991 gui.r7_linux_offscreen: the studio window starts and closes on the offscreen platform in both shells (classic
// and Studio 2.0), with settings, journal and library in a temporary folder, an in-memory credential store (never the
// platform key store), mock MIDI ports and no audio device. Off Windows the system-preference readings are the neutral
// values (text size 100 %, animations on) and the piano-roll remote-session check answers "not remote"; on Windows the
// existing readings are only required to be in range (the machine decides them). Runs the same on Windows and Linux.
#include "mg_test_main.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QtTest>

#include <map>
#include <memory>
#include <optional>

#include "mainwindow.h"
#include "pianoroll_accel.h"
#include "system_prefs.h"

using namespace mg;
using namespace mg::gui;

namespace {
class MemoryStore : public qt::CredentialStore {  // test credential store: never the platform key store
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

MainWindow::Options opts(QTemporaryDir& d, const QString& shell, const std::shared_ptr<MemoryStore>& store) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = store;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    o.shell = shell;
    return o;
}
}  // namespace

class TestR7LinuxOffscreen : public QObject {
    Q_OBJECT
private slots:
    void offscreenPlatform() { QCOMPARE(QGuiApplication::platformName(), QStringLiteral("offscreen")); }

    void bothShellsOpenAndClose_data() {
        QTest::addColumn<QString>("shell");
        QTest::newRow("classic") << QString();
        QTest::newRow("studio2") << QStringLiteral("studio2");
    }
    void bothShellsOpenAndClose() {
        QFETCH(QString, shell);
        QElapsedTimer clock;
        clock.start();
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto store = std::make_shared<MemoryStore>();
        {
            MainWindow w(opts(dir, shell, store));
            w.show();
            QVERIFY(QTest::qWaitForWindowExposed(&w));
            QApplication::processEvents();
            QVERIFY(w.isVisible());
            QVERIFY(!w.windowTitle().isEmpty());
            QVERIFY(w.close());
            QApplication::processEvents();
            QVERIFY(!w.isVisible());
        }
        QVERIFY(store->items.empty());  // nothing was written to the key store
        QVERIFY2(clock.elapsed() < 60000, qPrintable(QString::number(clock.elapsed())));
    }

    void systemPreferencesAndRollProbe() {
        const int scale = hostTextScalePercent();
        const bool animations = hostAnimationsEnabled();
#ifdef Q_OS_WIN
        QVERIFY(scale >= 100 && scale <= 225);
        Q_UNUSED(animations);
#else
        QCOMPARE(scale, kNeutralTextScale);
        QCOMPARE(animations, kNeutralAnimations);
        QVERIFY(!isRemoteSessionNow());
#endif
        QCOMPARE(resolveTextScale(SystemPrefsMode::Neutral, 175), kNeutralTextScale);
        QCOMPARE(resolveAnimations(SystemPrefsMode::Neutral, false), kNeutralAnimations);
        const auto probe = probeRendering(true);
        QCOMPARE(probe.remoteSession, isRemoteSession());
        QVERIFY(!describeProbe(probe).isEmpty());
    }
};

MG_QTEST_MAIN(test_r7_linux_offscreen, TestR7LinuxOffscreen)
#include "test_r7_linux_offscreen.moc"
