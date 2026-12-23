// MG-327 document bridge in the studio: StudioDocument attached to a real SQLite workspace (temporary directory) - each
// gesture is one committed version, reopening reproduces the exact score, approvals with a stale base token are refused
// in both modes, locked material is refused on both paths, undo/redo append versions, .mgproj export reads the head,
// a second document on a locked workspace opens read-only, and the composer session approves through the document.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QMessageBox>
#include <QSignalSpy>
#include <QTimer>
#include <QTemporaryDir>
#include <QtTest>

#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Bridge";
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
Status bump(Composition& c, std::size_t note, int by) {
    c.tracks.front().notes[note].pitch += by;
    return okStatus();
}
std::string canon(const Composition& c) { return toJson(c).dump(); }
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Session fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";
// Answers the next modal message box (offscreen): records its buttons and clicks the one whose text is `click`.
void answerNextBox(QStringList* buttons, bool* seen, const QString& click, int tries = 400) {
    QTimer::singleShot(10, qApp, [=] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box) {
            if (tries > 0) answerNextBox(buttons, seen, click, tries - 1);
            return;
        }
        *seen = true;
        QAbstractButton* target = nullptr;
        for (QAbstractButton* b : box->buttons()) {
            const QString t = b->text().remove(QLatin1Char('&'));
            *buttons << t;
            if (t == click) target = b;
        }
        if (!target) target = box->escapeButton() ? box->escapeButton() : box->button(QMessageBox::Cancel);
        if (target) target->click();
        else box->reject();
    });
}
}  // namespace

class TestDocumentWorkspace : public QObject {
    Q_OBJECT
private slots:
    void editsAreVersionsAndReopen();
    void approvalSharesStaleAndLockChecks();
    void legacyModeTokenAndApproval();
    void undoRedoExportAndReadOnly();
    void composerSessionApprovesThroughDocument();
    void newOnAttachedSongDoesNotEmptyMain();
    void refusedSongIsNotAnnounced();
    void recoveredSongIsAnnounced();
};

void TestDocumentWorkspace::editsAreVersionsAndReopen() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string expected;
    {
        StudioDocument doc;
        QVERIFY(!doc.attached());
        auto st = doc.attachWorkspace(dir.path(), "Bridge song");
        QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
        QVERIFY(doc.attached() && !doc.workspaceReadOnly());
        QSignalSpy spy(&doc, &StudioDocument::changed);
        doc.setComposition(seed(), "seed");
        const QString t0 = doc.revisionToken();
        QVERIFY(t0.startsWith("w1-"));
        QVERIFY(doc.apply("raise", [](Composition& c) { return bump(c, 0, 1); }));
        QVERIFY(doc.apply("raise more", [](Composition& c) { return bump(c, 1, 2); }));
        QCOMPARE(spy.count(), 3);  // one notification per committed version
        QVERIFY(doc.revisionToken() != t0);
        QVERIFY(!doc.dirty());     // every success is committed
        // A no-change gesture is not a failure and creates no version.
        const QString t2 = doc.revisionToken();
        QVERIFY(doc.apply("nothing", [](Composition&) { return okStatus(); }));
        QCOMPARE(doc.revisionToken(), t2);
        // A failing op leaves the head unchanged.
        QString err;
        QVERIFY(!doc.apply("fail", [](Composition&) { return Status::fail("x.fail", "nope"); }, &err));
        QCOMPARE(doc.revisionToken(), t2);
        expected = canon(doc.comp());
    }
    StudioDocument reopened;
    QVERIFY(reopened.attachWorkspace(dir.path()).ok());
    QCOMPARE(canon(reopened.comp()), expected);
    // MG-379: undo is durable - the reopened document undoes the last committed gesture ("raise more").
    QVERIFY(reopened.canUndo() && !reopened.canRedo());
    const QString beforeUndo = reopened.revisionToken();
    reopened.undo();
    QVERIFY(reopened.revisionToken() != beforeUndo && reopened.canRedo());
    QVERIFY(canon(reopened.comp()) != expected);
    reopened.redo();
    QCOMPARE(canon(reopened.comp()), expected);
}

void TestDocumentWorkspace::approvalSharesStaleAndLockChecks() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    doc.setComposition(seed(), "seed");
    // A proposal prepared against the current version.
    const QString base = doc.revisionToken();
    Composition proposal = doc.comp();
    bump(proposal, 3, 5);
    // The person edits meanwhile: the old proposal is stale.
    QVERIFY(doc.apply("manual", [](Composition& c) { return bump(c, 0, 1); }));
    const QString head = doc.revisionToken();
    QString err;
    QVERIFY(!doc.approve(proposal, base, "approve old", &err));
    QCOMPARE(doc.lastErrorCode(), QString("ws.service.stale"));
    QCOMPARE(doc.revisionToken(), head);
    // Lock note 1, then a manual edit and an approval of it are both refused by the same lock check.
    QVERIFY(doc.apply("lock", [](Composition& c) { c.tracks.front().notes[1].locked = true; return okStatus(); }));
    const QString locked = doc.revisionToken();
    QVERIFY(!doc.apply("edit locked", [](Composition& c) { return bump(c, 1, 1); }));
    QCOMPARE(doc.lastErrorCode(), QString("ws.service.locked"));
    Composition touchLocked = doc.comp();
    bump(touchLocked, 1, 1);
    QVERIFY(!doc.approve(touchLocked, locked, "approve locked", &err));
    QCOMPARE(doc.lastErrorCode(), QString("ws.service.locked"));
    QCOMPARE(doc.revisionToken(), locked);
    // A current approval of free material succeeds.
    Composition ok = doc.comp();
    bump(ok, 2, 1);
    QVERIFY(doc.approve(ok, locked, "approve free", &err));
    QCOMPARE(canon(doc.comp()), canon(ok));
    QVERIFY(doc.lastErrorCode().isEmpty());
    QVERIFY(!doc.approve(ok, "garbage", "bad token", &err));
    QCOMPARE(doc.lastErrorCode(), QString("ws.bridge.token"));
}

void TestDocumentWorkspace::legacyModeTokenAndApproval() {
    StudioDocument doc;  // legacy (no workspace): behaviour as before plus a session token
    const QString t0 = doc.revisionToken();
    QVERIFY(t0.startsWith("legacy-"));
    doc.setComposition(seed(), "seed");
    const QString t1 = doc.revisionToken();
    QVERIFY(t1 != t0 && doc.dirty());
    Composition proposal = doc.comp();
    bump(proposal, 0, 3);
    QVERIFY(doc.apply("manual", [](Composition& c) { return bump(c, 1, 1); }));
    QString err;
    QVERIFY(!doc.approve(proposal, t1, "stale", &err));
    QCOMPARE(doc.lastErrorCode(), QString("ws.service.stale"));
    Composition fresh = doc.comp();
    bump(fresh, 0, 3);
    QVERIFY(doc.approve(fresh, doc.revisionToken(), "current", &err));
    QCOMPARE(canon(doc.comp()), canon(fresh));
    doc.undo();
    QVERIFY(canon(doc.comp()) != canon(fresh));
}

void TestDocumentWorkspace::undoRedoExportAndReadOnly() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    doc.setComposition(seed(), "seed");
    const std::string s0 = canon(doc.comp());
    QVERIFY(doc.apply("e1", [](Composition& c) { return bump(c, 0, 1); }));
    const std::string s1 = canon(doc.comp());
    QVERIFY(doc.canUndo());
    doc.undo();
    QCOMPARE(canon(doc.comp()), s0);
    QVERIFY(doc.canRedo());
    doc.redo();
    QCOMPARE(canon(doc.comp()), s1);
    // .mgproj export reads the head; the workspace stays authoritative (path not adopted, still attached).
    const QString file = dir.filePath("export.mgproj");
    QVERIFY(doc.save(file).ok());
    auto loaded = loadProject(file.toStdString());
    QVERIFY(loaded.ok());
    QCOMPARE(canon(loaded.value()), s1);
    QVERIFY(doc.attached() && doc.path().isEmpty());
    // Opening a .mgproj while attached imports it as one new version (no overwrite of history).
    const QString before = doc.revisionToken();
    QVERIFY(doc.load(file).ok());
    QVERIFY(doc.attached());
    QCOMPARE(doc.revisionToken(), before);  // identical content: no version
    // A second instance on the same workspace opens read-only and cannot write.
    StudioDocument second;
    auto st = second.attachWorkspace(dir.path());
    QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
    QVERIFY(second.workspaceReadOnly());
    QCOMPARE(canon(second.comp()), s1);
    QString err;
    QVERIFY(!second.apply("ro", [](Composition& c) { return bump(c, 0, 1); }, &err));
    QCOMPARE(second.lastErrorCode(), QString("ws.service.read_only"));
    QVERIFY(!err.isEmpty());
}

void TestDocumentWorkspace::composerSessionApprovesThroughDocument() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    QTRY_VERIFY_WITH_TIMEOUT(!p.isRunning(), 60000);
    QCoreApplication::processEvents();
    int row = -1;
    for (std::size_t i = 0; i < p.coordinator()->proposals().size(); ++i)
        if (p.coordinator()->proposals()[i].status == orch::ProposalStatus::Staged) { row = static_cast<int>(i); break; }
    QVERIFY2(row >= 0, "fixture staged no change");
    // The person edits the song after the session started: approving would overwrite it, so it is refused as stale.
    doc.setComposition(seed(), "manual work");
    const QString head = doc.revisionToken();
    QVERIFY(!p.approveRow(row));
    QVERIFY2(p.statusText().contains("ws.service.stale"), qPrintable(p.statusText()));
    QCOMPARE(doc.revisionToken(), head);
    QCOMPARE(canon(doc.comp()), canon(seed()));
}

// RP-178 F7-03: File > New in an open song workspace asks first; Cancel leaves main exactly as it was (no empty
// version), and only the explicit "Empty this song" choice records an empty version (earlier versions stay in history).
void TestDocumentWorkspace::newOnAttachedSongDoesNotEmptyMain() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow::Options o;
    o.settingsFile = dir.filePath("settings.ini");
    o.journalPath = dir.filePath("recovery.mgj");
    o.libraryPath = dir.filePath("library.sqlite");
    o.extensionDir = dir.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = dir.filePath("song.mgworkspace");
    MainWindow w(o);
    w.show();
    QVERIFY(w.document()->attached());
    QVERIFY(w.document()->apply("seed", [](Composition& c) { c = seed(); return okStatus(); }));
    QVERIFY(w.document()->flushAutosave());
    const std::string song = canon(w.document()->comp());
    const QString token = w.document()->revisionToken();
    auto* actionNew = w.findChild<QAction*>("actionNew");
    QVERIFY(actionNew);
    QStringList buttons;
    bool seen = false;
    answerNextBox(&buttons, &seen, QStringLiteral("Cancel"));
    actionNew->trigger();
    QTRY_VERIFY_WITH_TIMEOUT(seen, 5000);
    QCOMPARE(w.document()->revisionToken(), token);  // no new version on main
    QCOMPARE(canon(w.document()->comp()), song);
    QVERIFY(w.document()->attached());
    QVERIFY2(buttons.contains(QStringLiteral("Empty this song")), qPrintable(buttons.join('|')));
    // The explicit choice empties the song as one new version; Undo brings it back.
    buttons.clear();
    seen = false;
    answerNextBox(&buttons, &seen, QStringLiteral("Empty this song"));
    actionNew->trigger();
    QTRY_VERIFY_WITH_TIMEOUT(seen, 5000);
    QVERIFY(w.document()->revisionToken() != token);
    QVERIFY(w.document()->comp().tracks.empty());
    w.document()->undo();
    QCOMPARE(canon(w.document()->comp()), song);
    w.setCloseDecider([] { return 1; });
    QVERIFY(w.close());
}

// MG-1562: a song that the store refuses because of a lock is not shown, so nobody is told that another song is there.
// With a delay the new song is shown until the timer's store refuses it; then the last one is back, and that is told.
// MG-4132 FR-007: when the person saves, the refused song stays in the window; Undo brings the last one back, and tells.
// The other song has no lock where the song shown has one, so the window stores it as a lock change, and a lock change that
// also changes the locked note is refused as ws.service.lock_change_content (RP-179 C07 #6).
void TestDocumentWorkspace::refusedSongIsNotAnnounced() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    doc.setComposition(seed(), "seed");
    QVERIFY(doc.apply("lock", [](Composition& c) { c.tracks.front().notes[1].locked = true; return okStatus(); }));
    const std::string last = canon(doc.comp());
    Composition other = seed();
    other.title = "Another";
    bump(other, 1, 5);
    QSignalSpy told(&doc, &StudioDocument::songLoaded);
    doc.loadSong(other, "Import MIDI");
    QCOMPARE(doc.lastErrorCode(), QString("ws.service.lock_change_content"));
    QCOMPARE(canon(doc.comp()), last);
    QCOMPARE(told.count(), 0);
    doc.setOffThreadStoreAllowed(false);
    ws::AutosaveOptions later;
    later.debounceMs = 2000;
    QVERIFY(doc.setAutosaveOptions(later).ok());
    doc.loadSong(other, "Import MIDI");
    QCOMPARE(canon(doc.comp()), canon(other));
    QCOMPARE(told.count(), 1);
    QVERIFY(!doc.flushAutosave());
    QCOMPARE(doc.lastErrorCode(), QString("ws.service.lock_change_content"));
    QCOMPARE(canon(doc.comp()), canon(other));
    QCOMPARE(told.count(), 1);
    doc.undo();
    QCOMPARE(canon(doc.comp()), last);
    QCOMPARE(told.count(), 2);
    later.debounceMs = 100;
    QVERIFY(doc.setAutosaveOptions(later).ok());
    doc.loadSong(other, "Import MIDI");
    QCOMPARE(told.count(), 3);
    QTRY_COMPARE_WITH_TIMEOUT(canon(doc.comp()), last, 5000);
    QCOMPARE(told.count(), 4);
}

void TestDocumentWorkspace::recoveredSongIsAnnounced() {
    QTemporaryDir dir;
    const QString journal = dir.filePath("recovery.mgj");
    {
        StudioDocument before;
        before.setJournalPath(journal);
        before.setComposition(seed(), "seed");
        QVERIFY(before.autosave().ok());
    }
    StudioDocument doc;
    doc.setJournalPath(journal);
    QVERIFY(doc.hasRecovery());
    QSignalSpy told(&doc, &StudioDocument::songLoaded);
    QVERIFY(doc.recover().ok());
    QCOMPARE(canon(doc.comp()), canon(seed()));
    QCOMPARE(told.count(), 1);
}

MG_QTEST_MAIN(test_document_workspace, TestDocumentWorkspace)
#include "test_document_workspace.moc"
