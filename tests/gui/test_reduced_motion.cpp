// MG-536 reduced motion (offscreen): without a studio preference the window follows the Windows animation setting
// (replaced by a test value); View > Reduce motion turns off all 6 Qt widget effects and dock animation and is stored
// at once (a new window keeps it without Save layout); View > Follow playhead sets the Studio 2.0 shared playhead's
// follow and every layered roll's follow and is stored at once; neither window runs an animation,
// an indeterminate busy indicator or an animated image, so no task feedback depends on motion. Flags and objects are
// checked; nobody judged how motion feels.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
#include "motion_prefs.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& shell = QString()) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}
}  // namespace

class TestReducedMotion : public QObject {
    Q_OBJECT
private slots:
    void cleanup() { setSystemAnimationsForTest(std::nullopt); }
    void followsWindowsWithoutPreference();
    void reduceMotionPersistsWithoutSaveLayout();
    void followPlayheadIsAChoice();
    void noRequiredAnimation();
};

void TestReducedMotion::followsWindowsWithoutPreference() {
    static_assert(std::size(kMotionEffects) == 6, "menu, fade menu, combo, tooltip, fade tooltip, tool box");
    QTemporaryDir d;
    setSystemAnimationsForTest(false);  // "Show animations in Windows" off
    {
        MainWindow w(opts(d));
        QVERIFY(w.reducedMotion());
        QVERIFY(enabledMotionEffects().isEmpty());
        QVERIFY(!w.isAnimated());
        QVERIFY(w.findChild<QAction*>("actionReducedMotion")->isChecked());
    }
    setSystemAnimationsForTest(true);
    {
        MainWindow w(opts(d));
        QVERIFY(!w.reducedMotion());
        QCOMPARE(enabledMotionEffects().size(), 6);
        QVERIFY(w.isAnimated());
    }
}

void TestReducedMotion::reduceMotionPersistsWithoutSaveLayout() {
    QTemporaryDir d;
    setSystemAnimationsForTest(true);
    {
        MainWindow w(opts(d));
        QVERIFY(!w.reducedMotion());
        w.findChild<QAction*>("actionReducedMotion")->trigger();  // the menu path; no Save layout
        QVERIFY(w.reducedMotion());
        QVERIFY(enabledMotionEffects().isEmpty());
    }
    setSystemAnimationsForTest(true);  // Windows allows motion, the person's choice wins
    {
        MainWindow w(opts(d));
        QVERIFY(w.reducedMotion());
        QVERIFY(!w.isAnimated());
        w.findChild<QAction*>("actionReducedMotion")->trigger();  // off again: all effects return
        QVERIFY(!w.reducedMotion());
        QCOMPARE(enabledMotionEffects().size(), 6);
    }
    setSystemAnimationsForTest(false);  // Windows says off, the stored "off" choice still wins
    {
        MainWindow w(opts(d));
        QVERIFY(!w.reducedMotion());
    }
}

void TestReducedMotion::followPlayheadIsAChoice() {
    QTemporaryDir d;
    {
        MainWindow w(opts(d, QStringLiteral("studio2")));
        QVERIFY(w.studioShell());
        auto* follow = w.findChild<QAction*>("actionFollowPlayhead");
        QVERIFY(follow && follow->isCheckable() && follow->isChecked());  // default on
        QVERIFY(w.studioShell()->playhead().follow());
        const auto rolls = w.findChildren<LayeredRollWidget*>();
        QVERIFY(!rolls.isEmpty());
        follow->trigger();
        QVERIFY(!w.followPlayhead());
        QVERIFY(!w.studioShell()->playhead().follow());
        for (auto* r : rolls) QVERIFY(!r->followController().enabled());
    }
    {
        MainWindow w(opts(d, QStringLiteral("studio2")));  // stored at once
        QVERIFY(!w.followPlayhead());
        QVERIFY(!w.studioShell()->playhead().follow());
        for (auto* r : w.findChildren<LayeredRollWidget*>()) QVERIFY(!r->followController().enabled());
        w.findChild<QAction*>("actionFollowPlayhead")->trigger();
        QVERIFY(w.followPlayhead());
        QVERIFY(w.studioShell()->playhead().follow());
        for (auto* r : w.findChildren<LayeredRollWidget*>()) QVERIFY(r->followController().enabled());
    }
    {
        MainWindow w(opts(d));  // the classic window has the command too (no shell: nothing else to change)
        QVERIFY(w.followPlayhead());
    }
}

void TestReducedMotion::noRequiredAnimation() {
    for (const QString& shell : {QString(), QStringLiteral("studio2")}) {
        QTemporaryDir d;
        MainWindow w(opts(d, shell));
        w.show();
        QApplication::processEvents();
        const QStringList found = animationFindings(&w);
        QVERIFY2(found.isEmpty(), qPrintable(shell + QStringLiteral(": ") + found.join(QStringLiteral("; "))));
    }
    // Planted negatives are reported.
    QWidget root;
    auto* busy = new QProgressBar(&root);
    busy->setObjectName("busy");
    busy->setRange(0, 0);  // indeterminate: motion without text
    auto* anim = new QPropertyAnimation(busy, "pos", &root);
    anim->setObjectName("slide");
    anim->setDuration(60000);
    anim->setStartValue(QPoint(0, 0));
    anim->setEndValue(QPoint(100, 0));
    anim->start();  // running: motion on screen
    const QStringList found = animationFindings(&root);
    QCOMPARE(found.size(), 2);
    QVERIFY(found.join(QLatin1Char(' ')).contains(QStringLiteral("busy")));
    QVERIFY(found.join(QLatin1Char(' ')).contains(QStringLiteral("slide")));
}

MG_QTEST_MAIN(test_reduced_motion, TestReducedMotion)
#include "test_reduced_motion.moc"
