// MG-4151 test_mg4151_motif_answer_window: the studio window's Develop idea panel answers a motif (specs/4151-*).
// Offscreen, key events only, no provider, no network.
//   1. A song in C major whose Lead plays C4 F4 B4 in bar 1: the answer controls are set with the keyboard (bar 1 to 1,
//      at bar 3, 5 semitones) and Answer motif is pressed -> a pending proposal, the song unchanged, the relation report
//      with a warning naming the note outside C major; Accept puts F4 A#4 E5 in bar 3.
//   2. The answer bars hold a locked note -> "No answer:" naming the lock, no proposal; empty source bars -> "No answer:"
//      naming the bars.
//   3. Every new control has its accessible name and is reached with Tab.
// Planted fault: the button not connected (or the panel slot gone) -> no pending proposal and this test fails.
#include "mg_test_main.h"
#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <vector>

#include "develop_idea_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}

QWidget* focus() { return QApplication::focusWidget(); }

int tabTo(QWidget* target) {
    for (int i = 0; i < 160; ++i) {
        if (focus() == target) return i;
        QTest::keyClick(focus(), Qt::Key_Tab);
    }
    return focus() == target ? 160 : -1;
}

bool press(QWidget* b) {
    if (tabTo(b) < 0) return false;
    QTest::keyClick(focus(), Qt::Key_Space);
    return true;
}

bool type(QSpinBox* box, int value) {
    if (tabTo(box) < 0) return false;
    QTest::keyClick(focus(), Qt::Key_A, Qt::ControlModifier);
    QTest::keyClicks(focus(), QString::number(value));
    QTest::keyClick(focus(), Qt::Key_Return);
    return box->value() == value;
}

Composition song(bool lockedAnswerNote) {
    Composition c;
    c.title = "answer";
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    const int pitches[] = {60, 65, 71};
    for (int i = 0; i < 3; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 480;
        n.pitch = pitches[i];
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    if (lockedAnswerNote) {
        Note n;
        n.id = c.allocateId();
        n.start = 2 * 1920 + 960;
        n.duration = 240;
        n.pitch = 67;
        n.velocity = 80;
        n.locked = true;
        lead.notes.push_back(n);
    }
    c.tracks.push_back(lead);
    return c;
}

std::vector<int> pitchesFrom(const Composition& c, Tick from) {
    std::vector<int> out;
    for (const auto& n : c.tracks[0].notes)
        if (n.start >= from) out.push_back(n.pitch);
    std::sort(out.begin(), out.end());
    return out;
}
}  // namespace

class TestMg4151MotifAnswerWindow : public QObject {
    Q_OBJECT

    struct Window {
        QTemporaryDir dir;
        MainWindow w{opts(dir)};
        DevelopIdeaPanel* panel = nullptr;
        QSpinBox *from = nullptr, *to = nullptr, *at = nullptr, *interval = nullptr;
        QPushButton* answer = nullptr;
        bool open(bool locked) {
            w.show();
            if (!QTest::qWaitForWindowExposed(&w)) return false;
            w.activateWindow();
            if (!QTest::qWaitForWindowActive(&w)) return false;
            if (!w.document()->apply(QStringLiteral("song"), [locked](Composition& c) { c = song(locked); return okStatus(); })) return false;
            panel = w.studioShell()->developIdeaPanel();
            from = panel->findChild<QSpinBox*>("developAnswerFrom");
            to = panel->findChild<QSpinBox*>("developAnswerTo");
            at = panel->findChild<QSpinBox*>("developAnswerAt");
            interval = panel->findChild<QSpinBox*>("developAnswerInterval");
            answer = panel->findChild<QPushButton*>("developAnswer");
            return from && to && at && interval && answer;
        }
    };

private slots:
    void answerFromTheWindow() {
        Window win;
        QVERIFY(win.open(false));
        StudioDocument* doc = win.w.document();
        const QString before = doc->revisionToken();
        QVERIFY(type(win.from, 1));
        QVERIFY(type(win.to, 1));
        QVERIFY(type(win.at, 3));
        QVERIFY(type(win.interval, 5));
        QVERIFY(press(win.answer));
        QVERIFY2(win.panel->proposalState() == QStringLiteral("pending"), qPrintable(win.panel->statusLabel()->text()));
        QCOMPARE(doc->revisionToken(), before);
        QCOMPARE(pitchesFrom(doc->comp(), 1920), std::vector<int>{});
        const QString report = win.panel->answerReportLabel()->text();
        QVERIFY2(report.startsWith("relation: real +5") && report.contains("warning: ") && report.contains("outside C major"), qPrintable(report));
        QVERIFY(press(win.panel->acceptButton()));
        QCOMPARE(pitchesFrom(doc->comp(), 1920), (std::vector<int>{65, 70, 76}));
    }
    void refusalsWithTheReason() {
        Window locked;
        QVERIFY(locked.open(true));
        QVERIFY(press(locked.answer));
        QCOMPARE(locked.panel->proposalState(), QStringLiteral("none"));
        const QString why = locked.panel->statusLabel()->text();
        QVERIFY2(why.startsWith("No answer:") && why.contains("has a locked note in bar 3"), qPrintable(why));
        QVERIFY(type(locked.from, 2));
        QVERIFY(type(locked.to, 2));
        QVERIFY(type(locked.at, 4));
        QVERIFY(press(locked.answer));
        QCOMPARE(locked.panel->proposalState(), QStringLiteral("none"));
        const QString empty = locked.panel->statusLabel()->text();
        QVERIFY2(empty.startsWith("No answer:") && empty.contains("starts in bar 2"), qPrintable(empty));
    }
    void controlsNamedAndReached() {
        Window win;
        QVERIFY(win.open(false));
        for (QWidget* x : std::vector<QWidget*>{win.from, win.to, win.at, win.interval, win.answer}) {
            QVERIFY2(!x->accessibleName().isEmpty(), qPrintable(x->objectName()));
            // The description says what the field does, not only its name (test_round4_accessibility_gate).
            QVERIFY2(!x->accessibleDescription().isEmpty() && x->accessibleDescription() != x->accessibleName(), qPrintable(x->objectName()));
            QVERIFY2(tabTo(x) >= 0, qPrintable(x->objectName()));
        }
        // A label speaks its own text (exposeLabelText): its name moves to the description.
        QWidget* report = win.panel->answerReportLabel();
        QVERIFY2(!report->accessibleDescription().isEmpty(), qPrintable(report->objectName()));
        QVERIFY2(tabTo(report) >= 0, qPrintable(report->objectName()));
    }
};

MG_QTEST_MAIN(test_mg4151_motif_answer_window, TestMg4151MotifAnswerWindow)
#include "test_mg4151_motif_answer_window.moc"
