// MG-342 manual edit autosave in the studio, on a real SQLite song workspace in a temporary directory: a completed edit
// is shown at once but stored only after the debounce (driven by the document's QTimer and real elapsed time), a burst
// is stored after the pause as one durable write holding one version per edit (owner decision 2026-12-01, "Separate
// undo steps": a compose and an edit 100 ms later are two undo steps, also after reopening), previews are never stored, undo and revisionToken() store pending edits first, the badge says
// "saved" only with the stored head's version (read back by reopening the workspace), the studio window shows the badge
// with an accessible name and a Retry save action that is disabled unless a store failed, and legacy mode never names
// a version. Process-level only: no power-cut claim.
#include "mg_test_main.h"
#include <QAction>
#include <QLabel>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <optional>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Autosave";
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
std::string canon(const Composition& c) { return toJson(c).dump(); }

// Independent oracle: open the workspace database read-only and read the stored head and history length.
struct Stored {
    std::uint64_t sequence = 0;
    std::size_t versions = 0;
    std::string score;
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
    if (snap.ok()) {
        s.sequence = snap->token.sequence;
        s.score = canon(snap->envelope.score);
    }
    if (h.ok()) s.versions = h->size();
    return s;
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
}  // namespace

class TestStudioAutosave : public QObject {
    Q_OBJECT
private slots:
    void debouncedStoreAndBadge();
    void previewIsTransient();
    void undoAndTokenFlushFirst();
    void windowBadgeAndLegacy();
    void closeStoresPendingOrRefuses();
    void separateUndoStepsWithDefaultPause();
    void offThreadStoreIsHonest();  // MG-547 fix of the MG-545 drag-release measurement
    void newerEditSurvivesRefusal_data();
    void newerEditSurvivesRefusal();  // MG-4265
    void messageNamesUnsavedOnly();   // MG-4265
};

// MG-547: with a debounce the completed edit is stored on the workspace writer thread; every badge state observed while
// a change is not stored is "Unsaved changes" or "Saving...", never "Saved"; one version per gesture; the shown song
// object keeps its address after the store (views keep valid references); an edit made while a store is in flight is
// stored afterwards as its own version.
void TestStudioAutosave::offThreadStoreIsHonest() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(!doc.storesOffUiThread());  // debounce 0: stored at once on this thread (MG-327)
    QVERIFY(doc.setAutosaveOptions({100, 2000}).ok());
    QVERIFY(doc.storesOffUiThread());
    const Stored s0 = readStored(ws);
    int dishonest = 0, sawSaving = 0;
    QObject guard;
    connect(&doc, &StudioDocument::saveStateChanged, &guard, [&] {
        const auto b = doc.saveBadge();
        if (doc.hasPendingEdits() && b.state == ws::BadgeState::Saved) ++dishonest;
        if (b.state == ws::BadgeState::Saving) ++sawSaving;
    });
    QVERIFY(doc.apply("first", [](Composition& c) { return bump(c, 1); }));
    const Composition* shown = &doc.comp();
    const std::string first = canon(doc.comp());
    QTRY_VERIFY_WITH_TIMEOUT(doc.storeInFlight() || !doc.hasPendingEdits(), 5000);
    if (doc.storeInFlight()) {  // a second gesture while the first is being stored
        QCOMPARE(doc.saveBadge().state, ws::BadgeState::Saving);
        QVERIFY(doc.apply("second", [](Composition& c) { return bump(c, 2); }));
        shown = &doc.comp();
    }
    const std::string last = canon(doc.comp());
    QTRY_VERIFY_WITH_TIMEOUT(!doc.hasPendingEdits(), 10000);
    QCOMPARE(dishonest, 0);
    QVERIFY(sawSaving >= 1);
    const Stored s1 = readStored(ws);
    QCOMPARE(s1.score, last);
    QCOMPARE(s1.versions, s0.versions + (last == first ? 1u : 2u));  // one version per stored gesture copy
    QCOMPARE(doc.saveBadge().state, ws::BadgeState::Saved);
    QCOMPARE(doc.saveBadge().version.value_or(0), s1.sequence);
    QCOMPARE(&doc.comp(), shown);  // the same object stays shown after the store
    QVERIFY(doc.committedRevisionToken().startsWith(QStringLiteral("w1-%1-").arg(s1.sequence)));
    // Undo right after an edit waits for the store, then appends the undo version.
    QVERIFY(doc.apply("third", [](Composition& c) { return bump(c, 3); }));
    QTRY_VERIFY_WITH_TIMEOUT(doc.storeInFlight() || !doc.hasPendingEdits(), 5000);
    doc.undo();
    QVERIFY(!doc.hasPendingEdits());
    const Stored s2 = readStored(ws);
    QCOMPARE(s2.versions, s1.versions + 2);
    QCOMPARE(s2.score, last);
}

// MG-4265: an edit made while the writer thread stores the one before it stays in the window when that store is refused
// or finds nothing to save. The newer edit is made at the moment the store starts, so the store is certainly still running.
// To find nothing to save it needs the database's write lock, which a second connection holds until the edit is made.
void TestStudioAutosave::newerEditSurvivesRefusal_data() {
    QTest::addColumn<QString>("first");
    QTest::addColumn<bool>("actionWaits");
    // Locked music is refused where the edit is made (MG-3931), so another edit that only the song folder refuses stands for
    // it here: a pitch that MIDI doesn't have. The core check of MG-4265 has the lock.
    QTest::newRow("refused by the folder") << QStringLiteral("refused") << false;
    QTest::newRow("refused by the folder, Undo waits") << QStringLiteral("refused") << true;
    QTest::newRow("changed elsewhere") << QStringLiteral("elsewhere") << false;
    QTest::newRow("nothing to save") << QStringLiteral("nothing") << false;
}

void TestStudioAutosave::newerEditSurvivesRefusal() {
    QFETCH(QString, first);
    QFETCH(bool, actionWaits);
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(doc.setAutosaveOptions({100, 2000}).ok());
    QVERIFY(doc.storesOffUiThread());
    auto store = ws::SqliteWorkspaceStore::open((ws + "/" + ws::kDatabaseFileName).toStdString(), ws::SqliteOptions{});
    QVERIFY(store.ok());

    QVERIFY(doc.apply("first", [&](Composition& c) {
        if (first == "elsewhere") c.tracks.front().notes[0].pitch += 1;
        if (first == "refused") c.tracks.front().notes[1].pitch += 100;
        return okStatus();
    }));
    if (first == "elsewhere") {
        auto svc = ws::WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto other = ws::DocumentBridge::attach(svc.value());
        QVERIFY(other.ok());
        Composition theirs = other->score();
        theirs.tracks.front().notes[3].pitch += 9;
        QVERIFY(other->edit(theirs, "other writer").ok());
    }
    const Stored before = readStored(ws);
    std::string newer;  // the song with both edits, read when the second one is made
    {
        std::optional<decltype(store.value()->write())> writeLock;
        if (first == "nothing") {
            writeLock.emplace(store.value()->write());
            QVERIFY(writeLock->ok());
        }
        // Undo as a click: an event of its own, handled before the store's answer because of its higher priority.
        struct Click : QObject {
            std::function<void()> go;
            void customEvent(QEvent*) override { go(); }
        } click;
        QString stoppedBy;
        bool clicked = false, stillThere = false;
        click.go = [&] {
            doc.undo();  // waits for the save, is stopped by its refusal, and leaves the newer edit to the timer
            stoppedBy = doc.lastErrorCode();
            stillThere = doc.hasPendingEdits();
            clicked = true;
        };
        bool started = false;
        bool made = false;
        const auto onStart = connect(&doc, &StudioDocument::saveStateChanged, &doc, [&] {
            if (started || !doc.storeInFlight()) return;
            started = true;
            made = doc.apply("second", [&](Composition& c) {
                if (first == "refused") c.tracks.front().notes[1].pitch -= 100;  // puts it right
                c.tracks.front().notes[2].pitch += 2;
                return okStatus();
            }) && doc.storeInFlight();
            newer = canon(doc.comp());
            if (actionWaits) QCoreApplication::postEvent(&click, new QEvent(QEvent::User), Qt::HighEventPriority);
        });
        QTRY_VERIFY_WITH_TIMEOUT(started, 3000);
        QVERIFY(disconnect(onStart));
        QVERIFY(made);
        if (first == "nothing") QVERIFY(doc.storeInFlight());
        if (actionWaits) {
            QTRY_VERIFY_WITH_TIMEOUT(clicked, 3000);
            QCOMPARE(stoppedBy, QStringLiteral("ws.envelope.score"));
            QVERIFY(stillThere);
        }
    }  // the write lock is given back: the store runs now
    QTRY_VERIFY_WITH_TIMEOUT(!doc.storeInFlight(), 10000);
    QCOMPARE(canon(doc.comp()), newer);
    if (first == "elsewhere") {
        QTest::qWait(500);  // well past the pause: the timer doesn't try it
        QVERIFY(doc.hasPendingEdits());
        QCOMPARE(canon(doc.comp()), newer);
        QCOMPARE(doc.saveBadge().state, ws::BadgeState::Failed);
        QCOMPARE(readStored(ws).score, before.score);
        QCOMPARE(readStored(ws).versions, before.versions);
        // MG-4132: held edits are kept: the words of the next action name them, and Undo takes them out.
        const QString words = doc.storePendingEdits();
        QVERIFY2(words.contains("(first; second)") && words.contains("Undo takes them out"), qPrintable(words));
        doc.undo();
        QVERIFY(!doc.hasPendingEdits());
        QCOMPARE(canon(doc.comp()), before.score);
        QVERIFY(doc.saveBadge().state != ws::BadgeState::Failed);
        return;
    }
    QTRY_VERIFY_WITH_TIMEOUT(!doc.hasPendingEdits(), 5000);  // saved by the timer, without another step
    const Stored after = readStored(ws);
    QCOMPARE(after.score, newer);
    QCOMPARE(after.versions, before.versions + 1);
    QCOMPARE(canon(doc.comp()), newer);
    QCOMPARE(doc.saveBadge().state, ws::BadgeState::Saved);
}

// MG-4265: the message before an action names the edits that are unsaved after the attempt. The first edit arrived
// although its save was reported as failed; only the second one is unsaved.
void TestStudioAutosave::messageNamesUnsavedOnly() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(doc.setAutosaveOptions({2000, 10000}).ok());
    doc.setOffThreadStoreAllowed(false);
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&doc.workspaceService()->store());
    QVERIFY(sql);
    QVERIFY(doc.apply("raise first", [](Composition& c) { return bump(c, 1); }));
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::After && s.sql == "COMMIT") return Error{"ws.store.io", "acknowledgement lost"};
        return std::nullopt;
    });
    QVERIFY(!doc.flushAutosave());
    sql->setStatementHookForTest({});
    auto store = ws::SqliteWorkspaceStore::open((ws + "/" + ws::kDatabaseFileName).toStdString(), ws::SqliteOptions{});
    QVERIFY(store.ok());
    auto svc = ws::WorkspaceService::open(*store.value());
    QVERIFY(svc.ok());
    auto other = ws::DocumentBridge::attach(svc.value());
    QVERIFY(other.ok());
    Composition theirs = other->score();
    theirs.tracks.front().notes[3].pitch += 9;
    QVERIFY(other->edit(theirs, "other writer").ok());
    QVERIFY(doc.apply("raise second", [](Composition& c) { c.tracks.front().notes[2].pitch += 2; return okStatus(); }));
    const std::string shown = canon(doc.comp());
    const QString why = doc.storePendingEdits();
    QVERIFY2(why.contains("raise second") && !why.contains("raise first"), qPrintable(why));
    QCOMPARE(canon(doc.comp()), shown);
    QCOMPARE(readStored(ws).score, canon(theirs));
}

void TestStudioAutosave::debouncedStoreAndBadge() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString ws = dir.filePath("song.mgworkspace");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    doc.setComposition(seed(), "seed");  // debounce 0 by default: stored at once (MG-327)
    const Stored s0 = readStored(ws);
    QCOMPARE(s0.score, canon(seed()));
    QCOMPARE(doc.saveBadge().state, ws::BadgeState::Saved);
    QCOMPARE(doc.saveBadge().version.value_or(0), s0.sequence);

    QVERIFY(doc.setAutosaveOptions({300, 2000}).ok());
    QVERIFY(!doc.setAutosaveOptions({5000, 6000}).ok());
    QSignalSpy badge(&doc, &StudioDocument::saveStateChanged);
    for (int i = 0; i < 5; ++i) QVERIFY(doc.apply("nudge", [](Composition& c) { return bump(c, 1); }));
    const std::string shown = canon(doc.comp());
    QVERIFY(doc.hasPendingEdits() && doc.dirty());
    QCOMPARE(doc.saveBadge().state, ws::BadgeState::Pending);
    QCOMPARE(QString::fromStdString(doc.saveBadge().text), QStringLiteral("Unsaved changes"));
    QCOMPARE(readStored(ws).versions, s0.versions);  // nothing stored yet
    QTRY_VERIFY_WITH_TIMEOUT(!doc.hasPendingEdits(), 5000);
    const Stored s1 = readStored(ws);
    QCOMPARE(s1.versions, s0.versions + 5);  // owner decision 2026-12-01: one version per edit, stored together
    QCOMPARE(s1.score, shown);
    QCOMPARE(doc.saveBadge().state, ws::BadgeState::Saved);
    QCOMPARE(doc.saveBadge().version.value_or(0), s1.sequence);  // names the stored head
    QCOMPARE(QString::fromStdString(doc.saveBadge().text), QStringLiteral("Saved (version %1)").arg(s1.sequence));
    QVERIFY(badge.count() >= 2);
}

void TestStudioAutosave::previewIsTransient() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(doc.setAutosaveOptions({100, 2000}).ok());
    const Stored s0 = readStored(ws);
    for (int i = 0; i < 200; ++i) {
        Composition p = doc.bridge()->score();
        bump(p, i % 12);
        doc.beginPreview(p);
    }
    QVERIFY(doc.previewing() && !doc.hasPendingEdits());
    QTest::qWait(400);  // well past the debounce
    QCOMPARE(readStored(ws).versions, s0.versions);
    QVERIFY(doc.saveBadge().state != ws::BadgeState::Pending);
    doc.cancelPreview();
    QCOMPARE(canon(doc.comp()), s0.score);
    QCOMPARE(readStored(ws).versions, s0.versions);
}

void TestStudioAutosave::undoAndTokenFlushFirst() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("song.mgworkspace");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(doc.setAutosaveOptions({2000, 2000}).ok());
    const Stored s0 = readStored(ws);
    QVERIFY(doc.apply("edit", [](Composition& c) { return bump(c, 5); }));
    QVERIFY(doc.hasPendingEdits());
    doc.undo();  // stores the edit, then appends the undo version
    QVERIFY(!doc.hasPendingEdits());
    const Stored s1 = readStored(ws);
    QCOMPARE(s1.versions, s0.versions + 2);
    QCOMPARE(s1.score, s0.score);

    QVERIFY(doc.apply("edit again", [](Composition& c) { return bump(c, 2); }));
    const std::string shown = canon(doc.comp());
    const QString token = doc.revisionToken();  // reading the token stores the pending edit first
    QVERIFY(!doc.hasPendingEdits());
    const Stored s2 = readStored(ws);
    QCOMPARE(s2.score, shown);
    QVERIFY(token.startsWith(QStringLiteral("w1-%1-").arg(s2.sequence)));
}

void TestStudioAutosave::windowBadgeAndLegacy() {
    QTemporaryDir dir;
    {
        MainWindow legacy(opts(dir));  // legacy mode: no version ever named
        auto* label = legacy.saveBadgeLabel();
        QVERIFY(label);
        QCOMPARE(label->objectName(), QStringLiteral("saveBadge"));
        QVERIFY(!legacy.document()->saveBadge().version);
        legacy.document()->setComposition(seed(), "seed");
        QCOMPARE(label->text(), QStringLiteral("Unsaved changes"));
        QCOMPARE(label->accessibleName(), QStringLiteral("Save status: Unsaved changes"));
        QVERIFY(!legacy.retrySaveAction()->isEnabled());
    }
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("win.mgworkspace");
    MainWindow w(o);
    QVERIFY(w.document()->attached());
    auto* label = w.saveBadgeLabel();
    QVERIFY(w.document()->apply("seed", [](Composition& c) { c = seed(); return okStatus(); }));
    QCOMPARE(label->text(), QStringLiteral("Unsaved changes"));  // window debounce 500 ms
    QTRY_VERIFY_WITH_TIMEOUT(label->text().startsWith(QStringLiteral("Saved (version ")), 5000);
    const Stored s = readStored(o.workspaceDir);
    QCOMPARE(label->text(), QStringLiteral("Saved (version %1)").arg(s.sequence));
    QCOMPARE(label->accessibleName(), QStringLiteral("Save status: Saved (version %1)").arg(s.sequence));
    QVERIFY(!w.retrySaveAction()->isEnabled());
    QCOMPARE(w.retrySaveAction()->objectName(), QStringLiteral("actionRetrySave"));
}

// US4/AC2: closing stores a pending edit first; when that store fails the close is refused (decider: cancel) and the
// badge says the save failed - nothing claims "saved".
void TestStudioAutosave::closeStoresPendingOrRefuses() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("close.mgworkspace");
    {
        MainWindow w(o);
        w.show();
        QVERIFY(w.document()->apply("seed", [](Composition& c) { c = seed(); return okStatus(); }));
        QVERIFY(w.document()->hasPendingEdits());
        QVERIFY(w.close());  // stored before closing, without waiting for the debounce
        QCOMPARE(readStored(o.workspaceDir).score, canon(seed()));
    }
    MainWindow w(o);
    w.show();
    const Stored before = readStored(o.workspaceDir);
    QVERIFY(w.document()->apply("edit", [](Composition& c) { return bump(c, 3); }));
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&w.document()->workspaceService()->store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
        return std::nullopt;
    });
    int asked = 0;
    w.setCloseDecider([&] { ++asked; return 2; });  // cancel
    QVERIFY(!w.close());
    QCOMPARE(asked, 1);
    QVERIFY(w.isVisible() && w.document()->hasPendingEdits());
    QCOMPARE(w.document()->saveBadge().state, ws::BadgeState::Failed);
    QVERIFY(w.saveBadgeLabel()->text().startsWith(QStringLiteral("Save failed: ")));
    QVERIFY(w.retrySaveAction()->isEnabled());
    QVERIFY(!w.document()->criticalPersistenceAvailable());
    QCOMPARE(readStored(o.workspaceDir).versions, before.versions);
    sql->setStatementHookForTest({});
    w.retrySaveAction()->trigger();  // explicit retry stores the edit
    QVERIFY(!w.document()->hasPendingEdits());
    QCOMPARE(readStored(o.workspaceDir).versions, before.versions + 1);
    QVERIFY(w.saveBadgeLabel()->text().startsWith(QStringLiteral("Saved (version ")));
    QVERIFY(w.close());
}

// Owner decision 2026-12-01, "Separate undo steps": every person edit is its own undo step, even inside the autosave
// pause; durable saves still batch. Default 500 ms pause: compose, edit within 100 ms, undo -> exactly the edit is
// reverted and the compose remains; a second undo reverts the compose. The two versions are stored by one write
// transaction (COMMIT statements counted on the document's own connection) and appear separately after reopening.
void TestStudioAutosave::separateUndoStepsWithDefaultPause() {
    QTemporaryDir dir;
    const QString ws = dir.filePath("steps.mgworkspace");
    Composition composed = seed();
    composed.title = "Composed";
    for (auto& n : composed.tracks.front().notes) n.pitch += 12;
    std::string seeded, composedCanon, editedCanon;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(ws).ok());
        doc.setComposition(seed(), "seed");  // debounce 0 until options are set: stored at once
        seeded = canon(doc.comp());
        QVERIFY(doc.setAutosaveOptions(ws::AutosaveOptions{}).ok());  // the default 500 ms pause (MG-342)
        const Stored s0 = readStored(ws);
        QElapsedTimer t;
        t.start();
        doc.setComposition(composed, "Compose");
        composedCanon = canon(doc.comp());
        QVERIFY(doc.apply("move note", [](Composition& c) { return bump(c, 1); }));
        QVERIFY2(t.elapsed() < 100, "the edit must follow the compose within 100 ms");
        editedCanon = canon(doc.comp());
        QVERIFY(doc.hasPendingEdits());
        QCOMPARE(readStored(ws).versions, s0.versions);  // nothing stored inside the pause

        auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&doc.workspaceService()->store());
        QVERIFY(sql);
        int commits = 0;
        sql->setStatementHookForTest([&](const ws::StatementInfo& s) -> std::optional<Error> {
            if (s.phase == ws::StatementPhase::After && s.sql == "COMMIT") ++commits;
            return std::nullopt;
        });
        QVERIFY(doc.canUndo());
        doc.undo();  // stores the pending compose and edit (one write), then appends the undo version (one write)
        sql->setStatementHookForTest({});
        QCOMPARE(commits, 2);
        QVERIFY(!doc.hasPendingEdits());
        QCOMPARE(canon(doc.comp()), composedCanon);  // exactly the edit was reverted; the compose remains
        const Stored s1 = readStored(ws);
        QCOMPARE(s1.versions, s0.versions + 3);  // compose, edit, undo
        QCOMPARE(s1.score, composedCanon);
        QVERIFY(doc.canUndo());
        doc.undo();  // the second undo reverts the compose
        QCOMPARE(canon(doc.comp()), seeded);
        QVERIFY(doc.canRedo());
        doc.redo();  // redo brings the compose back (not the edit)
        QCOMPARE(canon(doc.comp()), composedCanon);
    }
    // Reopen: the compose and the edit are separate versions in the history, and undo/redo continue from the store.
    StudioDocument again;
    QVERIFY(again.attachWorkspace(ws).ok());
    QCOMPARE(canon(again.comp()), composedCanon);
    auto h = again.workspaceService()->history("main", 6);
    QVERIFY(h.ok());
    QStringList reasons;
    for (const auto& v : h.value()) reasons << QString::fromStdString(v.record.reason);
    const int edit = reasons.indexOf(QStringLiteral("move note"));
    const int comp = reasons.indexOf(QStringLiteral("Compose"));
    QVERIFY2(edit >= 0 && comp == edit + 1, qPrintable(reasons.join(QStringLiteral(" | "))));  // newest first: edit after compose
    auto editVersion = again.workspaceService()->snapshotAt(h.value()[static_cast<std::size_t>(edit)].record.id.str());
    auto composeVersion = again.workspaceService()->snapshotAt(h.value()[static_cast<std::size_t>(comp)].record.id.str());
    QVERIFY(editVersion.ok() && composeVersion.ok());
    QCOMPARE(canon(editVersion->envelope.score), editedCanon);
    QCOMPARE(canon(composeVersion->envelope.score), composedCanon);
    QVERIFY(again.canUndo());
    again.undo();  // the stored undo stack: back to the seed
    QCOMPARE(canon(again.comp()), seeded);
    QVERIFY(again.canRedo());
    again.redo();
    QCOMPARE(canon(again.comp()), composedCanon);
}

MG_QTEST_MAIN(test_studio_autosave, TestStudioAutosave)
#include "test_studio_autosave.moc"
