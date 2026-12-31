// MG-4968 test_mg4968_answer_source_window: the Develop idea panel does not take, or offer to place again, an answer whose source bars were
// rewritten. Offscreen, no provider, no network. The Lead plays C4 F4 B4 in bar 1; the answer for bar 3 waits.
//   changed: bar 1 is rewritten, then Accept -> the reason names the bar, no "Prepare it on the current song", the song has no answer; "Make a new
//     proposal" answers the new notes.
//   promotionNamesTheBars: the text of the promotion question and report names the changed bars.
//   elsewhere: another bar gets a note, then Accept -> the offer appears as before and the answer can be placed and accepted.
// Planted fault: the panel does not pass the source bars on -> the offer appears for the old answer.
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
#include "midigenesis/workspace/changed_since_draft.h"
#include "promotion_notice.h"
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

Composition song() {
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

class TestMg4968AnswerSourceWindow : public QObject {
    Q_OBJECT

    struct Window {
        QTemporaryDir dir;
        MainWindow w{opts(dir)};
        DevelopIdeaPanel* panel = nullptr;
        QSpinBox *from = nullptr, *to = nullptr, *at = nullptr, *interval = nullptr;
        QPushButton* answer = nullptr;
        bool open() {
            w.show();
            if (!QTest::qWaitForWindowExposed(&w)) return false;
            w.activateWindow();
            if (!QTest::qWaitForWindowActive(&w)) return false;
            if (!w.document()->apply(QStringLiteral("song"), [](Composition& c) { c = song(); return okStatus(); })) return false;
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
    // The window's promotion question and report say it in the same words as the commands.
    void promotionNamesTheBars() {
        ws::ChangedSinceDraft changed;
        QVERIFY(changedSinceDraftText(changed).isEmpty());
        changed.answer = "the answer was made from bar 1 of \"Lead\", and bar 1 has changed since";
        QCOMPARE(changedSinceDraftText(changed), QStringLiteral("The answer was made from bar 1 of \"Lead\", and bar 1 has changed since."));
        QCOMPARE(changedSinceDraftText(changed), QString::fromStdString(ws::changedSinceDraftSentences(changed).front()));
    }
    void changedSource_data() {
        QTest::addColumn<int>("bar");
        QTest::newRow("the source bar") << 1;
        QTest::newRow("another bar") << 2;
    }
    void changedSource() {
        QFETCH(int, bar);
        Window win;
        QVERIFY(win.open());
        StudioDocument* doc = win.w.document();
        QVERIFY(type(win.from, 1));
        QVERIFY(type(win.to, 1));
        QVERIFY(type(win.at, 3));
        QVERIFY(type(win.interval, 5));
        QVERIFY(press(win.answer));
        QCOMPARE(win.panel->proposalState(), QStringLiteral("pending"));
        QVERIFY(doc->apply(QStringLiteral("by hand"), [bar](Composition& c) {
            if (bar == 1) {
                for (Note& n : c.tracks[0].notes) n.pitch = 62;
            } else {
                Note n = c.tracks[0].notes[0];
                n.id = c.allocateId();
                n.start = 1920;
                c.tracks[0].notes.push_back(n);
            }
            return okStatus();
        }));
        const std::vector<int> before = pitchesFrom(doc->comp(), 2 * 1920);
        QVERIFY(!win.panel->acceptProposal());
        QCOMPARE(pitchesFrom(doc->comp(), 2 * 1920), before);
        const QString why = win.panel->statusLabel()->text();
        const bool source = bar == 1;
        QVERIFY2(why.contains(QStringLiteral("The answer was made from bar 1 of \"Lead\", and bar 1 has changed since.")) == source, qPrintable(why));
        QVERIFY2(why.contains(QStringLiteral("prepare the same part on the current song")) != source, qPrintable(why));
        QCOMPARE(!win.panel->reapplyButton()->isHidden(), !source);
        QVERIFY(!win.panel->reproposeButton()->isHidden());
        if (source) {
            QVERIFY(!win.panel->reapply());
            QVERIFY(win.panel->repropose());
        } else {
            QVERIFY(win.panel->reapply());
        }
        QVERIFY2(win.panel->acceptProposal(), qPrintable(win.panel->statusLabel()->text()));
        QCOMPARE(pitchesFrom(doc->comp(), 2 * 1920), source ? (std::vector<int>{67, 67, 67}) : (std::vector<int>{65, 70, 76}));
    }
};

MG_QTEST_MAIN(test_mg4968_answer_source_window, TestMg4968AnswerSourceWindow)
#include "test_mg4968_answer_source_window.moc"
