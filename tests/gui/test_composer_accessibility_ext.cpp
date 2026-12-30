// MG-2522 (specs/2522-mg-2522-extends-mg-465-composer-accessibility): MG-465's composer accessibility extended.
// - lockStateNames (AC-1): a note protected by a region lock (MG-443) says so in its spoken name, with the reason, and a
//   fully locked note is read-only; note and track locks keep MG-465's wording.
// - refusalAnnounced (AC-2): a refused roll edit is announced with the selected note and a next step, and keyboard
//   focus, the selection and the note cursor stay as they were.
// - approvalAndNarrowTabs (AC-3): every composer tab is reached with the Right arrow on the focused tab bar of a 320 px pane and is in view when
//   current; a refused approval decision is announced with a next step while focus stays in the inbox.
// Each planted variant applies the same oracle to a reproduction of MG-465's passed behaviour. Real screen-reader output
// is out of scope (MG-540 owner-pending). Offscreen only.
#include "mg_test_main.h"
#include <QAccessible>
#include <QDockWidget>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtGui/private/qguiapplication_p.h>
#include <QtTest>
#include <qpa/qplatformaccessibility.h>
#include <qpa/qplatformintegration.h>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_alerts.h"
#include "approval_inbox_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/shell/presentation.h"
#include "pianoroll_accessible.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "review_hub.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
bool activateAccessibility() {
    QPlatformIntegration* integration = QGuiApplicationPrivate::platformIntegration();
    QPlatformAccessibility* platform = integration ? integration->accessibility() : nullptr;
    if (!platform) return false;
    platform->setActive(true);
    return QAccessible::isActive();
}
MainWindow::Options opts(QTemporaryDir& d, bool workspace) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    if (workspace) o.workspaceDir = d.filePath("access.mgworkspace");
    return o;
}

// The lock fixture: Piano (note-locked G4, C4 and E4 under region locks), Bass (track lock), Strings (unlocked).
struct LockSong {
    Composition c;
    StableId piano = 0, bass = 0, strings = 0;
    StableId c4 = 0, e4 = 0, g4 = 0, c3 = 0, a3 = 0, d5 = 0, e5 = 0;
    LockSong() {
        c.title = "Locks";
        auto track = [&](const char* name) -> Track& {
            Track t;
            t.id = c.allocateId();
            t.name = name;
            t.channel = int(c.tracks.size());
            c.tracks.push_back(t);
            return c.tracks.back();
        };
        auto note = [&](Track& t, Tick start, int pitch) {
            Note n{c.allocateId(), start, 480, pitch, 90};
            t.notes.push_back(n);
            return n.id;
        };
        Track& p = track("Piano");
        piano = p.id;
        c4 = note(p, 1920, 60);   // bar 2: full region lock rl1
        e4 = note(p, 3840, 64);   // bar 3: time lock rl2
        g4 = note(p, 0, 67);      // note lock
        p.notes.back().locked = true;
        d5 = note(p, 5760, 74);   // bar 4: no lock
        Track& b = track("Bass");
        bass = b.id;
        c3 = note(b, 480, 48);
        b.locked = true;
        Track& s = track("Strings");
        strings = s.id;
        a3 = note(s, 1920, 57);  // bar 2 but rl1 covers the Piano only
        e5 = note(s, 7680, 76);  // bar 5: one tick long, so shortening it is refused
        s.notes.back().duration = 1;
        RegionLock full;
        full.id = "rl1";
        full.start = 1920;
        full.end = 3840;
        full.tracks = {piano};
        full.kinds = kRegionNotes;
        full.reason = "Chorus is final";
        RegionLock time;
        time.id = "rl2";
        time.start = 3840;
        time.end = 5760;
        time.tracks = {piano};
        time.kinds = kRegionNotes;
        time.aspect = "time";
        time.reason = "Keep the groove";
        (void)setRegionLocks(c, {full, time});
    }
};

struct RollRig {
    StudioDocument doc;
    LayeredRollWidget* view = nullptr;
    std::unique_ptr<LayeredRollEditor> editor;
    explicit RollRig(const Composition& c) {
        doc.setComposition(c, QStringLiteral("locks"));
        view = new LayeredRollWidget();
        view->resize(900, 400);
        view->show();
        editor = std::make_unique<LayeredRollEditor>(&doc, view);
        roll::Viewport vp = view->viewport();
        vp.rowHeight = 8;
        vp.zoom = {1, 16};
        vp.scrollX = 0;
        vp.scrollY = (127 - 80) * 8;
        view->setViewport(vp);
        settle();
    }
    ~RollRig() {
        editor.reset();
        delete view;
    }
    QAccessibleInterface* item(StableId note) const {
        QAccessibleInterface* roll = QAccessible::queryAccessibleInterface(view);
        const int i = view->accessState().indexOf(note);
        if (!roll || i < 0) return nullptr;
        const int base = roll->childCount() - int(view->accessibleNoteList().notes.size());
        return roll->child(base + i);
    }
    QString name(StableId note) const {
        QAccessibleInterface* it = item(note);
        return it ? it->text(QAccessible::Name) : QStringLiteral("<not listed>");
    }
    bool readOnly(StableId note) const {
        QAccessibleInterface* it = item(note);
        return it && it->state().readOnly && !it->state().selectable;
    }
};

// AC-1 oracle over a name function (the product's item names, or a reproduction of MG-465's).
QStringList lockFindings(const LockSong& s, const std::function<QString(StableId)>& name, const std::function<bool(StableId)>& readOnly) {
    QStringList f;
    const QString c4 = name(s.c4), e4 = name(s.e4), g4 = name(s.g4), c3 = name(s.c3), a3 = name(s.a3), d5 = name(s.d5);
    qInfo().noquote() << "full region lock:" << c4;
    qInfo().noquote() << "time region lock:" << e4;
    qInfo().noquote() << "note lock:" << g4;
    qInfo().noquote() << "track lock:" << c3;
    if (!c4.endsWith(QStringLiteral(", locked by a region lock: Chorus is final"))) f << "full region lock not in the name: " + c4;
    if (!readOnly(s.c4)) f << "fully region-locked note is not read-only";
    if (!e4.endsWith(QStringLiteral(", start and length locked by a region lock: Keep the groove"))) f << "time lock not in the name: " + e4;
    if (readOnly(s.e4)) f << "time-locked note is read-only (pitch and velocity may change)";
    if (!g4.endsWith(QStringLiteral(", locked")) || g4.contains(QStringLiteral("region"))) f << "note lock wording changed: " + g4;
    if (!c3.contains(QStringLiteral(", locked")) || c3.contains(QStringLiteral("region"))) f << "track lock wording changed: " + c3;
    if (a3.contains(QStringLiteral("locked")) || d5.contains(QStringLiteral("locked"))) f << "unlocked note has lock words: " + a3 + " / " + d5;
    return f;
}

// The alert history entries of `kind` after `from`.
QStringList alertsSince(AlertCenter* alerts, std::size_t from, AlertKind kind) {
    QStringList out;
    const auto& h = alerts->history();
    for (std::size_t i = from; i < h.size(); ++i)
        if (h[i].kind == kind && h[i].level == AlertLevel::Assertive) out << h[i].text;
    return out;
}

// AC-2 oracle: one refusal per press, naming the note and a next step; focus, selection and cursor unchanged.
struct RefusalRun {
    QStringList alerts;
    bool focusKept = false, selectionKept = false, cursorKept = false;
    QString code;
};
QStringList refusalFindings(const RefusalRun& r, int presses) {
    QStringList f;
    if (r.alerts.size() != presses) f << QStringLiteral("%1 announcement(s) for %2 refused edit(s)").arg(r.alerts.size()).arg(presses);
    for (const QString& a : r.alerts) {
        if (!a.contains(QStringLiteral("Selected: E5 (76)"))) f << "selected note not named: " + a;
        if (!a.contains(QStringLiteral("Choose another note with Ctrl+Right, or press Esc to clear the selection.")) ||
            !a.contains(QStringLiteral("shorter than one tick")))
            f << "no next step for code " + r.code + ": " + a;
    }
    if (!r.focusKept) f << "keyboard focus moved";
    if (!r.selectionKept) f << "selection changed";
    if (!r.cursorKept) f << "note cursor moved";
    return f;
}

QTabWidget* composerTabs(MainWindow& w) {
    w.showPanel(QStringLiteral("dockComposer"));
    settle();
    return w.findChild<QTabWidget*>(QStringLiteral("composerTabs"));
}
QDockWidget* dockOf(QWidget* w) {
    for (QWidget* p = w; p; p = p->parentWidget())
        if (auto* d = qobject_cast<QDockWidget*>(p)) return d;
    return nullptr;
}
// The visible part of a tab bar: its rectangle minus the scroll buttons when they show.
QRect visiblePart(QTabBar* bar) {
    QRect r = bar->rect();
    for (auto* b : bar->findChildren<QWidget*>())
        if (b->isVisible() && b->metaObject()->className() == QByteArray("QToolButton")) {
            const QRect g = b->geometry();
            if (g.left() > r.center().x()) r.setRight(std::min(r.right(), g.left() - 1));
            else r.setLeft(std::max(r.left(), g.right() + 1));
        }
    return r;
}
}  // namespace

class TestComposerAccessibilityExt : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QVERIFY2(activateAccessibility(), "no accessibility bridge on this platform"); }
    void lockStateNames();
    void lockStateNamesPlanted();
    void refusalAnnounced();
    void refusalAnnouncedPlanted();
    void lockedTrackNextStep();
    void approvalAndNarrowTabs();
    void approvalAndNarrowTabsPlanted();
};

void TestComposerAccessibilityExt::lockStateNames() {
    LockSong s;
    RollRig r(s.c);
    QVERIFY(r.view->song());
    const QStringList f = lockFindings(s, [&](StableId n) { return r.name(n); }, [&](StableId n) { return r.readOnly(n); });
    for (const auto& x : f) qWarning().noquote() << x;
    QVERIFY2(f.isEmpty(), qPrintable(f.join('\n')));
}

void TestComposerAccessibilityExt::lockStateNamesPlanted() {
    LockSong s;
    RollRig r(s.c);
    // MG-465's passed state: the name is describeNote alone, read-only only for note and track locks.
    const auto scene = r.view->scene();
    auto passedName = [&](StableId id) {
        const roll::NoteItem* n = scene->findNote(id);
        roll::NoteStates st;
        st.locked = n->locked;
        return QString::fromStdString(roll::describeNote(*n, roll::noteWording(*scene, r.view->song(), n->trackId, r.view->timeMap(), false), st));
    };
    auto passedReadOnly = [&](StableId id) { return scene->findNote(id)->locked; };
    const QStringList f = lockFindings(s, passedName, passedReadOnly);
    qInfo().noquote() << "planted (MG-465 names):" << f.join("; ");
    QVERIFY2(!f.isEmpty(), "MG-465's names passed the lock-state oracle");
    QVERIFY(f.join(' ').contains(QStringLiteral("full region lock not in the name")));
}

namespace {
// Selects the one-tick E5 (Strings), focus on the roll, presses Alt+Shift+Left (shorten) `presses` times; the roll
// refuses each (a note cannot be shorter than one tick). Locked notes cannot be selected, so they are never refused.
// on the studio's roll with focus on the roll, presses Up `presses` times.
RefusalRun runRefusal(MainWindow& w, LayeredRollWidget* roll, StableId target, int presses) {
    RefusalRun out;
    roll->adoptSelection({target});
    roll->setFocus(Qt::ShortcutFocusReason);
    settle();
    const auto before = roll->gesture().selectedIds();
    const StableId cursor = roll->gesture().cursor();
    QSignalSpy refused(roll, &LayeredRollWidget::editRefused);
    const std::size_t from = w.alertCenter()->history().size();
    for (int i = 0; i < presses; ++i) {
        QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier | Qt::ShiftModifier);
        settle();
    }
    if (!refused.isEmpty()) out.code = refused.first().at(0).toString();
    out.alerts = alertsSince(w.alertCenter(), from, AlertKind::Edit);
    for (const auto& a : out.alerts) qInfo().noquote() << "announced:" << a;
    qInfo().noquote() << "refusals:" << refused.count() << "code" << out.code;
    out.focusKept = QApplication::focusWidget() == roll;
    out.selectionKept = roll->gesture().selectedIds() == before;
    out.cursorKept = roll->gesture().cursor() == cursor;
    return out;
}
}  // namespace

void TestComposerAccessibilityExt::refusalAnnounced() {
    LockSong s;
    QTemporaryDir d;
    MainWindow w(opts(d, false));
    w.resize(1400, 900);
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowExposed(&w, 5000));
    (void)QTest::qWaitForWindowActive(&w, 5000);
    w.document()->setComposition(s.c, QStringLiteral("locks"));
    QVERIFY(w.studioShell()->switchTo(shell::Workspace::Edit, shell::CommandSource::Script));
    settle();
    LayeredRollWidget* roll = w.studioShell()->layeredRoll();
    QVERIFY(roll && roll->isVisible() && w.alertCenter());
    QVERIFY(w.studioShell()->rollEditor() && w.studioShell()->rollEditor()->setActiveTrack(s.strings).ok());
    settle();
    const RefusalRun run = runRefusal(w, roll, s.e5, 2);
    QVERIFY2(!run.code.isEmpty() && run.code != QStringLiteral("pianoroll.empty_selection"), qPrintable("no note was selected: " + run.code));
    const QStringList f = refusalFindings(run, 2);
    for (const auto& x : f) qWarning().noquote() << x;
    QVERIFY2(f.isEmpty(), qPrintable(f.join('\n')));
    bool kept = false;  // nothing changed
    for (const auto& n : w.document()->comp().tracks[2].notes) kept = kept || (n.id == s.e5 && n.duration == 1);
    QVERIFY(kept);
    // The next step for each lock kind (review 2026-12-22): a locked track, a locked note and a region lock, through the
    // product's announcement text, with the selected note named.
    struct Kind {
        const char *code, *message, *step;
    };
    const Kind kinds[] = {
        {"pianoroll.track_locked", "track Bass is locked", "Unlock the track in Track controls, or choose another track with Alt+Down."},
        {"pianoroll.note_locked", "the note is locked", "Unlock it first, or choose another note with Ctrl+Right."},
        {"pianoroll.region_locked", "the edit would change locked material: region:rl1 (reason: Chorus is final); nothing was changed",
         "Remove the region lock in the Region locks panel, or choose a note outside it with Ctrl+Right."},
        {"pianoroll.apply_failed", "change alters locked material: region:rl1 (reason: Chorus is final)",
         "Remove the region lock in the Region locks panel, or choose a note outside it with Ctrl+Right."},
    };
    for (const Kind& k : kinds) {
        const QString a = rollRefusalAnnouncement(QString::fromLatin1(k.code), QString::fromLatin1(k.message), QStringLiteral("C4 (60)"));
        qInfo().noquote() << k.code << "->" << a;
        QVERIFY2(a.contains(QStringLiteral("Selected: C4 (60).")) && a.endsWith(QString::fromLatin1(k.step)), qPrintable(a));
    }
}

// MG-5334: a click with a locked track active says that the track is locked and how to unlock it; nothing changes.
void TestComposerAccessibilityExt::lockedTrackNextStep() {
    LockSong s;
    QTemporaryDir d;
    MainWindow w(opts(d, false));
    w.resize(1400, 900);
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowExposed(&w, 5000));
    (void)QTest::qWaitForWindowActive(&w, 5000);
    w.document()->setComposition(s.c, QStringLiteral("locks"));
    QVERIFY(w.studioShell()->switchTo(shell::Workspace::Edit, shell::CommandSource::Script));
    settle();
    LayeredRollWidget* roll = w.studioShell()->layeredRoll();
    QVERIFY(roll && roll->isVisible() && w.alertCenter() && w.studioShell()->rollEditor());
    QVERIFY(w.studioShell()->rollEditor()->setActiveTrack(s.bass).ok());  // locked
    roll::Viewport vp = roll->viewport();
    vp.rowHeight = 8;
    vp.zoom = {1, 16};
    vp.scrollX = 0;
    vp.scrollY = (127 - 60) * 8;
    roll->setViewport(vp);
    settle();
    const QPoint note(int(roll->viewport().xOfTick(720)), int(roll->viewport().yOfPitch(48)) + 3);  // the Bass note C3
    QVERIFY2(roll->rect().contains(note), qPrintable(QStringLiteral("the note is not in view: %1, %2").arg(note.x()).arg(note.y())));
    const std::string before = toJson(w.document()->comp()).dump();
    const QString version = w.document()->revisionToken();
    const bool undo = w.document()->canUndo();
    QSignalSpy refused(roll, &LayeredRollWidget::editRefused);
    const std::size_t from = w.alertCenter()->history().size();
    QTest::mouseClick(roll, Qt::LeftButton, {}, note);
    settle();
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.first().at(0).toString(), QStringLiteral("pianoroll.track_locked"));
    const QStringList told = alertsSince(w.alertCenter(), from, AlertKind::Edit);
    QCOMPARE(told.size(), qsizetype(1));
    qInfo().noquote() << "announced:" << told.first();
    QVERIFY2(told.first().contains(QStringLiteral("track %1 is locked.").arg(s.bass)), qPrintable(told.first()));
    QVERIFY2(told.first().endsWith(QStringLiteral("Unlock the track in Track controls, or choose another track with Alt+Down.")),
             qPrintable(told.first()));
    // A key, duplicate, a typed velocity and quantize give the same reason.
    const QString reason = refused.first().at(1).toString();
    roll->setFocus(Qt::ShortcutFocusReason);
    QTest::keyClick(roll, Qt::Key_Up);
    QCOMPARE(refused.count(), 2);
    QVERIFY(!roll->duplicateSelection());
    QCOMPARE(refused.count(), 3);
    roll->setSelectionVelocity(90);
    QCOMPARE(refused.count(), 4);
    for (const auto& one : refused) {
        QCOMPARE(one.at(0).toString(), QStringLiteral("pianoroll.track_locked"));
        QCOMPARE(one.at(1).toString(), reason);
    }
    const auto quantized = w.studioShell()->rollEditor()->previewQuantize({});
    QVERIFY(!quantized.ok());
    QCOMPARE(QString::fromStdString(quantized.error().code), QStringLiteral("pianoroll.track_locked"));
    QCOMPARE(toJson(w.document()->comp()).dump(), before);
    QCOMPARE(w.document()->revisionToken(), version);
    QCOMPARE(w.document()->canUndo(), undo);
}

void TestComposerAccessibilityExt::refusalAnnouncedPlanted() {
    // MG-465's passed state (MG-2161): the roll's refusal is written in the status bar only.
    LockSong s;
    StudioDocument doc;  // declared before the window, so the roll that shows it goes first (macOS crash 2026-12-22)
    doc.setComposition(s.c, QStringLiteral("locks"));
    QMainWindow host;
    auto* statusOnly = new AlertCenter(host.statusBar(), [&](const QString& t) { host.statusBar()->showMessage(t); }, &host);
    auto* roll = new LayeredRollWidget(&host);
    host.setCentralWidget(roll);
    LayeredRollEditor editor(&doc, roll);
    QObject::connect(roll, &LayeredRollWidget::editRefused, &host, [&](const QString&, const QString& m) { host.statusBar()->showMessage(m); });
    host.resize(900, 500);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host, 5000));
    roll->adoptSelection({s.e5});
    roll->setFocus(Qt::ShortcutFocusReason);
    settle();
    QSignalSpy refused(roll, &LayeredRollWidget::editRefused);
    QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier | Qt::ShiftModifier);
    settle();
    QVERIFY2(!refused.isEmpty(), "the roll did not refuse the edit");
    RefusalRun run;
    run.code = refused.first().at(0).toString();
    run.alerts = alertsSince(statusOnly, 0, AlertKind::Edit);
    run.focusKept = run.selectionKept = run.cursorKept = true;
    const QStringList f = refusalFindings(run, 1);
    qInfo().noquote() << "planted (status bar only):" << f.join("; ") << "| status:" << host.statusBar()->currentMessage();
    QVERIFY2(!f.isEmpty(), "a status-bar-only refusal passed the announcement oracle");
}

namespace {
struct InboxRig {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<orch::SessionService> sessions;
    InboxRig() {
        song.emplace(ws::WorkspaceService::create(store, "inbox", ids).take());
        auto person = ws::DocumentBridge::attach(*song).take();
        (void)person.edit(mgtest::modeSong(), "seed");
        sessions.emplace(store, ids, mgtest::StepClock{});
        orch::GuidedMode guided(*song, *sessions, ids, mgtest::StepClock{});
        (void)mgtest::createModeSession(*sessions, ws::SessionMode::Guided, "main");
    }
};
// Approves the waiting plan in `elsewhere` first, then presses Approve on `panel`'s stale row with focus on its list.
bool refuseStaleApproval(ApprovalInboxPanel& panel, ApprovalInboxPanel& elsewhere) {
    if (panel.itemCount() != 1 || !elsewhere.selectRow(0) || !elsewhere.approveSelected()) return false;
    if (!panel.selectRow(0)) return false;
    auto* list = panel.findChild<QTreeWidget*>(QStringLiteral("approvalInboxList"));
    list->setFocus(Qt::ShortcutFocusReason);
    settle();
    return !panel.approveSelected();
}
}  // namespace

void TestComposerAccessibilityExt::approvalAndNarrowTabs() {
    // Part 1: the composer tab strip on a 320 px pane, Right arrow over every tab (Ctrl+Tab is the window's
    // Studio | Panels switch, keyboard.md).
    {
        QTemporaryDir d;
        MainWindow w(opts(d, true));
        w.resize(1400, 900);
        w.show();
        w.activateWindow();
        QVERIFY(QTest::qWaitForWindowExposed(&w, 5000));
        (void)QTest::qWaitForWindowActive(&w, 5000);
        (void)w.studioShell()->setLevel(shell::Level::Professional);
        settle();
        QTabWidget* tabs = composerTabs(w);
        QVERIFY(tabs && tabs->isVisible());
        QDockWidget* dock = dockOf(tabs);
        QVERIFY(dock);
        dock->setFloating(true);
        dock->resize(320, 600);
        settle();
        QTabBar* bar = tabs->tabBar();
        QStringList shown;
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->isTabVisible(i) && tabs->isTabEnabled(i)) shown << tabs->tabText(i).remove('&');
        qInfo().noquote() << "composer pane" << dock->width() << "px, tab bar" << bar->width() << "px," << shown.size() << "tabs:" << shown.join(", ");
        QVERIFY(shown.size() > 3);
        QVERIFY2(bar->sizeHint().width() > bar->width(), "the tab strip is not narrow (nothing scrolls)");
        tabs->setCurrentIndex(0);
        while (!tabs->isTabVisible(tabs->currentIndex())) tabs->setCurrentIndex(tabs->currentIndex() + 1);
        bar->setFocus(Qt::ShortcutFocusReason);
        settle();
        QStringList reached{tabs->tabText(tabs->currentIndex()).remove('&')}, hidden;
        for (int step = 1; step < shown.size(); ++step) {
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Right);
            settle();
            const int i = tabs->currentIndex();
            reached << tabs->tabText(i).remove('&');
            if (!visiblePart(bar).contains(bar->tabRect(i))) hidden << tabs->tabText(i).remove('&');
        }
        qInfo().noquote() << "reached by Right arrow:" << reached.join(", ");
        QCOMPARE(reached, shown);
        QVERIFY2(hidden.isEmpty(), qPrintable("current tab out of view: " + hidden.join(", ")));
        // The studio's inbox announces a refused decision (its host connects it to the alert center).
        // In the studio2 shell the Approvals view lives in the Review hub (MG-600), created when first shown.
        auto* hub = w.findChild<ReviewHub*>();
        QVERIFY(hub && hub->view(QStringLiteral("approvals")));
        if (auto* host = qobject_cast<WorkspacePanelHost*>(hub->view(QStringLiteral("approvals")))) (void)host->ensurePanel();
        auto* inbox = w.findChild<ApprovalInboxPanel*>();
        QVERIFY2(inbox, "the approval inbox was not created with a workspace open");
        // End to end by keyboard (review 2026-12-22): a waiting plan in the window's own song workspace, decided
        // elsewhere first; on a 320 px inbox the person selects it with the arrow keys and presses Alt+A; the studio's
        // own wiring announces the refusal and focus stays in the inbox.
        auto* services = w.findChild<ComposerServicesProvider*>();
        QVERIFY(services && services->services());
        ComposerServices& s = *services->services();
        ws::IdGenerator ids;
        w.document()->setComposition(mgtest::modeSong(), QStringLiteral("modes"));
        QString err;
        QVERIFY2(w.document()->flushAutosave(&err), qPrintable(err));
        orch::GuidedMode guided(s.song, s.sessions, ids, mgtest::StepClock{});
        QVERIFY(mgtest::createModeSession(s.sessions, ws::SessionMode::Guided, "main").ok());
        inbox->refresh();
        settle();
        QVERIFY2(inbox->itemCount() >= 1, qPrintable(inbox->statusText()));
        ApprovalInboxPanel elsewhere(s.song, s.sessions);
        QVERIFY(elsewhere.selectRow(0) && elsewhere.approveSelected());
        QVERIFY(w.studioShell()->switchTo(shell::Workspace::Analyze, shell::CommandSource::Script));
        QVERIFY(hub->showView(QStringLiteral("approvals")));
        inbox->setFixedWidth(320);
        settle();
        auto* list = inbox->findChild<QTreeWidget*>(QStringLiteral("approvalInboxList"));
        QVERIFY(list && list->isVisible());
        w.activateWindow();  // the floated composer dock above took the activation
        QVERIFY(QTest::qWaitForWindowActive(&w, 5000));
        list->setFocus(Qt::TabFocusReason);
        settle();
        QTest::keyClick(list, Qt::Key_Home);
        QTest::keyClick(list, Qt::Key_Down);
        QTest::keyClick(list, Qt::Key_Up);
        settle();
        QVERIFY2(list->currentItem() != nullptr, "no inbox row selected by keyboard");
        auto* approve = inbox->findChild<QPushButton*>(QStringLiteral("approvalInboxApprove"));
        QVERIFY(approve && approve->isEnabled());
        qInfo().noquote() << "before Alt+A: focus" << (QApplication::focusWidget() ? QApplication::focusWidget()->objectName() : QStringLiteral("none"))
                          << "| active window" << (QApplication::activeWindow() == &w) << "| inboxes in the window" << w.findChildren<ApprovalInboxPanel*>().size();
        const std::size_t from = w.alertCenter()->history().size();
        QTest::keyClick(list, Qt::Key_A, Qt::AltModifier);
        settle();
        const QStringList announced = alertsSince(w.alertCenter(), from, AlertKind::Approval);
        qInfo().noquote() << "studio window, 320 px inbox, Alt+A:" << announced.join(" | ") << "| status:" << inbox->statusText();
        QCOMPARE(announced.size(), qsizetype(1));
        QVERIFY(announced.front().startsWith(QStringLiteral("Not approved: ")));
        QVERIFY(announced.front().contains(QStringLiteral("Choose Refresh to read the inbox again")));
        QCOMPARE(QApplication::focusWidget(), static_cast<QWidget*>(list));
    }
    // Part 2: a refused approval, with focus kept in the inbox.
    InboxRig rig;
    QMainWindow host;  // before the panels: a panel goes first and leaves the window, also when a check returns early
    ApprovalInboxPanel panel(*rig.song, *rig.sessions), elsewhere(*rig.song, *rig.sessions);
    host.setCentralWidget(&panel);
    AlertCenter alerts(host.statusBar(), [&](const QString& t) { host.statusBar()->showMessage(t); });
    QObject::connect(&panel, &ApprovalInboxPanel::refused, &alerts, [&](const QString& t) { alerts.post(AlertKind::Approval, AlertLevel::Assertive, t); });
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host, 5000));
    QVERIFY2(refuseStaleApproval(panel, elsewhere), qPrintable(panel.statusText()));
    const QStringList a = alertsSince(&alerts, 0, AlertKind::Approval);
    qInfo().noquote() << "announced:" << a.join(" | ");
    QCOMPARE(a.size(), qsizetype(1));
    QVERIFY(a.front().startsWith(QStringLiteral("Not approved: ")));
    QVERIFY(a.front().contains(QStringLiteral("Choose Refresh to read the inbox again")));
    QCOMPARE(QApplication::focusWidget(), panel.findChild<QTreeWidget*>(QStringLiteral("approvalInboxList")));
    host.takeCentralWidget();
}

void TestComposerAccessibilityExt::approvalAndNarrowTabsPlanted() {
    // MG-465's passed state: the refusal stays in the inbox's status line; nothing is announced.
    InboxRig rig;
    QMainWindow host;  // before the panels: a panel goes first and leaves the window, also when a check returns early
    ApprovalInboxPanel panel(*rig.song, *rig.sessions), elsewhere(*rig.song, *rig.sessions);
    host.setCentralWidget(&panel);
    AlertCenter alerts(host.statusBar(), [&](const QString& t) { host.statusBar()->showMessage(t); });
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host, 5000));
    QVERIFY2(refuseStaleApproval(panel, elsewhere), qPrintable(panel.statusText()));
    qInfo().noquote() << "planted (status line only):" << panel.statusText();
    QVERIFY(panel.statusText().contains(QStringLiteral("Not done")));
    QVERIFY2(alertsSince(&alerts, 0, AlertKind::Approval).isEmpty(), "an unconnected inbox announced its refusal");
    host.takeCentralWidget();
}

MG_QTEST_MAIN(test_composer_accessibility_ext, TestComposerAccessibilityExt)
#include "test_composer_accessibility_ext.moc"
