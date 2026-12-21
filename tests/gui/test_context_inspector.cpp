// MG-398 context inspector in the Studio 2.0 shell (--shell=studio2) on a real SQLite song workspace in a temporary
// directory: the Inspector dock reads the window's single shared selection (the object the layered roll and the
// arrangement timeline write) - notes and a bar range chosen there appear with no further action; each of the 6 edit
// kinds is exactly one stored version (independent read-only open) with the expected change; locked notes, locked
// tracks and region locks are refused with a reason naming the lock and store nothing; undo reverts an inspector edit;
// a second window (read-only) disables every edit; controls have spoken names; the classic window has no inspector.
#include "midigenesis/workspace/album_store.h"  // before Qt: an album field is named `slots`

#include "mg_test_main.h"
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "context_inspector.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Inspect";
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "Bass" : "Keys";
        tr.role = t == 0 ? TrackRole::Bass : TrackRole::Piano;
        tr.program = t == 0 ? 33 : 0;
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 1920;
            n.duration = 480;
            n.pitch = 40 + 20 * t + i;
            n.velocity = 80;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}
std::size_t storedVersions(const QString& dir) {
    ws::SqliteOptions o;
    o.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open((dir + "/" + ws::kDatabaseFileName).toStdString(), o);
    if (!store.ok()) return 0;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return 0;
    auto h = svc->history("main", ws::kMaxHistoryLimit);
    return h.ok() ? h->size() : 0;
}
MainWindow::Options opts(QTemporaryDir& d, const QString& shell, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    o.workspaceDir = workspace;
    o.autosaveDebounceMs = 0;
    return o;
}
ContextInspectorPanel* inspector(MainWindow& w) { return w.findChild<ContextInspectorPanel*>(QStringLiteral("contextInspector")); }
}  // namespace

class TestContextInspector : public QObject {
    Q_OBJECT
private slots:
    void sharedSelectionAppears();
    void editsAreOneVersionEach();
    void lockedMaterialRefused();
    void readOnlyAndClassic();
    void albumIdShown();
};

void TestContextInspector::sharedSelectionAppears() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2"), d.filePath("sel.mgworkspace")));
    w.document()->setComposition(seed(), "seed");
    ContextInspectorPanel* p = inspector(w);
    QVERIFY(p);
    QVERIFY(w.findChild<QDockWidget*>(QStringLiteral("dockInspector")));
    QCOMPARE(p->titleLabel()->text(), QStringLiteral("Nothing selected"));
    auto& sel = w.studioShell()->selection();  // the object the roll and timeline write
    const Composition& c = w.document()->comp();
    QVERIFY(sel.selectTrack(c.tracks[0].id));
    QCOMPARE(p->titleLabel()->text(), QStringLiteral("Track Bass"));
    QVERIFY(sel.setNotes({c.tracks[0].notes[0].id, c.tracks[1].notes[1].id}));
    QCOMPARE(p->titleLabel()->text(), QStringLiteral("2 notes in 2 tracks"));
    QCOMPARE(p->inspection().notes.size(), std::size_t(2));
    QVERIFY(sel.clearNotes());
    auto tlm = tl::Timeline::build(c);
    QVERIFY(tlm.ok());
    auto scope = tl::selectBars(tlm.value(), c, 0, 2);
    QVERIFY(scope.ok());
    QVERIFY(sel.setRange(scope.value()));
    QCOMPARE(p->titleLabel()->text(), QStringLiteral("Bars 1-2"));
    // the inspector's own view equals the core function on the same shared selection
    const auto direct = shell::inspect(w.document()->comp(), p->currentSelection());
    QCOMPARE(QString::fromStdString(direct.title), p->titleLabel()->text());
    QCOMPARE(p->properties()->rowCount(), int(direct.rows.size()));
}

void TestContextInspector::editsAreOneVersionEach() {
    QTemporaryDir d;
    const QString ws = d.filePath("edit.mgworkspace");
    MainWindow w(opts(d, QStringLiteral("studio2"), ws));
    w.show();
    w.document()->setComposition(seed(), "seed");
    ContextInspectorPanel* p = inspector(w);
    QVERIFY(p);
    w.showPanel(QStringLiteral("dockInspector"));
    auto& sel = w.studioShell()->selection();
    const StableId bass = w.document()->comp().tracks[0].id;
    const StableId n0 = w.document()->comp().tracks[0].notes[0].id, n1 = w.document()->comp().tracks[0].notes[1].id;
    QVERIFY(sel.selectTrack(bass));
    QVERIFY(sel.setNotes({n0, n1}));
    std::size_t v = storedVersions(ws);
    auto oneMore = [&](const char* what) {
        const std::size_t now = storedVersions(ws);
        if (now != v + 1) qWarning("%s: %zu -> %zu", what, v, now);
        const bool ok = now == v + 1;
        v = now;
        return ok;
    };
    p->velocityBox()->setValue(100);
    QTest::mouseClick(p->velocityApply(), Qt::LeftButton);
    QVERIFY(oneMore("velocity"));
    QCOMPARE(w.document()->comp().tracks[0].notes[0].velocity, 100);
    p->transposeBox()->setValue(2);
    QTest::mouseClick(p->transposeApply(), Qt::LeftButton);
    QVERIFY(oneMore("transpose"));
    QCOMPARE(w.document()->comp().tracks[0].notes[0].pitch, 42);
    QTest::mouseClick(p->lockNotesButton(), Qt::LeftButton);
    QVERIFY(oneMore("lock notes"));
    QVERIFY(w.document()->comp().tracks[0].notes[0].locked);
    QTest::mouseClick(p->unlockNotesButton(), Qt::LeftButton);
    QVERIFY(oneMore("unlock notes"));
    QVERIFY(sel.clearNotes());
    p->nameField()->setText(QStringLiteral("Low bass"));
    QTest::mouseClick(p->renameApply(), Qt::LeftButton);
    QVERIFY(oneMore("rename"));
    QCOMPARE(QString::fromStdString(w.document()->comp().tracks[0].name), QStringLiteral("Low bass"));
    p->instrumentBox()->setValue(34);
    QTest::mouseClick(p->instrumentApply(), Qt::LeftButton);
    QVERIFY(oneMore("instrument"));
    QCOMPARE(w.document()->comp().tracks[0].program, 34);
    QTest::mouseClick(p->lockTrackButton(), Qt::LeftButton);
    QVERIFY(oneMore("lock track"));
    QVERIFY(w.document()->comp().tracks[0].locked);
    // undo reverts the last inspector edit (one more version: the undo)
    w.document()->undo();
    QVERIFY(!w.document()->comp().tracks[0].locked);
    for (QWidget* x : p->findChildren<QWidget*>())
        if (!x->objectName().startsWith(QStringLiteral("qt_")) && x->focusPolicy() != Qt::NoFocus && (qobject_cast<QPushButton*>(x) || qobject_cast<QSpinBox*>(x) || qobject_cast<QLineEdit*>(x)))
            QVERIFY2(!x->accessibleName().isEmpty(), qPrintable(x->objectName()));
}

void TestContextInspector::lockedMaterialRefused() {
    QTemporaryDir d;
    const QString ws = d.filePath("locks.mgworkspace");
    MainWindow w(opts(d, QStringLiteral("studio2"), ws));
    Composition s = seed();
    s.tracks[0].notes[0].locked = true;
    s.tracks[1].locked = true;
    arrange::RegionLockRequest r;
    r.scope = arrange::RegionScope::Range;
    r.startBar = 3;
    r.endBar = 4;
    r.reason = "approved ending";
    QVERIFY(arrange::addRegionLock(s, r).ok());
    w.document()->setComposition(s, "seed");
    ContextInspectorPanel* p = inspector(w);
    auto& sel = w.studioShell()->selection();
    const Composition& c = w.document()->comp();
    const std::size_t before = storedVersions(ws);
    QString err;
    // locked note
    QVERIFY(sel.setNotes({c.tracks[0].notes[0].id}));
    QVERIFY(!p->velocityApply()->isEnabled());
    QVERIFY(p->lockLabel()->text().contains(QStringLiteral("locked")));
    QVERIFY(!p->applyEdit({shell::InspectorEditKind::SetVelocity, {c.tracks[0].notes[0].id}, 0, 50, {}}, &err));
    QVERIFY(err.contains(QStringLiteral("locked")));
    // locked track
    QVERIFY(!p->applyEdit({shell::InspectorEditKind::Transpose, {c.tracks[1].notes[0].id}, 0, 1, {}}, &err));
    QVERIFY(err.contains(QStringLiteral("Keys")));
    // region lock (bar 4 holds tracks[0].notes[3])
    QVERIFY(sel.setNotes({c.tracks[0].notes[3].id}));
    QVERIFY(p->lockLabel()->text().contains(QStringLiteral("approved ending")));
    QVERIFY(!p->applyEdit({shell::InspectorEditKind::SetVelocity, {c.tracks[0].notes[3].id}, 0, 50, {}}, &err));
    QVERIFY(err.contains(QStringLiteral("approved ending")));
    QCOMPARE(storedVersions(ws), before);
    QVERIFY(p->statusLabel()->text().startsWith(QStringLiteral("Not changed")));
}

void TestContextInspector::readOnlyAndClassic() {
    QTemporaryDir d, d2;
    const QString ws = d.filePath("ro.mgworkspace");
    MainWindow first(opts(d, QStringLiteral("studio2"), ws));
    first.document()->setComposition(seed(), "seed");
    MainWindow second(opts(d2, QStringLiteral("studio2"), ws));
    QVERIFY(second.document()->workspaceReadOnly());
    ContextInspectorPanel* p = inspector(second);
    QVERIFY(p);
    auto& sel = second.studioShell()->selection();
    QVERIFY(sel.selectTrack(second.document()->comp().tracks[0].id));
    QVERIFY(sel.setNotes({second.document()->comp().tracks[0].notes[0].id}));
    for (QWidget* x : {static_cast<QWidget*>(p->velocityApply()), static_cast<QWidget*>(p->transposeApply()),
                       static_cast<QWidget*>(p->lockNotesButton()), static_cast<QWidget*>(p->renameApply()),
                       static_cast<QWidget*>(p->lockTrackButton())})
        QVERIFY(!x->isEnabled());
    QTemporaryDir d3;
    MainWindow classic(opts(d3, QString()));
    QVERIFY(!inspector(classic));
    QVERIFY(!classic.findChild<QDockWidget*>(QStringLiteral("dockInspector")));
}

// MG-3038: a song that is a track of the workspace's album shows the album's id, the one `studio album record` prints; a song that is
// none shows no such row.
void TestContextInspector::albumIdShown() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2"), d.filePath("album.mgworkspace")));
    w.document()->setComposition(seed(), "seed");
    ContextInspectorPanel* p = inspector(w);
    QVERIFY(p);
    const auto value = [p](const std::string& id) {
        for (const auto& r : p->inspection().rows)
            if (r.id == id) return QString::fromStdString(r.value);
        return QString();
    };
    QVERIFY(w.studioShell()->selection().selectTrack(w.document()->comp().tracks[0].id));
    QCOMPARE(value("album"), QString());
    auto* svc = w.document()->workspaceService();
    album::Album a;
    a.title = "Night Drive";
    a.bible.keys = {"C major"};
    album::Track t;
    t.id = "t1";
    t.title = "First Song";
    t.key = "C major";
    t.branch = w.document()->bridge()->head().branch.id.str();
    a.tracks.push_back(t);
    const auto stored = ws::AlbumService(*svc).commit(a, "", "album", ws::Actor::user());
    QVERIFY2(stored.ok(), stored.ok() ? "" : stored.error().message.c_str());
    QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks[0].notes[0].velocity = 90; return okStatus(); }));
    const QString id = QString::fromStdString(svc->info().id.str());
    QCOMPARE(value("album"), QStringLiteral("Night Drive (%1)").arg(id));
    QCOMPARE(value("album_track"), QStringLiteral("1. First Song"));
    // The rows are in the table a person reads, and stay with another selection.
    QVERIFY(w.studioShell()->selection().selectTrack(w.document()->comp().tracks[1].id));
    bool shown = false;
    for (int row = 0; row < p->properties()->rowCount(); ++row)
        for (int col = 0; col < p->properties()->columnCount(); ++col)
            if (const auto* cell = p->properties()->item(row, col)) shown = shown || cell->text().contains(id);
    QVERIFY(shown);
}

MG_QTEST_MAIN(test_context_inspector, TestContextInspector)
#include "test_context_inspector.moc"
