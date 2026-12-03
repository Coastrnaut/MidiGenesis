// Host-independent system preferences (follow-up to MG-535 text size and MG-536 reduced motion). The studio follows
// the Windows text size and "Show animations in Windows" when no choice is stored; tests must not depend on the host.
// - CTest runs every test of the suite with MIDIGENESIS_TEST_SYSTEM_PREFS=neutral (pinned: 100 %, animations on).
// - Pinned and follow modes are checked with injected host values (pure resolution), with the live readings, and on a
//   real studio window: pinned gives the Windows defaults whatever the host says; follow passes the host value through;
//   explicit test injections win in both modes.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
#include "motion_prefs.h"
#include "system_prefs.h"
#include "text_scale.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}
}  // namespace

class TestSystemPrefs : public QObject {
    Q_OBJECT
private slots:
    void cleanup() {
        setSystemPrefsModeForTest(std::nullopt);
        setSystemAnimationsForTest(std::nullopt);
    }
    void suiteRunsPinned();
    void environmentParsing();
    void resolutionWithInjectedHostValues();
    void liveReadingsPerMode();
    void studioPinnedIgnoresHost();
    void studioFollowsInjectedSystem();
    void injectionWinsWhenPinned();
};

void TestSystemPrefs::suiteRunsPinned() {
    if (qEnvironmentVariableIsEmpty(kSystemPrefsEnv)) QSKIP("run outside CTest: no suite-wide pinning in this environment");
    QCOMPARE(qEnvironmentVariable(kSystemPrefsEnv), QString("neutral"));
    QCOMPARE(systemPrefsMode(), SystemPrefsMode::Neutral);
    QCOMPARE(systemTextScalePercent(), 100);
    QVERIFY(systemAnimationsEnabled());
}

void TestSystemPrefs::environmentParsing() {
    const QByteArray saved = qgetenv(kSystemPrefsEnv);
    const bool had = qEnvironmentVariableIsSet(kSystemPrefsEnv);
    const struct {
        const char* value;
        SystemPrefsMode mode;
    } cases[] = {{"neutral", SystemPrefsMode::Neutral}, {" Neutral ", SystemPrefsMode::Neutral}, {"follow", SystemPrefsMode::Follow},
                 {"", SystemPrefsMode::Follow},           {"yes", SystemPrefsMode::Follow}};
    for (const auto& c : cases) {
        qputenv(kSystemPrefsEnv, c.value);
        QCOMPARE(systemPrefsMode(), c.mode);
    }
    qunsetenv(kSystemPrefsEnv);
    QCOMPARE(systemPrefsMode(), SystemPrefsMode::Follow);  // the application follows the host
    qputenv(kSystemPrefsEnv, "neutral");
    setSystemPrefsModeForTest(SystemPrefsMode::Follow);  // an explicit test choice beats the environment
    QCOMPARE(systemPrefsMode(), SystemPrefsMode::Follow);
    if (had) qputenv(kSystemPrefsEnv, saved);
    else qunsetenv(kSystemPrefsEnv);
}

void TestSystemPrefs::resolutionWithInjectedHostValues() {
    static_assert(kNeutralTextScale == 100 && kNeutralAnimations, "Windows defaults");
    for (int host : {100, 125, 150, 175, 200, 225}) {
        QCOMPARE(resolveTextScale(SystemPrefsMode::Neutral, host), 100);
        QCOMPARE(resolveTextScale(SystemPrefsMode::Follow, host), host);
    }
    for (bool host : {false, true}) {
        QCOMPARE(resolveAnimations(SystemPrefsMode::Neutral, host), true);
        QCOMPARE(resolveAnimations(SystemPrefsMode::Follow, host), host);
    }
}

void TestSystemPrefs::liveReadingsPerMode() {
    setSystemPrefsModeForTest(SystemPrefsMode::Neutral);
    QCOMPARE(systemTextScalePercent(), 100);
    QVERIFY(systemAnimationsEnabled());
    setSystemPrefsModeForTest(SystemPrefsMode::Follow);
    QCOMPARE(systemTextScalePercent(), hostTextScalePercent());
    QCOMPARE(systemAnimationsEnabled(), hostAnimationsEnabled());
    const int host = hostTextScalePercent();
    QVERIFY(host >= kMinTextScale && host <= kMaxTextScale);
    qInfo("host text size %d %%, host animations %s (reported, not asserted)", host, hostAnimationsEnabled() ? "on" : "off");
}

void TestSystemPrefs::studioPinnedIgnoresHost() {
    setSystemPrefsModeForTest(SystemPrefsMode::Neutral);
    QTemporaryDir d;
    const QFont before = QApplication::font();
    {
        MainWindow w(opts(d));
        QCOMPARE(w.textScale()->preference(), kTextScaleFollowSystem);
        QCOMPARE(w.textScale()->effectivePercent(), 100);
        QCOMPARE(QApplication::font().pointSizeF(), w.textScale()->baseFont().pointSizeF());
        QVERIFY(!w.reducedMotion());
        QVERIFY(!w.findChild<QAction*>("actionReducedMotion")->isChecked());
    }
    QCOMPARE(QApplication::font(), before);
}

void TestSystemPrefs::studioFollowsInjectedSystem() {
    setSystemPrefsModeForTest(SystemPrefsMode::Follow);
    setSystemAnimationsForTest(false);  // a host with "Show animations in Windows" off
    QTemporaryDir d;
    {
        MainWindow w(opts(d));
        QVERIFY(w.reducedMotion());
        QVERIFY(w.findChild<QAction*>("actionReducedMotion")->isChecked());
        w.textScale()->setSystemPercentForTest(175);  // a host at 175 %
        QCOMPARE(w.textScale()->effectivePercent(), 175);
        QCOMPARE(QApplication::font().pointSizeF(), w.textScale()->baseFont().pointSizeF() * 1.75);
    }
    setSystemAnimationsForTest(true);
    {
        MainWindow w(opts(d));
        QVERIFY(!w.reducedMotion());
    }
}

void TestSystemPrefs::injectionWinsWhenPinned() {
    setSystemPrefsModeForTest(SystemPrefsMode::Neutral);
    setSystemAnimationsForTest(false);
    QVERIFY(!systemAnimationsEnabled());
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(w.reducedMotion());
    w.textScale()->setSystemPercentForTest(150);
    QCOMPARE(w.textScale()->effectivePercent(), 150);
}

MG_QTEST_MAIN(test_system_prefs, TestSystemPrefs)
#include "test_system_prefs.moc"
