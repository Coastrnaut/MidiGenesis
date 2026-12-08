// MG-539 first-run accessibility in the Studio 2.0 shell (--shell=studio2): the first song can be described, created
// offline and saved with the keyboard only, and listening is never required.
// - An application-wide filter counts pointer input (mouse presses, releases, double clicks, wheel, tablet, touch);
//   every journey ends with 0 pointer events. Keys are sent to the focus widget only.
// - First run (no stored workspace choice): focus starts in the song description. A stored choice keeps its focus.
// - Ctrl+Enter in the description runs Create song; with an empty description nothing starts.
// - After creation Open in Edit and Save song sit next to Listen in the Tab order; muted tracks (nothing audible) make
//   Listen fail for real, and the page then says so in text and offers Open in Edit as the primary action.
// - Ctrl+S saves: an attached song workspace reports its committed version; an unattached song is written to the
//   path the save dialog returns (the dialog is replaced by an injected provider; the command is production code), a
//   cancelled dialog writes nothing.
// - The keyboard guide names only key combinations bound to their commands; Ctrl+Return is free in the window map.
// - No network object is created.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "keymap.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/switcher.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::FlowState;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    return o;
}
int notes(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += static_cast<int>(t.notes.size());
    return n;
}
bool waitFor(const std::function<bool()>& f, int ms = 60000) {
    QElapsedTimer t;
    t.start();
    while (!f()) {
        if (t.elapsed() > ms) return false;
        QTest::qWait(10);
    }
    return true;
}

class PointerCounter : public QObject {
public:
    int count = 0;
    bool eventFilter(QObject* o, QEvent* e) override {
        switch (e->type()) {
            case QEvent::MouseButtonPress:
            case QEvent::MouseButtonRelease:
            case QEvent::MouseButtonDblClick:
            case QEvent::Wheel:
            case QEvent::TabletPress:
            case QEvent::TabletRelease:
            case QEvent::TouchBegin:
            case QEvent::TouchEnd:
            case QEvent::NonClientAreaMouseButtonPress:
                ++count;
                break;
            default:
                break;
        }
        return QObject::eventFilter(o, e);
    }
};

QWidget* focus() { return QApplication::focusWidget(); }
void key(Qt::Key k, Qt::KeyboardModifiers m = Qt::NoModifier) { QTest::keyClick(focus(), k, m); }

// Presses Tab until the focus is `target` (at most 60 presses); returns the object names visited.
QStringList tabTo(QWidget* target) {
    QStringList seen;
    for (int i = 0; i < 60 && focus() != target; ++i) {
        key(Qt::Key_Tab);
        seen << (focus() ? focus()->objectName() : QString());
    }
    return seen;
}

void showActive(MainWindow& w) {
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
}
}  // namespace

class TestFirstRunAccessibility : public QObject {
    Q_OBJECT
private slots:
    void keyboardJourneyAttachedWorkspace();
    void keyboardJourneyUnattachedFile();
    void listeningIsOptional();
    void refusalsKeepFocus();
    void storedWorkspaceKeepsFocus();
    void guideNamesBoundKeys();
};

void TestFirstRunAccessibility::keyboardJourneyAttachedWorkspace() {
    QTemporaryDir d, ws;
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.document()->attached());
    showActive(w);
    SimpleComposePage* p = w.studioShell()->composePage();
    QCOMPARE(w.studioShell()->workspace(), shell::Workspace::Compose);
    QTRY_COMPARE(focus(), static_cast<QWidget*>(p->promptEdit()));  // first run: type at once
    QTest::keyClicks(focus(), "calm piano in c, about one minute");
    key(Qt::Key_Return, Qt::ControlModifier);  // create from the description
    QCOMPARE(p->flow().state(), FlowState::Creating);
    QCOMPARE(focus(), static_cast<QWidget*>(p->promptEdit()));
    QVERIFY(waitFor([&] { return p->flow().state() == FlowState::Created; }));
    QVERIFY(notes(w.document()->comp()) > 0);
    QVERIFY(!w.transport()->isPlaying());  // nothing played: audio is never required
    const QStringList seen = tabTo(p->saveButton());
    QCOMPARE(focus(), static_cast<QWidget*>(p->saveButton()));
    QVERIFY2(seen.contains("simpleNext") && seen.contains("simpleAltNext"), qPrintable(seen.join(',')));
    QCOMPARE(p->altNextButton()->text(), QString("Open in Edit"));
    QVERIFY(!p->altNextButton()->accessibleName().isEmpty() && !p->saveButton()->accessibleName().isEmpty());
    key(Qt::Key_S, Qt::ControlModifier);  // File > Save
    QVERIFY(p->saveLabel()->text().contains("saved as a version"));
    QVERIFY(p->saveLabel()->text().contains(w.document()->committedRevisionToken()));
    QVERIFY(w.statusBar()->currentMessage().contains("saved", Qt::CaseInsensitive));
    QVERIFY(!w.transport()->isPlaying());
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    qApp->removeEventFilter(&pointer);
    QCOMPARE(pointer.count, 0);
    qInfo("attached journey: pointer events: %d, revision %s", pointer.count, qPrintable(w.document()->committedRevisionToken()));
}

void TestFirstRunAccessibility::keyboardJourneyUnattachedFile() {
    QTemporaryDir d;
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    MainWindow w(opts(d));
    QVERIFY(!w.document()->attached());
    const QString target = d.filePath("first-song.mgproj");
    int dialogs = 0;
    QString answer;  // empty = the person cancelled the dialog
    w.setSavePathProvider([&] { ++dialogs; return answer; });
    showActive(w);
    SimpleComposePage* p = w.studioShell()->composePage();
    QTRY_COMPARE(focus(), static_cast<QWidget*>(p->promptEdit()));
    QTest::keyClicks(focus(), "bright pop in g major");
    key(Qt::Key_Enter, Qt::ControlModifier | Qt::KeypadModifier);  // keypad Enter works too
    QVERIFY(waitFor([&] { return p->flow().state() == FlowState::Created; }));
    QVERIFY(w.document()->dirty());
    QVERIFY(p->saveLabel()->text().contains("Not saved"));
    key(Qt::Key_S, Qt::ControlModifier);  // dialog cancelled: nothing written
    QCOMPARE(dialogs, 1);
    QVERIFY(!QFile::exists(target));
    QVERIFY(w.document()->dirty());
    QVERIFY(p->saveLabel()->text().contains("Not saved"));
    answer = d.filePath("no-such-folder/first-song.mgproj");  // the save fails: shown as text, the song stays
    key(Qt::Key_S, Qt::ControlModifier);
    QCOMPARE(dialogs, 2);
    QVERIFY(w.document()->dirty());
    QVERIFY(p->saveLabel()->text().contains("Not saved"));
    QVERIFY(!w.statusBar()->currentMessage().isEmpty());
    QVERIFY(notes(w.document()->comp()) > 0);
    answer = target;
    (void)tabTo(p->saveButton());
    key(Qt::Key_Space);  // the page's Save song button runs the same command
    QCOMPARE(dialogs, 3);
    QVERIFY(QFile::exists(target));
    QVERIFY(!w.document()->dirty());
    QVERIFY2(p->saveLabel()->text().contains("first-song.mgproj"), qPrintable(p->saveLabel()->text()));
    auto loaded = loadProject(target.toStdString());
    QVERIFY(loaded.ok());
    QCOMPARE(notes(loaded.value()), notes(w.document()->comp()));
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    qApp->removeEventFilter(&pointer);
    QCOMPARE(pointer.count, 0);
    qInfo("unattached journey: pointer events: %d, dialogs %d", pointer.count, dialogs);
}

void TestFirstRunAccessibility::listeningIsOptional() {
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    showActive(w);
    SimpleComposePage* p = w.studioShell()->composePage();
    QTRY_COMPARE(focus(), static_cast<QWidget*>(p->promptEdit()));
    QTest::keyClicks(focus(), "slow ambient pads");
    key(Qt::Key_Return, Qt::ControlModifier);
    QVERIFY(waitFor([&] { return p->flow().state() == FlowState::Created; }));
    // Nothing audible: mute every track, a real reason for playback not to start.
    Composition c = w.document()->comp();
    for (auto& t : c.tracks) t.muted = true;
    w.document()->setComposition(c, QStringLiteral("Mute all"));
    (void)tabTo(p->nextButton());
    QCOMPARE(p->nextButton()->text(), QString("Listen"));
    key(Qt::Key_Space);
    QVERIFY(!w.transport()->isPlaying());
    QCOMPARE(p->flow().state(), FlowState::Created);  // still created; nothing requires listening
    QVERIFY(p->flow().playbackIsUnavailable());
    QVERIFY2(p->stateLabel()->text().contains("did not start"), qPrintable(p->stateLabel()->text()));
    QCOMPARE(p->nextButton()->text(), QString("Open in Edit"));
    QCOMPARE(p->altNextButton()->text(), QString("Try listening again"));
    QVERIFY(p->nextButton()->isDefault());
    (void)tabTo(p->nextButton());
    key(Qt::Key_Space);
    QCOMPARE(w.studioShell()->workspace(), shell::Workspace::Edit);
}

void TestFirstRunAccessibility::refusalsKeepFocus() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showActive(w);
    SimpleComposePage* p = w.studioShell()->composePage();
    QTRY_COMPARE(focus(), static_cast<QWidget*>(p->promptEdit()));
    const std::string before = toJson(w.document()->comp()).dump();
    key(Qt::Key_Return, Qt::ControlModifier);  // empty description
    QCOMPARE(p->flow().state(), FlowState::Empty);
    QCOMPARE(p->flow().jobId(), -1);
    QCOMPARE(focus(), static_cast<QWidget*>(p->promptEdit()));
    QCOMPARE(toJson(w.document()->comp()).dump(), before);
    // Enter alone types a line break; it never creates
    QTest::keyClicks(focus(), "a");
    key(Qt::Key_Return);
    QCOMPARE(p->flow().state(), FlowState::Ready);
    QCOMPARE(p->promptEdit()->toPlainText(), QString("a\n"));
    // Tab and Shift+Tab leave the multi-line description (no keyboard trap)
    key(Qt::Key_Tab);
    QVERIFY(focus() != p->promptEdit());
    key(Qt::Key_Backtab, Qt::ShiftModifier);
    QCOMPARE(focus(), static_cast<QWidget*>(p->promptEdit()));
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestFirstRunAccessibility::storedWorkspaceKeepsFocus() {
    QTemporaryDir d;
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue(QString::fromUtf8(shell::kWorkspaceSettingKey.data()), QStringLiteral("compose"));
    }
    MainWindow w(opts(d));
    showActive(w);
    QTest::qWait(50);
    SimpleComposePage* p = w.studioShell()->composePage();
    QVERIFY(focus() != p->promptEdit());  // a returning user's focus is not moved into the description
}

void TestFirstRunAccessibility::guideNamesBoundKeys() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    SimpleComposePage* p = w.studioShell()->composePage();
    const QString guide = p->keyboardGuideLabel()->text();
#ifndef Q_OS_MACOS
    QVERIFY2(guide.contains("Ctrl+Enter"), qPrintable(guide));
#else
    // MAC-TEST-022: macOS native key text is the symbol form (⌘↵), built the way the page builds it.
    QVERIFY2(guide.contains(QKeySequence(Qt::CTRL | Qt::Key_Return).toString(QKeySequence::NativeText).replace(QStringLiteral("Return"), QStringLiteral("Enter"))),
             qPrintable(guide));
#endif
    KeyActionMap* map = w.keyActionMap();
    const KeyBinding* save = map->find(QStringLiteral("actionSave"));
    QVERIFY(save && !save->key.isEmpty());
    QVERIFY2(guide.contains(save->key.toString(QKeySequence::NativeText)), qPrintable(guide));
    if (const KeyBinding* help = map->find(QStringLiteral("actionKeyboardReference")); help && !help->key.isEmpty())
        QVERIFY2(guide.contains(help->key.toString(QKeySequence::NativeText)), qPrintable(guide));
    // Ctrl+Enter is local to the description and free in the window key map (no conflict, no shadowing)
    for (const auto& b : map->bindings()) {
        QVERIFY2(b.key != QKeySequence(Qt::CTRL | Qt::Key_Return), qPrintable(b.id));
        QVERIFY2(b.key != QKeySequence(Qt::CTRL | Qt::Key_Enter), qPrintable(b.id));
    }
    // a changed binding changes the guide
    QVERIFY(map->assign(QStringLiteral("actionSave"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F12)).ok);
    QTRY_VERIFY(p->keyboardGuideLabel()->text().contains(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F12).toString(QKeySequence::NativeText)));
    map->resetAll();
    // the guide is read with the page (part of its text, not a tooltip)
    QVERIFY(p->keyboardGuideLabel()->isVisibleTo(p));
    QVERIFY(p->keyboardGuideLabel()->wordWrap());
}

MG_QTEST_MAIN(test_first_run_accessibility, TestFirstRunAccessibility)
#include "test_first_run_accessibility.moc"
