// MG-397 global project header in the Studio 2.0 shell (--shell=studio2), on a real SQLite song workspace in a temporary
// directory: the header row sits above the workspace tabs outside the pages; after each of 5 committed edits the
// revision equals the stored head sequence (read back by an independent read-only open) and the save state says
// "Saved - revision N"; a pending edit (debounce) says "Not saved - revision N is safe" and building the header does not
// store it; an injected storage failure is sticky ("Save failed - revision N is safe", Retry save visible and wired to
// Edit > Retry save) until a commit succeeds; a second window on the same workspace is "Read-only"; legacy mode never
// shows a revision number; the header equals the Qt-free core function for its input; the classic window has no
// header and keeps its status-bar badge; no network object exists after refreshes.
#include "mg_test_main.h"
#include <QAction>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QStackedWidget>
#include <QTabBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include "document.h"
#include "accessible_naming.h"
#include "mainwindow.h"
#include "panels.h"
#include "midigenesis/qt/providersettings.h"
#include "project_header_bar.h"
#include "studio_shell.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Header Song";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
Status bump(Composition& c, int by) {
    c.tracks.front().notes[0].pitch += by;
    return okStatus();
}

// Independent oracle: the stored head sequence and history length, via a separate read-only open.
struct Stored {
    std::uint64_t sequence = 0;
    std::size_t versions = 0;
};
Stored readStored(const QString& dir) {
    Stored s;
    ws::SqliteOptions o;
    o.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open((dir + "/" + ws::kDatabaseFileName).toStdString(), o);
    if (!store.ok()) return s;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return s;
    auto snap = svc->snapshot("main");
    auto h = svc->history("main", ws::kMaxHistoryLimit);
    if (snap.ok()) s.sequence = snap->token.sequence;
    if (h.ok()) s.versions = h->size();
    return s;
}
MainWindow::Options opts(QTemporaryDir& d, const QString& shell, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    o.workspaceDir = workspace;
    o.autosaveDebounceMs = 0;
    return o;
}
ProjectHeaderBar* header(MainWindow& w) { return w.findChild<ProjectHeaderBar*>(QStringLiteral("projectHeader")); }
// The rendered header equals the core function's view of the bar's input (no second derivation in the widget).
bool matchesCore(ProjectHeaderBar* h) {
    const shell::HeaderView v = shell::buildProjectHeader(h->currentInput());
    return h->saveLabel()->text() == QString::fromStdString(v.saveState.text) &&
           h->revisionLabel()->text() == QString::fromStdString(v.revision.text) &&
           h->branchLabel()->text() == QString::fromStdString(v.branch.text) &&
           h->providersLabel()->text() == QString::fromStdString(v.providers.text) &&
           h->songLabel()->accessibleDescription().startsWith(QString::fromStdString(v.song.accessibleName));
}
}  // namespace

class TestProjectHeader : public QObject {
    Q_OBJECT
private slots:
    void headerAboveTabsInStudio2Only();
    void committedEditsShowStoredRevision();
    void pendingEditIsNotSavedAndNotStoredByHeader();
    void failureIsStickyWithRetry();
    void secondWindowIsReadOnly();
    void legacyNeverNumbers();
};

void TestProjectHeader::headerAboveTabsInStudio2Only() {
    QTemporaryDir d;
    {
        MainWindow classic(opts(d, QString()));
        QVERIFY(!header(classic));
        QVERIFY(classic.saveBadgeLabel());  // the classic status-bar badge stays
    }
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.show();
    ProjectHeaderBar* h = header(w);
    QVERIFY(h);
    QCOMPARE(w.studioShell()->projectHeader(), h);
    // outside every workspace page, above the tabs
    QVERIFY(!w.studioShell()->pages()->isAncestorOf(h));
    QVERIFY(h->isVisible());
    QVERIFY(h->mapTo(&w, QPoint(0, 0)).y() < w.studioShell()->workspaceTabs()->mapTo(&w, QPoint(0, 0)).y());
    for (QLabel* l : {h->songLabel(), h->branchLabel(), h->revisionLabel(), h->saveLabel(), h->draftsLabel(), h->providersLabel()}) {
        QVERIFY2(!spokenName(l).isEmpty(), qPrintable(l->objectName()));  // the label's text is spoken (MG-529)
        QVERIFY(!l->accessibleDescription().isEmpty());
        QVERIFY(!l->toolTip().isEmpty());
    }
    QCOMPARE(h->providersLabel()->text(), QStringLiteral("Offline"));
    QVERIFY(!h->retryButton()->isVisible());
    // choosing a provider in the Models panel shows it at once; nothing is contacted
    w.models()->setProvider(qt::ProviderChoice::Claude);
    QCOMPARE(h->providersLabel()->text(), QStringLiteral("Claude"));
    w.models()->setProvider(qt::ProviderChoice::Offline);
    QCOMPARE(h->providersLabel()->text(), QStringLiteral("Offline"));
    QVERIFY(matchesCore(h));
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestProjectHeader::committedEditsShowStoredRevision() {
    QTemporaryDir d;
    const QString ws = d.filePath("song.mgworkspace");
    MainWindow w(opts(d, QStringLiteral("studio2"), ws));
    QVERIFY(w.document()->attached());
    ProjectHeaderBar* h = header(w);
    QVERIFY(h);
    w.document()->setComposition(seed(), "seed");
    QCOMPARE(h->songLabel()->text(), QStringLiteral("Header Song"));
    QCOMPARE(h->branchLabel()->text(), QStringLiteral("main (accepted)"));
    for (int i = 1; i <= 5; ++i) {
        QVERIFY(w.document()->apply("edit", [i](Composition& c) { return bump(c, i); }));
        QVERIFY(!w.document()->hasPendingEdits());
        const Stored s = readStored(ws);
        QVERIFY(s.sequence > 0);
        QCOMPARE(h->revisionLabel()->text(), QStringLiteral("Revision %1").arg(s.sequence));
        QCOMPARE(h->saveLabel()->text(), QStringLiteral("Saved - revision %1").arg(s.sequence));
        QCOMPARE(h->view().savedRevision.value_or(0), s.sequence);
        QVERIFY(matchesCore(h));
    }
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestProjectHeader::pendingEditIsNotSavedAndNotStoredByHeader() {
    QTemporaryDir d;
    const QString ws = d.filePath("pending.mgworkspace");
    auto o = opts(d, QStringLiteral("studio2"), ws);
    o.autosaveDebounceMs = 2000;  // long enough that nothing is stored during the check
    MainWindow w(o);
    ProjectHeaderBar* h = header(w);
    QVERIFY(h);
    w.document()->setComposition(seed(), "seed");
    QVERIFY(w.document()->flushAutosave());
    const Stored before = readStored(ws);
    QVERIFY(w.document()->apply("edit", [](Composition& c) { return bump(c, 2); }));
    QVERIFY(w.document()->hasPendingEdits());
    h->refresh();
    h->refresh();
    QVERIFY(w.document()->hasPendingEdits());  // the header did not store the edit
    QCOMPARE(readStored(ws).versions, before.versions);
    QCOMPARE(h->saveLabel()->text(), QStringLiteral("Not saved - revision %1 is safe").arg(before.sequence));
    QCOMPARE(h->revisionLabel()->text(), QStringLiteral("Revision %1").arg(before.sequence));
    QVERIFY(!h->view().savedRevision.has_value());
    QVERIFY(w.document()->flushAutosave());
    const Stored after = readStored(ws);
    QCOMPARE(after.versions, before.versions + 1);
    QCOMPARE(h->saveLabel()->text(), QStringLiteral("Saved - revision %1").arg(after.sequence));
}

void TestProjectHeader::failureIsStickyWithRetry() {
    QTemporaryDir d;
    const QString ws = d.filePath("fail.mgworkspace");
    MainWindow w(opts(d, QStringLiteral("studio2"), ws));
    w.show();
    ProjectHeaderBar* h = header(w);
    QVERIFY(h);
    w.document()->setComposition(seed(), "seed");
    const Stored before = readStored(ws);
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&w.document()->workspaceService()->store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
        return std::nullopt;
    });
    w.document()->apply("edit", [](Composition& c) { return bump(c, 1); });
    QCOMPARE(h->saveLabel()->text(), QStringLiteral("Save failed - revision %1 is safe").arg(before.sequence));
    QVERIFY(h->saveLabel()->toolTip().contains(QStringLiteral("simulated I/O error")));
    QVERIFY(h->retryButton()->isVisible());
    QVERIFY(h->view().retryOffered);
    // sticky: a refresh without a successful commit keeps it
    h->refresh();
    QVERIFY(h->saveLabel()->text().startsWith(QStringLiteral("Save failed")));
    QVERIFY(!h->saveLabel()->text().contains(QStringLiteral("Saved")));
    sql->setStatementHookForTest({});
    QTest::mouseClick(h->retryButton(), Qt::LeftButton);  // the same path as Edit > Retry save
    const Stored after = readStored(ws);
    QCOMPARE(after.versions, before.versions + 1);
    QCOMPARE(h->saveLabel()->text(), QStringLiteral("Saved - revision %1").arg(after.sequence));
    QVERIFY(!h->retryButton()->isVisible());
}

void TestProjectHeader::secondWindowIsReadOnly() {
    QTemporaryDir d, d2;
    const QString ws = d.filePath("shared.mgworkspace");
    MainWindow first(opts(d, QStringLiteral("studio2"), ws));
    first.document()->setComposition(seed(), "seed");
    const Stored s = readStored(ws);
    MainWindow second(opts(d2, QStringLiteral("studio2"), ws));
    QVERIFY(second.document()->workspaceReadOnly());
    ProjectHeaderBar* h = header(second);
    QVERIFY(h);
    QCOMPARE(h->saveLabel()->text(), QStringLiteral("Read-only"));
    QCOMPARE(h->revisionLabel()->text(), QStringLiteral("Revision %1").arg(s.sequence));
    QVERIFY(!h->retryButton()->isVisible());
}

void TestProjectHeader::legacyNeverNumbers() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    ProjectHeaderBar* h = header(w);
    QVERIFY(h);
    QCOMPARE(h->revisionLabel()->text(), QStringLiteral("No revisions (file mode)"));
    QVERIFY(w.document()->apply("edit", [](Composition& c) { c = seed(); return okStatus(); }));
    QCOMPARE(h->saveLabel()->text(), QStringLiteral("Not saved"));
    QVERIFY(w.saveProjectAs(d.filePath("song.mgproj")).ok());
    h->refresh();
    QCOMPARE(h->saveLabel()->text(), QStringLiteral("Saved to file"));
    QVERIFY(!h->view().savedRevision && !h->view().safeRevision);
    QVERIFY(matchesCore(h));
}

MG_QTEST_MAIN(test_project_header, TestProjectHeader)
#include "test_project_header.moc"
