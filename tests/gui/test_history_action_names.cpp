// MG-3815 (CAP-0614, backlog.cap_0614.ac04_show_history_action_distinctly): the history actions of the Edit menu share no
// name and no keys, and Undo, Redo and Restore version each say what they do to the versions. Undo and Restore version,
// both used by their keys, bring back exactly the version before the last change; each adds one version with its own
// reason and every earlier version stays. No provider here.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "command_palette.h"
#include "document.h"
#include "keymap.h"
#include "mainwindow.h"
#include "midigenesis/workspace/document_bridge.h"
#include "shortcut_help.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Names";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
MainWindow::Options opts(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.workspaceDir = d.filePath("song.mgworkspace");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
QString hash(MainWindow& w) { return QString::fromStdString(w.document()->bridge()->head().token.contentHash); }
QString plain(const QAction* a) { return a->text().remove(QLatin1Char('&')); }

// Presses the keys of `a` in the window. A closed dialog leaves it inactive offscreen; a focused text field would keep
// Ctrl+Z for its text.
bool press(MainWindow& w, const QAction* a) {
    w.activateWindow();
    if (!QTest::qWaitForWindowActive(&w)) return false;
    w.setFocus();
    QTest::keySequence(&w, a->shortcut());
    return true;
}

// Answers the version list with the entry `revision` and the question with `yes`; counts both.
struct Answers {
    int lists = 0, questions = 0;
    QTimer timer;
    Answers(MainWindow& w, QString revision, bool yes) {
        QObject::connect(&timer, &QTimer::timeout, &w, [this, &w, revision, yes] {
            QWidget* top = QApplication::activeModalWidget();
            if (auto* list = qobject_cast<QInputDialog*>(top)) {
                ++lists;
                for (const auto& e : w.document()->historyEntries())
                    if (e.revision == revision) list->setTextValue(e.text);
                list->accept();
            } else if (auto* box = qobject_cast<QMessageBox*>(top)) {
                ++questions;
                box->button(yes ? QMessageBox::Yes : QMessageBox::No)->click();
            }
        });
        timer.start(20);
    }
};
}  // namespace

class TestHistoryActionNames : public QObject {
    Q_OBJECT
private slots:
    void distinctNamesSameVersion();
};

void TestHistoryActionNames::distinctNamesSameVersion() {
    QTemporaryDir dir;
    MainWindow w(opts(dir));
    QVERIFY(w.document()->attached());
    w.show();
    w.activateWindow();

    // US1: names, keys and descriptions.
    QSet<QString> names, keys, tips;
    for (const char* id : {"actionUndo", "actionRedo", "actionRestoreVersion", "actionSwitchBranch", "actionSearchHistory"}) {
        auto* a = w.findChild<QAction*>(id);
        QVERIFY2(a, id);
        QVERIFY2(!a->shortcut().isEmpty(), id);
        QVERIFY2(!names.contains(plain(a)), id);
        QVERIFY2(!keys.contains(a->shortcut().toString()), id);
        names.insert(plain(a));
        keys.insert(a->shortcut().toString());
    }
    auto* undo = w.findChild<QAction*>("actionUndo");
    auto* restore = w.findChild<QAction*>("actionRestoreVersion");
    for (const QAction* a : {static_cast<const QAction*>(undo), static_cast<const QAction*>(w.findChild<QAction*>("actionRedo")), static_cast<const QAction*>(restore)}) {
        QVERIFY(!a->statusTip().isEmpty() && a->toolTip() == a->statusTip() && !tips.contains(a->statusTip()));
        tips.insert(a->statusTip());
    }
    QCOMPARE(restore->shortcut(), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_R));
    QStringList owners;
    for (const KeyBinding& b : w.keyActionMap()->bindings())
        if (b.key == restore->shortcut()) owners << b.id;
    QCOMPARE(owners, QStringList{"actionRestoreVersion"});
    QString undoRow, restoreRow;
    for (const KeyReferenceRow& r : keyReferenceRows(*w.keyActionMap())) {
        if (r.id == "actionUndo") undoRow = r.command + "|" + r.keys;
        if (r.id == "actionRestoreVersion") restoreRow = r.command + "|" + r.keys;
    }
    QVERIFY2(undoRow.startsWith("Undo|") && restoreRow.startsWith("Restore version") && !restoreRow.endsWith("|"), qPrintable(undoRow + " / " + restoreRow));
    std::string undoLabel, restoreLabel;
    for (const auto& e : paletteEntries(w)) {
        if (e.id == "actionUndo") undoLabel = e.label;
        if (e.id == "actionRestoreVersion") restoreLabel = e.label;
    }
    QVERIFY(!undoLabel.empty() && !restoreLabel.empty() && undoLabel != restoreLabel);

    // US2: a song with two edits; `before` is the version before the last one.
    auto* doc = w.document();
    doc->setComposition(seed(), "seed");
    const auto edit = [&](int note) {
        return doc->apply("edit", [note](Composition& c) { c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += 5; return okStatus(); }) &&
               !doc->revisionToken().isEmpty();  // stored now, so each edit is a version of its own
    };
    QVERIFY(edit(0));
    const QString before = hash(w), beforeId = QString::fromStdString(doc->bridge()->head().revision.id.str());
    QVERIFY(edit(1));
    const QString last = hash(w);
    QVERIFY(last != before);
    qsizetype count = doc->historyEntries().size();

    QVERIFY(press(w, undo));
    QCOMPARE(hash(w), before);
    QVERIFY(doc->canRedo());
    auto entries = doc->historyEntries();
    QCOMPARE(entries.size(), ++count);
    QVERIFY2(entries.front().text.endsWith(": undo"), qPrintable(entries.front().text));
    doc->redo();
    QCOMPARE(hash(w), last);
    ++count;

    {  // No: nothing changes.
        Answers a(w, beforeId, false);
        QVERIFY(press(w, restore));
        QCOMPARE(a.lists, 1);
        QCOMPARE(a.questions, 1);
    }
    QCOMPARE(hash(w), last);
    QCOMPARE(doc->historyEntries().size(), count);
    Answers a(w, beforeId, true);
    QVERIFY(press(w, restore));
    a.timer.stop();
    QCOMPARE(a.lists, 1);
    QCOMPARE(hash(w), before);
    entries = doc->historyEntries();
    QCOMPARE(entries.size(), count + 1);
    QVERIFY2(entries.front().text.contains(": restore "), qPrintable(entries.front().text));
    QSet<QString> kept;
    for (const auto& e : entries) {
        QVERIFY(doc->workspaceService()->snapshotAt(e.revision.toStdString()).ok());
        kept.insert(e.revision);
    }
    QCOMPARE(kept.size(), entries.size());
    QVERIFY(kept.contains(beforeId));
}

MG_QTEST_MAIN(test_history_action_names, TestHistoryActionNames)
#include "test_history_action_names.moc"
