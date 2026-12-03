// MG-541 accessibility gate (automated part) in both shells of the studio (classic, Studio 2.0):
// - keyboard traps: every visible, enabled, Tab-focusable control of the window (each tabbed dock raised; in the Studio
//   2.0 shell each workspace page shown) is focused and must lose focus on Tab and on Shift+Tab;
// - Space: every visible, enabled, focusable button accepts the Space shortcut override when focused, so Space presses
//   the button instead of running Play/Pause; with focus on a non-button Space still runs Play/Pause;
// - names: the MG-529 naming scan reports no defect on any scanned surface;
// - colour-only status: the MG-532 cue audit finds no pair of states told apart by colour alone in light, dark and high
//   contrast; contrast: every MG-533 token audit row passes in the three themes.
// Automated evidence about the software only; the owner walkthrough (MG-540) is not performed here.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QKeyEvent>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "button_space_guard.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/presentation.h"
#include "midigenesis/timeline/cues.h"
#include "studio_shell.h"
#include "theme_palette.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& shell) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    return o;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
QString path(QWidget* w) {
    QStringList parts;
    for (QWidget* p = w; p && !p->isWindow(); p = p->parentWidget())
        if (!p->objectName().isEmpty()) parts.prepend(p->objectName());
    if (parts.isEmpty()) parts << QString::fromLatin1(w->metaObject()->className());
    return parts.join('/');
}
bool tabFocusable(QWidget* c, QWidget* window) {
    return c->window() == window && c->isVisibleTo(window) && c->isEnabled() && (c->focusPolicy() & Qt::TabFocus) &&
           !c->focusProxy();
}

struct Counts {
    int controls = 0, traps = 0, buttons = 0, spaceMissing = 0, naming = 0;
    QStringList findings;
};

void scanSurface(MainWindow& w, const QString& surface, Counts& n, QSet<QWidget*>& seen) {
    for (QWidget* c : w.findChildren<QWidget*>()) {
        if (seen.contains(c) || !tabFocusable(c, &w)) continue;
        seen.insert(c);
        ++n.controls;
        c->setFocus(Qt::TabFocusReason);
        settle();
        if (QApplication::focusWidget() != c) continue;  // not focusable after all (e.g. hidden by layout)
        QTest::keyClick(c, Qt::Key_Tab);
        const bool tabLeft = QApplication::focusWidget() != c;
        c->setFocus(Qt::TabFocusReason);
        QTest::keyClick(c, Qt::Key_Backtab, Qt::ShiftModifier);
        const bool backLeft = QApplication::focusWidget() != c;
        if (!tabLeft || !backLeft) {
            ++n.traps;
            n.findings << QStringLiteral("trap %1: %2 (%3)").arg(surface, path(c), !tabLeft ? "Tab" : "Shift+Tab");
        }
        if (auto* b = qobject_cast<QAbstractButton*>(c)) {
            ++n.buttons;
            c->setFocus(Qt::TabFocusReason);
            QKeyEvent over(QEvent::ShortcutOverride, Qt::Key_Space, Qt::NoModifier, QStringLiteral(" "));
            over.ignore();
            QApplication::sendEvent(b, &over);
            if (!over.isAccepted()) {
                ++n.spaceMissing;
                n.findings << QStringLiteral("space %1: %2").arg(surface, path(c));
            }
        }
    }
    for (const auto& d : namingDefects(&w)) {
        ++n.naming;
        n.findings << QStringLiteral("naming %1: %2 %3 '%4'").arg(surface, d.rule, d.path, d.name);
    }
}

Counts scanShell(const QString& shell) {
    QTemporaryDir d;
    MainWindow w(opts(d, shell));
    w.resize(1400, 900);
    w.show();
    w.activateWindow();
    if (!QTest::qWaitForWindowActive(&w)) qWarning("window not active");
    Composition c;
    c.title = "Gate";
    c.tracks.resize(3);
    for (int t = 0; t < 3; ++t) {
        c.tracks[t].name = "Track " + std::to_string(t + 1);
        Note note;
        note.start = 480 * t;
        note.duration = 480;
        note.pitch = 60 + t * 4;
        c.tracks[t].notes.push_back(note);
    }
    w.document()->setComposition(c, QStringLiteral("Gate song"));
    settle();
    Counts n;
    QSet<QWidget*> seen;
    const QString shellName = shell.isEmpty() ? QStringLiteral("classic") : shell;
    // One layout state: the visible surface, then each visible tabbed dock raised in turn.
    auto scanLayout = [&](const QString& state) {
        settle();
        scanSurface(w, QStringLiteral("%1/%2").arg(shellName, state), n, seen);
        for (QDockWidget* dock : w.findChildren<QDockWidget*>()) {
            if (!dock->isVisible() || w.tabifiedDockWidgets(dock).isEmpty()) continue;
            dock->raise();
            settle();
            scanSurface(w, QStringLiteral("%1/%2/%3").arg(shellName, state, dock->objectName()), n, seen);
        }
    };
    if (StudioShell* s = w.studioShell()) {
        // Both levels (AI-first and Professional) and every workspace page of each.
        for (int level = 0; level < 2; ++level) {
            if (level == 1) w.findChild<QAction*>(QStringLiteral("actionToggleLevel"))->trigger();
            for (auto ws : shell::kWorkspaces) {
                (void)s->switchTo(ws, shell::CommandSource::Script);
                scanLayout(QStringLiteral("level %1 page %2").arg(level).arg(int(ws)));
            }
        }
    } else {
        scanLayout(QStringLiteral("window"));
    }
    // Space keeps Play/Pause when focus is not on a button.
    w.findChild<QAction*>(QStringLiteral("actionStop"))->trigger();
    QKeyEvent over(QEvent::ShortcutOverride, Qt::Key_Space, Qt::NoModifier, QStringLiteral(" "));
    over.ignore();
    QApplication::sendEvent(&w, &over);
    if (over.isAccepted()) n.findings << QStringLiteral("space: the window itself swallowed Space");
    w.setFocus();
    QTest::keyClick(&w, Qt::Key_Space);
    if (!w.transport()->isPlaying()) n.findings << QStringLiteral("space: Play/Pause did not run from a non-button");
    w.findChild<QAction*>(QStringLiteral("actionStop"))->trigger();
    return n;
}
}  // namespace

class TestAccessibilityGate : public QObject {
    Q_OBJECT
private slots:
    void classicShell();
    void studio2Shell();
    void themesHaveNoColourOnlyStatusOrLowContrast();
    void guardOnlyTakesSpaceForFocusedButtons();
};

void TestAccessibilityGate::classicShell() {
    const Counts n = scanShell(QString());
    qInfo("classic: %d controls, %d traps, %d buttons, %d without Space, %d naming defects", n.controls, n.traps, n.buttons,
          n.spaceMissing, n.naming);
    QVERIFY2(n.findings.isEmpty(), qPrintable(n.findings.join('\n')));
    QVERIFY(n.controls > 100);
}

void TestAccessibilityGate::studio2Shell() {
    const Counts n = scanShell(QStringLiteral("studio2"));
    qInfo("studio2: %d controls, %d traps, %d buttons, %d without Space, %d naming defects", n.controls, n.traps, n.buttons,
          n.spaceMissing, n.naming);
    QVERIFY2(n.findings.isEmpty(), qPrintable(n.findings.join('\n')));
    QVERIFY(n.controls > 100);
}

void TestAccessibilityGate::themesHaveNoColourOnlyStatusOrLowContrast() {
    const auto& pal = roll::TrackPalette::builtin();
    const struct {
        roll::Theme theme;
        const char* name;
    } themes[] = {{roll::Theme::Light, "light"}, {roll::Theme::Dark, "dark"}, {roll::Theme::HighContrast, "high-contrast"}};
    for (const auto& t : themes) {
        const auto cat = tl::cueCatalog(pal, t.theme);
        const auto defects = tl::cueDefects(cat);
        QVERIFY2(defects.empty(), qPrintable(QStringLiteral("%1: %2 colour-only pairs").arg(t.name).arg(defects.size())));
        const auto rows = contrastAudit(tokenPalette(QString::fromLatin1(t.name)), QString::fromLatin1(t.name));
        int failing = 0;
        for (const auto& r : rows)
            if (r.kind != QStringLiteral("exempt") && !r.pass) ++failing;
        QVERIFY2(failing == 0, qPrintable(QStringLiteral("%1: %2 failing contrast rows").arg(t.name).arg(failing)));
        qInfo("%s: %d cue states, 0 colour-only pairs; %d contrast rows, 0 failing", t.name, int(cat.size()), int(rows.size()));
    }
}

void TestAccessibilityGate::guardOnlyTakesSpaceForFocusedButtons() {
    QTemporaryDir d;
    MainWindow w(opts(d, QString()));
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    QAbstractButton* b = nullptr;
    for (QAbstractButton* c : w.findChildren<QAbstractButton*>())
        if (tabFocusable(c, &w)) { b = c; break; }
    QVERIFY(b);
    QVERIFY(!ButtonSpaceGuard::wantsSpace(b, Qt::Key_Space, Qt::NoModifier));  // not focused yet
    b->setFocus(Qt::TabFocusReason);
    settle();
    QVERIFY(ButtonSpaceGuard::wantsSpace(b, Qt::Key_Space, Qt::NoModifier));
    QVERIFY(!ButtonSpaceGuard::wantsSpace(b, Qt::Key_Space, Qt::ControlModifier));  // Ctrl+Space stays a shortcut
    QVERIFY(!ButtonSpaceGuard::wantsSpace(b, Qt::Key_Return, Qt::NoModifier));
    b->setEnabled(false);
    QVERIFY(!ButtonSpaceGuard::wantsSpace(b, Qt::Key_Space, Qt::NoModifier));
}

MG_QTEST_MAIN(test_accessibility_gate, TestAccessibilityGate)
#include "test_accessibility_gate.moc"
