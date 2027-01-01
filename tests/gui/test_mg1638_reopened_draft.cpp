// MG-1638 (CAP-0229 AC-3) in the studio window (offscreen, real song folders in a temporary folder): a broken saved song text
// opens as a draft in the editor with one notice, and the song that opens is the accepted version; an unreadable draft is said
// in a writable window too and its bytes stay; an applied plan is no unsaved draft; the notice ends with a newer version; a
// switch of branch shows that branch's own draft and its own notice, and none that isn't true there. No model, no network, no provider.
#include "mg_test_main.h"
#include <QDir>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>

#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/draft_reopen.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/rescue_note.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan = "MGL 1\nCOMPOSITION \"Draft\"\nKEY C_MAJOR\nTEMPO 120\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n"
                    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n";
const char* kBroken = "MGL 1\nCOMPOSITION \"Draft\"\nKEY C_MAJOR\nTEMPO fast\n";

MainWindow::Options options(const QDir& d, const QString& song, const QString& shell = QStringLiteral("studio2")) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    o.workspaceDir = song;
    return o;
}

Composition music(int pitch) {
    Composition c;
    c.title = "Notes";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, pitch + i, 90});
    c.tracks.push_back(t);
    return c;
}
std::string canon(const Composition& c) { return toJson(c).dump(); }

// Works on the closed song folder through the service.
void withSong(const QString& song, const std::function<void(ws::WorkspaceService&)>& work) {
    QVERIFY(QDir().mkpath(song));
    const QString file = QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName));
    const bool isNew = !QFileInfo::exists(file);
    auto store = ws::SqliteWorkspaceStore::open(file.toStdString());
    QVERIFY(store.ok());
    auto service = isNew ? ws::WorkspaceService::create(*store.value(), "Notes") : ws::WorkspaceService::open(*store.value());
    QVERIFY(service.ok());
    work(service.value());
}
void twoVersions(ws::WorkspaceService& service) {
    auto bridge = ws::DocumentBridge::attach(service);
    QVERIFY(bridge.ok());
    QVERIFY(bridge->edit(music(60), "first").ok());
    QVERIFY(bridge->edit(music(64), "accepted").ok());
}

// Every notice about a saved draft, newest first, after the window has said what it says at an opening.
std::vector<shell::Notice> draftNotices(MainWindow& w) {
    QTest::qWait(50);
    std::vector<shell::Notice> out;
    if (auto* hub = w.findChild<NotificationHub*>())
        for (const auto& n : hub->center().notices())
            if (n.key.rfind("draft:", 0) == 0) out.push_back(n);
    return out;
}
}  // namespace

class TestMg1638ReopenedDraft : public QObject {
    Q_OBJECT
private slots:
    void brokenDraftOpensAsADraft() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace");
        std::uint64_t accepted = 0;
        withSong(song, [&](ws::WorkspaceService& s) {
            twoVersions(s);
            accepted = s.snapshot("main")->revision.sequence;
            QVERIFY(ws::saveDraft(s, "main", ws::kSongTextDraftKey, kBroken).ok());
        });
        {
            MainWindow w(options(d, song));
            w.show();
            QVERIFY2(w.document()->attached(), qPrintable(w.statusBar()->currentMessage()));
            QCOMPARE(canon(w.document()->comp()), canon(music(64)));
            QCOMPARE(w.mglEditor()->planText(), QString::fromLatin1(kBroken));
            auto said = draftNotices(w);
            QCOMPARE(int(said.size()), 1);
            QVERIFY(said[0].severity == shell::Severity::Warning && !said[0].resolved && said[0].count == 1);
            QVERIFY2(said[0].happened.find("has an error (line 4: ") != std::string::npos, said[0].happened.c_str());
            QVERIFY2(said[0].happened.find("The song you hear is version #" + std::to_string(accepted) + ".") != std::string::npos, said[0].happened.c_str());
            // The person changes the music: the notice named the older version, so it ends; the draft stays in the editor.
            QVERIFY(w.document()->setComposition(music(70), QStringLiteral("newer")));
            QTRY_VERIFY_WITH_TIMEOUT(draftNotices(w)[0].resolved, 5000);
            QCOMPARE(w.mglEditor()->planText(), QString::fromLatin1(kBroken));
            QVERIFY(w.close());
        }
        MainWindow again(options(d, song));  // kept: the next opening says it again
        again.show();
        QCOMPARE(int(draftNotices(again).size()), 1);
        QCOMPARE(canon(again.document()->comp()), canon(music(70)));
        QCOMPARE(again.mglEditor()->planText(), QString::fromLatin1(kBroken));
    }

    void classicWindowSaysItInTheStatusLine() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace");
        withSong(song, [&](ws::WorkspaceService& s) {
            twoVersions(s);
            QVERIFY(ws::saveDraft(s, "main", ws::kSongTextDraftKey, kBroken).ok());
        });
        MainWindow w(options(d, song, QStringLiteral("classic")));
        w.show();
        QTRY_VERIFY_WITH_TIMEOUT(w.statusBar()->currentMessage().contains(QStringLiteral("has an error (line 4: ")), 5000);
    }

    void unreadableDraftIsSaidAndKept() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace");
        QString record, hash;
        withSong(song, [&](ws::WorkspaceService& s) {
            twoVersions(s);
            auto c = s.checkpoint("main", ws::CheckpointReason::Manual, std::string("{not json"), ws::Actor::user());
            QVERIFY(c.ok() && c->draftHash);
            record = QString::fromStdString(c->id.str());
            hash = QString::fromStdString(*c->draftHash);
        });
        {
            MainWindow w(options(d, song));
            w.show();
            QVERIFY(w.document()->attached() && !w.document()->workspaceReadOnly());
            auto said = draftNotices(w);
            QCOMPARE(int(said.size()), 1);
            const QString text = QString::fromStdString(said[0].happened);
            QVERIFY2(text.contains(QStringLiteral("could not be read and was not restored")) && text.contains(record), qPrintable(text));
            QVERIFY(w.document()->setComposition(music(70), QStringLiteral("newer")));
            said = draftNotices(w);
            QVERIFY(said.size() == 1 && !said[0].resolved);  // stays until the person dismisses it
            QVERIFY(w.close());
        }
        withSong(song, [&](ws::WorkspaceService& s) {  // this session's own checkpoints went beside it, not over it
            auto reader = s.store().read();
            QVERIFY(reader.ok());
            auto bytes = reader.value()->blobs().get(hash.toStdString());
            QVERIFY(bytes.ok() && bytes.value() == "{not json");
        });
    }

    // The real song file lets one connection read once at a time (ws.store.busy), the store in memory doesn't: both reports are made on
    // the file. A draft whose stored bytes are damaged is reported as unreadable with its record, not as an error.
    void bothReportsOnTheSongFile() {
        QTemporaryDir tmp;
        const QString song = QDir(tmp.path()).filePath("song.mgworkspace");
        std::string record;
        withSong(song, [&](ws::WorkspaceService& s) {
            twoVersions(s);
            const auto c = ws::saveDraft(s, "main", ws::kSongTextDraftKey, kBroken);
            QVERIFY(c.ok());
            record = c->id.str();
            const auto draft = ws::draftReopenReport(s);
            QVERIFY2(draft.ok(), draft.ok() ? "" : draft.error().message.c_str());
            QVERIFY(draft->state == ws::DraftReopenState::Broken);
            const auto note = ws::rescueNote(s, s.snapshot("main")->revision.id);
            QVERIFY2(note.ok(), note.ok() ? "" : note.error().message.c_str());
            QVERIFY(note->savedDrafts == 1 && note->unreadableDrafts == 0 && note->complete);
        });
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", "mg1638-damage");
            db.setDatabaseName(QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("UPDATE blobs SET data = zeroblob(length(data)) WHERE kind = 'draft'")));
            QCOMPARE(q.numRowsAffected(), 1);
            q.finish();
            db.close();
        }
        QSqlDatabase::removeDatabase("mg1638-damage");
        withSong(song, [&](ws::WorkspaceService& s) {
            const auto draft = ws::draftReopenReport(s);
            QVERIFY2(draft.ok(), draft.ok() ? "" : draft.error().message.c_str());
            QVERIFY(draft->state == ws::DraftReopenState::Unreadable);
            QVERIFY2(draft->sentence.find("could not be read and was not restored") != std::string::npos, draft->sentence.c_str());
            QVERIFY2(draft->sentence.find("(" + record + ")") != std::string::npos, draft->sentence.c_str());
            const auto note = ws::rescueNote(s, s.snapshot("main")->revision.id);
            QVERIFY(note.ok() && note->savedDrafts == 0 && note->unreadableDrafts == 1 && !note->complete);
        });
    }

    void appliedPlanIsNoUnsavedDraft() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace");
        withSong(song, [&](ws::WorkspaceService& s) {
            twoVersions(s);
            QVERIFY(ws::saveDraft(s, "main", ws::kSongTextDraftKey, kPlan).ok());
        });
        {
            MainWindow w(options(d, song));  // not applied yet: it is said, as information
            w.show();
            auto said = draftNotices(w);
            QCOMPARE(int(said.size()), 1);
            QVERIFY(said[0].severity == shell::Severity::Info && !said[0].resolved);
            QVERIFY2(said[0].happened.find("it has no error, but it isn't in the song yet") != std::string::npos, said[0].happened.c_str());
            QVERIFY(w.mglEditor()->previewPlan());
            QVERIFY2(w.mglEditor()->applyPlan() || w.mglEditor()->applyPlan(), qPrintable(w.mglEditor()->statusText()));  // MG-4123: the music was not made by this plan; the second Apply confirms
            QTRY_VERIFY_WITH_TIMEOUT(draftNotices(w)[0].resolved, 5000);
            QVERIFY(w.close());
        }
        MainWindow w(options(d, song));
        w.show();
        QCOMPARE(w.mglEditor()->planText(), QString::fromLatin1(kPlan));
        QCOMPARE(int(draftNotices(w).size()), 0);
    }

    void switchShowsTheBranchsOwnDraft() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace");
        const QString idea = QString::fromLatin1(kBroken), own = QString::fromLatin1(kPlan);
        withSong(song, [&](ws::WorkspaceService& s) {
            twoVersions(s);
            QVERIFY(s.createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            QVERIFY(ws::saveDraft(s, "idea", ws::kSongTextDraftKey, kBroken).ok());
        });
        MainWindow w(options(d, song));
        w.show();
        QCOMPARE(int(draftNotices(w).size()), 0);  // main has none
        w.mglEditor()->setPlanText(own);
        QVERIFY2(w.switchBranchInteractive("idea"), qPrintable(w.statusBar()->currentMessage()));
        QCOMPARE(w.mglEditor()->planText(), idea);
        auto said = draftNotices(w);
        QVERIFY(said.size() == 1 && !said[0].resolved && said[0].happened.find("it has an error") != std::string::npos);  // approved words 121 (decision 497)
        QVERIFY(w.document()->checkpointStage().ok());
        QCOMPARE(w.document()->draft("mgl.source").value_or(QString()), idea);  // main's text went over nothing
        QVERIFY(w.switchBranchInteractive("main"));
        QCOMPARE(w.mglEditor()->planText(), own);
        said = draftNotices(w);
        QVERIFY(said.size() == 1 && said[0].happened.find("it has no error, but it isn't in the song yet") != std::string::npos);
        QVERIFY(said[0].count == 1);
    }

    // The notice of a draft that can't be read belongs to its branch: it goes with a switch and comes back with the branch, until
    // the person dismisses it.
    void unreadableNoticeFollowsItsBranch() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace");
        withSong(song, [&](ws::WorkspaceService& s) {
            twoVersions(s);
            QVERIFY(s.createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            QVERIFY(s.checkpoint("main", ws::CheckpointReason::Manual, std::string("{not json"), ws::Actor::user()).ok());
        });
        MainWindow w(options(d, song));
        w.show();
        auto said = draftNotices(w);
        QVERIFY(said.size() == 1 && !said[0].resolved && said[0].key == "draft:unreadable");
        QVERIFY2(w.switchBranchInteractive("idea"), qPrintable(w.statusBar()->currentMessage()));
        said = draftNotices(w);
        QVERIFY(said.size() == 1 && said[0].resolved);
        QVERIFY(w.switchBranchInteractive("main"));
        said = draftNotices(w);
        QVERIFY(said.size() == 1 && !said[0].resolved);
        QVERIFY2(said[0].happened.find("could not be read and was not restored") != std::string::npos, said[0].happened.c_str());
        auto* hub = w.findChild<NotificationHub*>();
        QVERIFY(hub && hub->center().dismiss(said[0].id));
        QVERIFY(w.switchBranchInteractive("idea") && w.switchBranchInteractive("main"));
        said = draftNotices(w);
        QVERIFY(said.size() == 1 && said[0].resolved);
    }

    // The list of branches offers the one in front first: choosing it is no switch and says nothing again.
    void branchInFrontRepeatsNothing() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        const QString song = d.filePath("song.mgworkspace");
        withSong(song, [&](ws::WorkspaceService& s) {
            twoVersions(s);
            QVERIFY(ws::saveDraft(s, "main", ws::kSongTextDraftKey, kBroken).ok());
        });
        MainWindow w(options(d, song));
        w.show();
        auto said = draftNotices(w);
        QVERIFY(said.size() == 1 && !said[0].resolved);
        auto* hub = w.findChild<NotificationHub*>();
        QVERIFY(hub && hub->center().dismiss(said[0].id));
        QVERIFY(w.switchBranchInteractive("main"));
        said = draftNotices(w);
        QVERIFY(said.size() == 1 && said[0].resolved);
    }

    // A read-only song keeps nothing, so a typed text stays in the editor: the other branch's draft is named, not called restored.
    void typedTextInAReadOnlySongIsNotCalledRestored() {
        QTemporaryDir tmp, second;
        const QDir d(tmp.path()), d2(second.path());
        const QString song = d.filePath("song.mgworkspace"), typed = QStringLiteral("typed here");
        withSong(song, [&](ws::WorkspaceService& s) {
            twoVersions(s);
            QVERIFY(s.createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            QVERIFY(ws::saveDraft(s, "idea", ws::kSongTextDraftKey, kBroken).ok());
        });
        MainWindow owner(options(d, song));
        MainWindow w(options(d2, song));
        w.show();
        QVERIFY(!owner.document()->workspaceReadOnly() && w.document()->workspaceReadOnly());
        QVERIFY(w.switchBranchInteractive("idea"));  // nothing typed: the draft goes into the editor
        QCOMPARE(w.mglEditor()->planText(), QString::fromLatin1(kBroken));
        auto said = draftNotices(w);
        QVERIFY(said.size() == 1 && said[0].happened.find("was restored to the editor") != std::string::npos);
        QVERIFY(w.switchBranchInteractive("main"));
        w.mglEditor()->setPlanText(typed);
        QVERIFY(w.switchBranchInteractive("idea"));
        QCOMPARE(w.mglEditor()->planText(), typed);
        said = draftNotices(w);
        QVERIFY(said.size() == 1 && !said[0].resolved);
        QVERIFY2(said[0].happened.find("restored to the editor") == std::string::npos, said[0].happened.c_str());
        QVERIFY2(said[0].happened.find("The editor keeps the text you typed") != std::string::npos, said[0].happened.c_str());
        QVERIFY(said[0].happened.find("The song you hear is version #") != std::string::npos);
    }
};

MG_QTEST_MAIN(test_mg1638_reopened_draft, TestMg1638ReopenedDraft)
#include "test_mg1638_reopened_draft.moc"
