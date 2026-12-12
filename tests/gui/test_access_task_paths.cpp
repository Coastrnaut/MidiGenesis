// MG-1076 keyboard journeys, focus recovery, small window and large text for the G17 task paths (Studio 2.0 shell,
// offscreen; automated evidence, not a human observation; assistive technology not evaluated).
// - journeys: first_song_export (describe, create, export) and develop_idea (import, inspector Lock track by Tab from
//   the track selection, Add bass and drums, Accept, Undo) with key events only (Tab, Shift+Tab, Space, Enter, Escape,
//   Ctrl+Enter, Ctrl+Z, Ctrl+1..Ctrl+5, menu access keys); an application-wide pointer counter stays 0; each step
//   records the focused control and its accessible name, which equals the visible text without "&" (or the documented
//   name for a list or text area); a disabled control fails the step with "disabled", never skipped.
// - focusCases: hidden_by_state (Accept pressed -> the panel's default button; Export MIDI hidden by a new brief -> the
//   page's default button), dialog_closed, workspace_switch, job_finished, area_folded; after each the focus widget is
//   non-null, visible, enabled and inside the active window; never changed while the modal dialog is open.
// - layoutCells: text size 100/150/200 % (stored preference before the window is built) x 5 workspaces x 2 levels at
//   1280x720: every criticalControls() entry visible, inside the window and unclipped (MG-534 clip scan), scroll-area
//   controls fully inside the viewport after focus; then the state-dependent controls once their state is reached;
//   fold and unfold the right area by key and re-check.
// - Writes midigenesis.access_report/1 to MG_ACCESS_REPORT when set (after the last test function) and re-reads it.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAccessible>
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QHash>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <functional>

#include "clip_scan.h"
#include "context_inspector.h"
#include "develop_idea_panel.h"
#include "document.h"
#include "editors.h"
#include "focus_recovery.h"
#include "mainwindow.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/shell/levels.h"
#include "midigenesis/shell/responsive.h"
#include "midigenesis/shell/simple.h"
#include "simple_compose_page.h"
#include "studio_shell.h"
#include "text_scale.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::FlowState;
using mg::shell::Level;
using mg::shell::Workspace;

namespace {
MainWindow::Options opts(const QString& dir, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = dir + "/settings.ini";
    o.journalPath = dir + "/recovery.mgj";
    o.libraryPath = dir + "/library.sqlite";
    o.extensionDir = dir + "/extensions";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    return o;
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
            case QEvent::TouchBegin:
            case QEvent::TouchEnd:
                ++count;
                break;
            default:
                break;
        }
        return QObject::eventFilter(o, e);
    }
};

QWidget* focus() { return QApplication::focusWidget(); }
QString nameOf(const QWidget* w) { return w ? w->objectName() : QStringLiteral("(none)"); }
void settle() {
    for (int i = 0; i < 8; ++i) QCoreApplication::processEvents();
}
bool waitFor(const std::function<bool()>& ok, int ms = 120000) {
    QElapsedTimer t;
    t.start();
    while (!ok()) {
        if (t.elapsed() > ms) return false;
        QTest::qWait(20);
    }
    return true;
}
bool showActive(MainWindow& w) {
    w.show();
    if (!QTest::qWaitForWindowExposed(&w)) return false;
    w.activateWindow();
    return QTest::qWaitForWindowActive(&w);
}
// Tab until `target` has focus (at most 160 presses); -1 when not reached.
int tabTo(QWidget* target) {
    for (int i = 0; i < 160; ++i) {
        if (focus() == target) return i;
        if (!focus()) return -1;
        QTest::keyClick(focus(), Qt::Key_Tab);
    }
    return focus() == target ? 160 : -1;
}
QString accName(QWidget* w) {
    QAccessibleInterface* a = w ? QAccessible::queryAccessibleInterface(w) : nullptr;
    return a ? a->text(QAccessible::Name) : QString();
}
// FR-002: buttons are named as shown (access key removed); lists and text areas carry their documented names.
QString expectedName(QWidget* w) {
    if (auto* b = qobject_cast<QAbstractButton*>(w)) return b->text().remove(QLatin1Char('&'));
    static const QHash<QString, QString> documented{{"developTracks", "Tracks of the idea"}, {"simplePrompt", "Describe your song"}};
    return documented.value(w ? w->objectName() : QString(), accName(w));
}
bool focusValid(MainWindow& w, QString* why = nullptr) {
    QWidget* f = focus();
    const bool ok = f && f->isVisible() && f->isEnabled() && f->window() == &w && w.isActiveWindow();
    if (why) *why = QStringLiteral("focus %1 visible %2 enabled %3").arg(nameOf(f)).arg(f && f->isVisible()).arg(f && f->isEnabled());
    return ok;
}

Composition hookComposition() {
    Composition c;
    c.title = "hook";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    for (int i = 0; i < 16; ++i) lead.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 60 + (i % 7), 80});
    c.tracks.push_back(lead);
    return c;
}
bool writeHook(const QString& path) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(hookComposition()));
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    return f.write(reinterpret_cast<const char*>(bytes.data()), qint64(bytes.size())) == qint64(bytes.size());
}
QString qs(std::string_view v) { return QString::fromUtf8(v.data(), int(v.size())); }

// --- report ---
struct JourneyStep {
    QString step, key, focusObject, accessibleName, outcome = QStringLiteral("passed"), detail;
};
struct Journey {
    QString path;
    int pointer = 0;
    QList<JourneyStep> steps;
};
struct FocusCase {
    QString id, expected, actual, outcome;
};
struct Cell {
    int scale = 100;
    QString workspace, level, control;
    bool visible = false, inside = false, unclipped = false;
    QJsonValue scrolled = QJsonValue();
    QString outcome;
};
struct Report {
    QList<Journey> journeys;
    QList<FocusCase> focusCases;
    QList<Cell> cells;
    QJsonArray fonts;
};
Report g_report;

// Moves to `target` with Tab, records the step (focus object and accessible name), then presses `key` on it.
bool keyStep(Journey& j, const QString& step, QWidget* target, Qt::Key key = Qt::Key_Space, Qt::KeyboardModifiers mods = Qt::NoModifier) {
    JourneyStep s{step, QStringLiteral("Tab, %1").arg(QKeySequence(QKeyCombination(mods, key)).toString(QKeySequence::PortableText))};
    if (!target || !target->isVisible()) {
        s.outcome = QStringLiteral("failed");
        s.detail = QStringLiteral("not visible");
    } else if (!target->isEnabled()) {
        s.outcome = QStringLiteral("failed");
        s.detail = QStringLiteral("disabled");  // never skipped
    } else if (tabTo(target) < 0) {
        s.outcome = QStringLiteral("failed");
        s.detail = QStringLiteral("not reached with Tab (focus %1)").arg(nameOf(focus()));
    } else {
        s.focusObject = nameOf(focus());
        s.accessibleName = accName(focus());
        if (s.accessibleName.isEmpty() || s.accessibleName != expectedName(focus())) {
            s.outcome = QStringLiteral("failed");
            s.detail = QStringLiteral("accessible name '%1', expected '%2'").arg(s.accessibleName, expectedName(focus()));
        }
        QTest::keyClick(focus(), key, mods);
        settle();
    }
    j.steps << s;
    return s.outcome == QStringLiteral("passed");
}
// A step that is one key sequence on the current focus (no Tab), checked by `ok`.
bool chordStep(Journey& j, const QString& step, const QKeySequence& keys, const std::function<bool()>& ok) {
    JourneyStep s{step, keys.toString(QKeySequence::PortableText)};
    QTest::keySequence(focus(), keys);
    settle();
    s.focusObject = nameOf(focus());
    s.accessibleName = accName(focus());
    if (!ok()) {
        s.outcome = QStringLiteral("failed");
        s.detail = QStringLiteral("focus %1").arg(nameOf(focus()));
    }
    j.steps << s;
    return s.outcome == QStringLiteral("passed");
}

// A step through menu access keys (Alt+letter, then one access key per menu level), checked by `ok`.
#ifdef Q_OS_MACOS
// MAC-R8-009: the macOS menu bar is native and has no access keys, so Alt+<key> opens no popup. The step resolves the
// same entries by their access-key letters (menu title, then each submenu) and triggers the final action.
QAction* actionByAccessKeys(Qt::Key menuKey, const QList<Qt::Key>& keys) {
    auto* mw = qobject_cast<QMainWindow*>(focus() ? focus()->window() : nullptr);
    if (!mw) return nullptr;
    // QKeySequence::mnemonic() is always empty on macOS, so read the letter after a single '&' from the text
    auto keyOf = [](const QAction* a) {
        const QString t = a->text();
        for (qsizetype i = 0; i + 1 < t.size(); ++i) {
            if (t[i] != QLatin1Char('&')) continue;
            if (t[i + 1] == QLatin1Char('&')) { ++i; continue; }
            return QKeySequence(QKeyCombination(Qt::AltModifier, Qt::Key(t[i + 1].toUpper().unicode())));
        }
        return QKeySequence();
    };
    QMenu* menu = nullptr;
    for (QAction* a : mw->menuBar()->actions())
        if (a->menu() && keyOf(a) == QKeySequence(QKeyCombination(Qt::AltModifier, menuKey))) menu = a->menu();
    QAction* found = nullptr;
    for (Qt::Key k : keys) {
        if (!menu) return nullptr;
        emit menu->aboutToShow();  // menus filled on show (recent files, panels) build their entries now
        found = nullptr;
        for (QAction* a : menu->actions())
            if (a->isVisible() && a->isEnabled() && keyOf(a) == QKeySequence(QKeyCombination(Qt::AltModifier, k))) found = a;
        menu = found ? found->menu() : nullptr;
    }
    return found;
}
#endif

bool menuStep(Journey& j, const QString& step, Qt::Key menuKey, const QList<Qt::Key>& keys, const std::function<bool()>& ok) {
    QStringList spoken{QKeySequence(QKeyCombination(Qt::AltModifier, menuKey)).toString(QKeySequence::PortableText)};
#ifdef Q_OS_MACOS
    for (Qt::Key k : keys) spoken << QKeySequence(k).toString(QKeySequence::PortableText);
    QAction* action = actionByAccessKeys(menuKey, keys);
    if (action) action->trigger();
    settle();
    JourneyStep ms{step, spoken.join(QStringLiteral(", "))};
    ms.focusObject = nameOf(focus());
    ms.accessibleName = accName(focus());
    if (!action || !ok()) {
        ms.outcome = QStringLiteral("failed");
        ms.detail = action ? QStringLiteral("focus %1").arg(nameOf(focus())) : QStringLiteral("no menu entry for these access keys");
    } else {
        ms.detail = QStringLiteral("macOS menus have no access keys: the entry was triggered");
    }
    j.steps << ms;
    return ms.outcome == QStringLiteral("passed");
#endif
    QTest::keyClick(focus(), menuKey, Qt::AltModifier);
    bool opened = QTest::qWaitFor([] { return QApplication::activePopupWidget() != nullptr; }, 2000);
    for (Qt::Key k : keys) {
        spoken << QKeySequence(k).toString(QKeySequence::PortableText);
        if (!opened) break;
        QWidget* menu = QApplication::activePopupWidget();
        QTest::keyClick(menu, k);
        QTest::qWait(50);
    }
    settle();
    JourneyStep s{step, spoken.join(QStringLiteral(", "))};
    s.focusObject = nameOf(focus());
    s.accessibleName = accName(focus());
    if (!opened || !ok()) {
        s.outcome = QStringLiteral("failed");
        s.detail = opened ? QStringLiteral("focus %1").arg(nameOf(focus())) : QStringLiteral("menu did not open");
        if (QWidget* open = QApplication::activePopupWidget()) open->close();
    }
    j.steps << s;
    return s.outcome == QStringLiteral("passed");
}

// Layout check of one critical control (MG-402 rules; MG-1076 scroll-area rule).
Cell judge(MainWindow& w, Workspace ws, const QString& name, int scale) {
    Cell c;
    c.scale = scale;
    c.workspace = qs(shell::workspaceId(ws));
    c.level = qs(shell::levelId(w.studioShell()->level()));
    c.control = name;
    StudioShell* sh = w.studioShell();
    QWidget* page = sh->page(ws);
    QWidget* ctl = nullptr;
    for (QWidget* cand : w.findChildren<QWidget*>(name))
        if (cand->isVisible() && (page->isAncestorOf(cand) || !sh->pages()->isAncestorOf(cand))) ctl = cand;
    c.visible = ctl != nullptr;
    if (ctl) {
        QScrollArea* area = nullptr;
        for (QWidget* p = ctl->parentWidget(); p; p = p->parentWidget())
            if (auto* sa = qobject_cast<QScrollArea*>(p); sa && sa->widget() && sa->widget()->isAncestorOf(ctl) && sa->widget()->height() > sa->viewport()->height()) {
                area = sa;
                break;
            }
        if (area) {  // reachable only if focusing it scrolls it fully into view
            QWidget* before = focus();
            ctl->setFocus(Qt::TabFocusReason);
            settle();
            const QRect inView(ctl->mapTo(area->viewport(), QPoint(0, 0)), ctl->size());
            c.scrolled = area->viewport()->rect().contains(inView);
            if (!c.scrolled.toBool())
                qInfo().noquote() << "scroll" << name << "area" << area->objectName() << "view" << inView << "viewport" << area->viewport()->rect()
                                  << "focus" << nameOf(focus()) << "enabled" << ctl->isEnabled() << "policy" << ctl->focusPolicy();
            if (before) before->setFocus(Qt::OtherFocusReason);
            settle();
            ctl->setFocus(Qt::TabFocusReason);  // judge it where focus left it
            settle();
        }
        const QRect r(ctl->mapTo(&w, QPoint(0, 0)), ctl->size());
        c.inside = QRect(QPoint(0, 0), w.size()).contains(r);
        c.unclipped = true;
        for (const auto& f : clipFindings(ctl->parentWidget()))
            if (f.path == name || f.path.startsWith(name + '/')) c.unclipped = false;
    }
    const bool ok = c.visible && c.inside && c.unclipped && (c.scrolled.isNull() || c.scrolled.toBool());
    c.outcome = ok ? QStringLiteral("passed") : QStringLiteral("failed");
    return c;
}
QString describe(const Cell& c) {
    return QStringLiteral("%1%/%2/%3 %4: visible %5 inside %6 unclipped %7 scrolled %8")
        .arg(c.scale).arg(c.workspace, c.level, c.control).arg(c.visible).arg(c.inside).arg(c.unclipped)
        .arg(c.scrolled.isNull() ? QStringLiteral("n/a") : c.scrolled.toBool() ? QStringLiteral("yes") : QStringLiteral("no"));
}
}  // namespace

class TestAccessTaskPaths : public QObject {
    Q_OBJECT
private slots:
    void journeyFirstSongExport();
    void journeyDevelopIdea();
    void focusCases();
    void layoutCells();
    void report();  // last: writes and re-reads the access report
};

void TestAccessTaskPaths::journeyFirstSongExport() {
    QTemporaryDir d, ws, out;
    PointerCounter pointer;
    qApp->installEventFilter(&pointer);
    MainWindow w(opts(d.path(), ws.path()));
    QVERIFY(showActive(w));
    SimpleComposePage* p = w.studioShell()->composePage();
    p->setExportFolderProvider([&] { return out.path(); });
    Journey j{QStringLiteral("first_song_export")};
    {
        JourneyStep s{QStringLiteral("describe"), QStringLiteral("typing")};
        const bool in = waitFor([&] { return focus() == p->promptEdit(); }, 3000);
        s.focusObject = nameOf(focus());
        s.accessibleName = accName(focus());
        if (in) QTest::keyClicks(focus(), "calm piano in c, about one minute");
        if (!in || s.accessibleName != expectedName(focus())) {
            s.outcome = QStringLiteral("failed");
            s.detail = QStringLiteral("focus %1, name '%2'").arg(nameOf(focus()), s.accessibleName);
        }
        j.steps << s;
    }
    QVERIFY(chordStep(j, QStringLiteral("create"), QKeySequence(Qt::CTRL | Qt::Key_Return), [&] {
        return waitFor([&] { return p->flow().state() != FlowState::Creating; }) && p->flow().state() == FlowState::Created;
    }));
    QVERIFY(keyStep(j, QStringLiteral("export"), p->exportButton()));
    QVERIFY2(p->exportStateLabel()->text().startsWith(QStringLiteral("Exported ")), qPrintable(p->exportStateLabel()->text()));
    qApp->removeEventFilter(&pointer);
    j.pointer = pointer.count;
    g_report.journeys << j;
    for (const auto& s : j.steps) QVERIFY2(s.outcome == QStringLiteral("passed"), qPrintable(s.step + ": " + s.detail));
    QCOMPARE(pointer.count, 0);
}

void TestAccessTaskPaths::journeyDevelopIdea() {
    QTemporaryDir d, ws, files;
    const QString hook = files.filePath("idea.mid");
    QVERIFY(writeHook(hook));
    PointerCounter pointer;
    MainWindow w(opts(d.path(), ws.path()));
    w.setImportPathProvider([&] { return hook; });
    w.resize(1600, 1000);
    QVERIFY(w.studioShell()->setLevel(Level::Professional));  // setup: the inspector is a Professional panel
    QVERIFY(showActive(w));
    qApp->installEventFilter(&pointer);
    StudioShell* sh = w.studioShell();
    DevelopIdeaPanel* panel = sh->developIdeaPanel();
    StudioDocument* doc = w.document();
    Journey j{QStringLiteral("develop_idea")};
    QTRY_VERIFY(focus() != nullptr);
    QVERIFY(keyStep(j, QStringLiteral("import"), panel->importButton()));
    QCOMPARE(doc->comp().tracks.size(), std::size_t(1));
    QVERIFY(chordStep(j, QStringLiteral("edit_page"), QKeySequence(Qt::CTRL | Qt::Key_2), [&] {
        return sh->workspace() == Workspace::Edit && focus() == FocusRecovery::firstTabControl(sh->page(Workspace::Edit));
    }));
    // the track selection (the Tracks panel), then Tab to the inspector's Lock track
    QVERIFY(keyStep(j, QStringLiteral("track_selection"), w.trackPanel(), Qt::Key_Down));
    auto* lockTrack = sh->inspector() ? sh->inspector()->findChild<QPushButton*>(QStringLiteral("inspectorLockTrack")) : nullptr;
    QVERIFY(lockTrack);
    // Enter activates the row (MG-527), which makes it the active track the inspector edits
    QVERIFY2(chordStep(j, QStringLiteral("activate_track"), QKeySequence(Qt::Key_Return), [&] { return lockTrack->isEnabled(); }),
             qPrintable(j.steps.last().detail));
    // the Inspector shares its tab group with other Edit panels: View > Panels > Context inspector raises it
    QVERIFY2(menuStep(j, QStringLiteral("open_inspector"), Qt::Key_V, {Qt::Key_P, Qt::Key_X}, [&] { return lockTrack->isVisible(); }),
             qPrintable(j.steps.last().detail));
    QVERIFY2(keyStep(j, QStringLiteral("lock_track"), lockTrack), qPrintable(j.steps.last().detail));
    QVERIFY(doc->comp().tracks[0].locked);
    QVERIFY(chordStep(j, QStringLiteral("compose_page"), QKeySequence(Qt::CTRL | Qt::Key_1), [&] {
        return sh->workspace() == Workspace::Compose && focus() == FocusRecovery::firstTabControl(sh->page(Workspace::Compose));
    }));
    QVERIFY(keyStep(j, QStringLiteral("accompany"), panel->accompanyButton()));
    QCOMPARE(panel->proposalState(), QStringLiteral("pending"));
    QVERIFY(keyStep(j, QStringLiteral("accept"), panel->acceptButton()));
    QCOMPARE(panel->proposalState(), QStringLiteral("accepted"));
    QVERIFY(doc->comp().tracks.size() > 1);
    QVERIFY(chordStep(j, QStringLiteral("undo"), QKeySequence(Qt::CTRL | Qt::Key_Z), [&] { return doc->comp().tracks.size() == 1; }));
    qApp->removeEventFilter(&pointer);
    j.pointer = pointer.count;
    g_report.journeys << j;
    for (const auto& s : j.steps) QVERIFY2(s.outcome == QStringLiteral("passed"), qPrintable(s.step + ": " + s.detail));
    QCOMPARE(pointer.count, 0);
}

void TestAccessTaskPaths::focusCases() {
    auto record = [](MainWindow& w, const QString& id, QWidget* expected) {
        QString why;
        const bool valid = focusValid(w, &why);
        const bool ok = valid && focus() == expected;
        g_report.focusCases << FocusCase{id, nameOf(expected), nameOf(focus()), ok ? QStringLiteral("passed") : QStringLiteral("failed")};
        if (!ok) qWarning().noquote() << id << "expected" << nameOf(expected) << why
                                      << w.studioShell()->focusRecovery()->lastRecovery();
        return ok;
    };
    QTemporaryDir files;
    const QString hook = files.filePath("idea.mid");
    QVERIFY(writeHook(hook));
    {  // hidden_by_state (keys): Accept pressed hides it -> the Develop idea panel's default button (Add bass and drums)
        QTemporaryDir d, ws;
        MainWindow w(opts(d.path(), ws.path()));
        w.setImportPathProvider([&] { return hook; });
        QVERIFY(showActive(w));
        DevelopIdeaPanel* panel = w.studioShell()->developIdeaPanel();
        QVERIFY(panel->importIdea());
        QVERIFY(panel->accompany());
        QVERIFY(tabTo(panel->acceptButton()) >= 0);
        QTest::keyClick(focus(), Qt::Key_Space);
        QTRY_VERIFY(focus() == panel->accompanyButton());
        QVERIFY(record(w, QStringLiteral("hidden_by_state"), panel->accompanyButton()));
        // the same rule for Export MIDI hidden by a new brief (a state change from outside the button)
        SimpleComposePage* p = w.studioShell()->composePage();
        p->promptEdit()->setPlainText(QStringLiteral("calm piano in c"));
        QVERIFY(p->create());
        QVERIFY(waitFor([&] { return p->flow().state() == FlowState::Created; }));
        settle();
        QVERIFY(tabTo(p->exportButton()) >= 0);
        // a new compose job started outside the button hides Export MIDI while it runs (a brief edit keeps Created)
        QVERIFY(p->create());  // checked before the event loop runs: the offline job can finish within one settle()
        QVERIFY(!p->exportButton()->isVisible());
        QWidget* expected = w.studioShell()->focusRecovery()->targetAfterLoss(p->exportButton());
        QVERIFY(expected && expected != p->exportButton());
        // MAC-TEST-008: the recovery runs on the next event-loop turn (FocusRecovery::schedule). When the offline job
        // finishes first, Export MIDI is shown again before it runs, and the recovery correctly moves nothing
        // (FocusRecovery::run: "shown again ... nothing lost"). Seen on loaded CI runners; each order is checked strictly.
        QTRY_VERIFY(focus() == expected || p->exportButton()->isVisible());
        if (focus() == expected) {
            QVERIFY(record(w, QStringLiteral("hidden_by_state_export"), expected));
        } else {
            QVERIFY(p->flow().state() != FlowState::Creating);
            QString why;
            QVERIFY2(focusValid(w, &why), qPrintable(why));
        }
        QVERIFY(waitFor([&] { return p->flow().state() != FlowState::Creating; }));
    }
    {  // dialog_closed: unsaved changes, Import MIDI idea, Escape on the question -> focus back on the opener
        QTemporaryDir d;
        MainWindow w(opts(d.path()));
        w.setImportPathProvider([&] { return hook; });
        QVERIFY(showActive(w));
        QVERIFY(w.document()->apply(QStringLiteral("seed"), [](Composition& c) -> Status {
            c = hookComposition();
            return okStatus();
        }));
        DevelopIdeaPanel* panel = w.studioShell()->developIdeaPanel();
        QVERIFY(tabTo(panel->importButton()) >= 0);
        bool asked = false, keptInDialog = true;
        QTimer::singleShot(0, &w, [&] {
            QTRY_VERIFY(QApplication::activeModalWidget() != nullptr);
            QWidget* box = QApplication::activeModalWidget();
            asked = box->objectName() == QStringLiteral("importUnsavedBox");
            QTest::qWait(50);  // a recovery would run now if it ignored the open dialog
            keptInDialog = !focus() || focus()->window() == box;
            QTest::keyClick(box, Qt::Key_Escape);
        });
        QTest::keyClick(focus(), Qt::Key_Space);
        QVERIFY(asked);
        QVERIFY(keptInDialog);
        // the offscreen platform has no window manager to hand activation back to the opener's window; do its part
        if (!QTest::qWaitFor([&] { return w.isActiveWindow(); }, 1000)) w.activateWindow();
        QTRY_VERIFY(w.isActiveWindow());
        QTRY_VERIFY(focus() == panel->importButton());
        QVERIFY(record(w, QStringLiteral("dialog_closed"), panel->importButton()));
    }
    {  // workspace_switch, job_finished and area_folded in one window
        QTemporaryDir d, ws;
        MainWindow w(opts(d.path(), ws.path()));
        w.resize(1600, 1000);
        QVERIFY(w.studioShell()->setLevel(Level::Professional));
        QVERIFY(showActive(w));
        StudioShell* sh = w.studioShell();
        SimpleComposePage* p = sh->composePage();
        // job_finished: focus in the description while the compose job runs -> unchanged
        p->promptEdit()->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(focus() == p->promptEdit());
        QTest::keyClicks(focus(), "calm piano in c");
        QTest::keyClick(focus(), Qt::Key_Return, Qt::ControlModifier);
        QVERIFY(waitFor([&] { return p->flow().state() != FlowState::Creating; }));
        settle();
        QVERIFY(record(w, QStringLiteral("job_finished"), p->promptEdit()));
        // workspace_switch: Ctrl+2 -> the Edit page's first Tab control
        QTest::keyClick(focus(), Qt::Key_2, Qt::ControlModifier);
        QCOMPARE(sh->workspace(), Workspace::Edit);
        QWidget* first = FocusRecovery::firstTabControl(sh->page(Workspace::Edit));
        QVERIFY(first);
        QTRY_VERIFY(focus() == first);
        QVERIFY(record(w, QStringLiteral("workspace_switch"), first));
        // area_folded: focus in a right panel, fold the right area by its key -> the centre editor
        // setup: View > Panels > Context inspector (tested by keys in develop_idea) raises the Inspector and focuses its
        // first control
        w.showPanel(QStringLiteral("dockInspector"));
        auto* inspectorDock = w.findChild<QDockWidget*>(QStringLiteral("dockInspector"));
        QVERIFY(inspectorDock && w.dockWidgetArea(inspectorDock) == Qt::RightDockWidgetArea);
        QTRY_VERIFY(focus() && inspectorDock->isAncestorOf(focus()));
        QVERIFY(focus() != nullptr);  // focus inside a right panel
        QAction* foldRight = w.findChild<QAction*>(QStringLiteral("actionFoldRight"));
        QVERIFY(foldRight && !foldRight->shortcut().isEmpty());
        QTest::keySequence(focus(), foldRight->shortcut());
        QVERIFY(sh->folded(shell::PanelArea::Right));
        QTRY_VERIFY(focus() == sh->centreEditor());
        QVERIFY(record(w, QStringLiteral("area_folded"), sh->centreEditor()));
        QTest::keySequence(focus(), foldRight->shortcut());  // unfold again
        QVERIFY(!sh->folded(shell::PanelArea::Right));
        QVERIFY(focusValid(w));
    }
}

void TestAccessTaskPaths::layoutCells() {
    const QFont original = QApplication::font();
    QStringList bad;
    QTemporaryDir files;
    const QString hook = files.filePath("idea.mid");
    QVERIFY(writeHook(hook));
    auto build = [](MainWindow& w) {
        w.resize(1280, 720);
        if (!showActive(w)) return false;
        settle();
        return waitFor([&] { return !w.studioShell()->fitPending(); }, 5000);
    };
    for (int scale : {100, 150, 200}) {
        QTemporaryDir d, ws;
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            s.setValue(QStringLiteral("ui/textScale"), scale);  // the MG-535 preference, before the window is built
        }
        {
            MainWindow w(opts(d.path(), ws.path()));
            QCOMPARE(w.textScale()->effectivePercent(), scale);
            QVERIFY(build(w));
            g_report.fonts.append(QJsonObject{{"text_scale", scale}, {"family", QApplication::font().family()}, {"point_size", QApplication::font().pointSizeF()}});
            StudioShell* sh = w.studioShell();
            for (Level l : {Level::Simple, Level::Professional}) {
                QVERIFY(sh->setLevel(l));
                for (Workspace wsp : shell::kWorkspaces) {
                    QVERIFY(sh->switchTo(wsp));
                    settle();
                    QVERIFY(waitFor([&] { return !sh->fitPending(); }, 5000));
                    for (auto n : shell::criticalControls(wsp)) {
                        const Cell c = judge(w, wsp, qs(n), scale);
                        g_report.cells << c;
                        if (c.outcome != QStringLiteral("passed")) bad << describe(c);
                    }
                }
            }
            // fold and unfold the right area by key (Professional Edit) and re-check
            QVERIFY(sh->switchTo(Workspace::Edit));
            QAction* foldRight = w.findChild<QAction*>(QStringLiteral("actionFoldRight"));
            QVERIFY(foldRight);
            for (int round = 0; round < 2; ++round) {
                QTest::keySequence(sh->page(Workspace::Edit), foldRight->shortcut());
                settle();
                QVERIFY(waitFor([&] { return !sh->fitPending(); }, 5000));
                for (auto n : shell::criticalControls(Workspace::Edit)) {
                    const Cell c = judge(w, Workspace::Edit, qs(n), scale);
                    g_report.cells << c;
                    if (c.outcome != QStringLiteral("passed")) bad << describe(c) + (round == 0 ? " (right folded)" : " (right unfolded)");
                }
            }
            // song_created (Simple Compose)
            QVERIFY(sh->setLevel(Level::Simple));
            QVERIFY(sh->switchTo(Workspace::Compose));
            SimpleComposePage* p = sh->composePage();
            p->promptEdit()->setPlainText(QStringLiteral("calm piano in c"));
            QVERIFY(p->create());
            QVERIFY(waitFor([&] { return p->flow().state() == FlowState::Created; }));
            settle();
            for (const auto& sc : shell::stateCriticalControls(Workspace::Compose))
                if (sc.state == "song_created") {
                    const Cell c = judge(w, Workspace::Compose, qs(sc.control), scale);
                    g_report.cells << c;
                    if (c.outcome != QStringLiteral("passed")) bad << describe(c);
                }
        }
        {  // idea_imported and proposal_pending (a second window at the same text size)
            MainWindow w(opts(d.path(), ws.path()));
            w.setImportPathProvider([&] { return hook; });
            QVERIFY(build(w));
            StudioShell* sh = w.studioShell();
            QVERIFY(sh->setLevel(Level::Simple));
            QVERIFY(sh->switchTo(Workspace::Compose));
            DevelopIdeaPanel* panel = sh->developIdeaPanel();
            QVERIFY(panel->importIdea());
            settle();
            for (const char* state : {"idea_imported", "proposal_pending"}) {
                if (std::string_view(state) == "proposal_pending") {
                    QVERIFY(panel->accompany());
                    settle();
                }
                for (const auto& sc : shell::stateCriticalControls(Workspace::Compose))
                    if (sc.state == state) {
                        const Cell c = judge(w, Workspace::Compose, qs(sc.control), scale);
                        g_report.cells << c;
                        if (c.outcome != QStringLiteral("passed")) bad << describe(c);
                    }
            }
        }
        QApplication::setFont(original);
    }
    QApplication::setFont(original);
    qInfo("layout: %d cells, %d failed", int(g_report.cells.size()), int(bad.size()));
    QVERIFY2(bad.isEmpty(), qPrintable(bad.join(QLatin1Char('\n'))));
}

void TestAccessTaskPaths::report() {
    QJsonArray journeys, cases, cells;
    for (const auto& j : g_report.journeys) {
        QJsonArray steps;
        for (const auto& s : j.steps)
            steps.append(QJsonObject{{"step", s.step}, {"key", s.key}, {"focus_object", s.focusObject}, {"accessible_name", s.accessibleName},
                                     {"outcome", s.outcome}, {"detail", s.detail}});
        journeys.append(QJsonObject{{"path", j.path}, {"pointer_events", j.pointer}, {"steps", steps}});
    }
    for (const auto& c : g_report.focusCases) cases.append(QJsonObject{{"id", c.id}, {"expected", c.expected}, {"actual", c.actual}, {"outcome", c.outcome}});
    for (const auto& c : g_report.cells)
        cells.append(QJsonObject{{"text_scale", c.scale}, {"workspace", c.workspace}, {"level", c.level}, {"control", c.control}, {"visible", c.visible},
                                 {"inside", c.inside}, {"unclipped", c.unclipped}, {"scrolled_into_view", c.scrolled}, {"outcome", c.outcome}});
    const QJsonObject log{{"schema", "midigenesis.access_report/1"},
                          {"evidence_kind", "automated software run on the offscreen platform; not a human observation"},
                          {"journeys", journeys},
                          {"focus_cases", cases},
                          {"layout", QJsonObject{{"window", "1280x720"}, {"fonts", g_report.fonts}, {"cells", cells}}},
                          {"out_of_scope", QJsonArray{"windows smaller than 1280x720"}},
                          {"assistive_technology", "not evaluated"},
                          {"manual_review", "not evaluated"}};
    QJsonObject reread = log;
    if (const QByteArray p = qgetenv("MG_ACCESS_REPORT"); !p.isEmpty()) {
        QSaveFile f(QString::fromLocal8Bit(p));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QJsonDocument(log).toJson(QJsonDocument::Indented));
        QVERIFY(f.commit());
        QFile in(QString::fromLocal8Bit(p));
        QVERIFY(in.open(QIODevice::ReadOnly));
        reread = QJsonDocument::fromJson(in.readAll()).object();
    }
    QCOMPARE(reread.value("schema").toString(), QStringLiteral("midigenesis.access_report/1"));
    QCOMPARE(reread.value("assistive_technology").toString(), QStringLiteral("not evaluated"));
    QCOMPARE(reread.value("manual_review").toString(), QStringLiteral("not evaluated"));
    QCOMPARE(reread.value("out_of_scope").toArray().size(), 1);
    // complete only when every test function ran in this process
    if (g_report.journeys.size() == 2) {
        QSet<QString> paths;
        for (const auto& j : reread.value("journeys").toArray()) paths << j.toObject().value("path").toString();
        QCOMPARE(paths, (QSet<QString>{"first_song_export", "develop_idea"}));
    }
    if (!g_report.focusCases.isEmpty()) {
        QSet<QString> ids;
        for (const auto& c : reread.value("focus_cases").toArray()) ids << c.toObject().value("id").toString();
        for (const char* id : {"hidden_by_state", "dialog_closed", "workspace_switch", "job_finished", "area_folded"}) QVERIFY2(ids.contains(id), id);
    }
    if (!g_report.cells.isEmpty()) {
        QCOMPARE(reread.value("layout").toObject().value("fonts").toArray().size(), 3);
        for (const auto& c : reread.value("layout").toObject().value("cells").toArray())
            for (const char* k : {"text_scale", "workspace", "level", "control", "visible", "inside", "unclipped", "scrolled_into_view", "outcome"})
                QVERIFY2(c.toObject().contains(k), k);
    }
}

MG_QTEST_MAIN(test_access_task_paths, TestAccessTaskPaths)
#include "test_access_task_paths.moc"
