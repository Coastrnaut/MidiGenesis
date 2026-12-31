// MG-4743: a song with a draft that can't be read still opens at its accepted version, says which draft that is, offers the older
// one and leaves the bytes as they are (specs/4743-mg-4743-damaged-draft-opens-accepted). The person's way: a real song folder on
// disk, its stored bytes damaged by this test, the studio window offscreen. No model, no network, no provider.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <string>
#include <vector>

#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/core/score.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/unreadable_drafts.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr const char* kKey = "mgl.source";
const std::string kOld = "MGL 1\nCOMPOSITION \"Older idea\"\n", kNew = "MGL 1\nCOMPOSITION \"Newest idea\"\n";

MainWindow::Options options(const QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");  // its list of notices holds the warning
    o.workspaceDir = song;
    return o;
}
QString dbFile(const QString& song) { return QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }

Composition music(int pitch) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.notes.push_back({c.allocateId(), 0, 480, pitch, 90});
    c.tracks.push_back(t);
    return c;
}

// Works on the closed song folder through the service.
void withSong(const QString& song, const std::function<void(ws::WorkspaceService&)>& work) {
    QVERIFY(QDir().mkpath(song));
    const bool isNew = !QFileInfo::exists(dbFile(song));
    auto store = ws::SqliteWorkspaceStore::open(dbFile(song).toStdString());
    QVERIFY(store.ok());
    auto service = isNew ? ws::WorkspaceService::create(*store.value(), "Drafts") : ws::WorkspaceService::open(*store.value());
    QVERIFY(service.ok());
    work(service.value());
}
// Main with two versions and the branch alt, which starts at the newest one.
void makeSong(const QString& song) {
    withSong(song, [](ws::WorkspaceService& s) {
        auto bridge = ws::DocumentBridge::attach(s);
        QVERIFY(bridge.ok() && bridge->edit(music(60), "first").ok() && bridge->edit(music(64), "accepted").ok());
        QVERIFY(s.createBranch("alt", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    });
}
void saveText(ws::WorkspaceService& s, const char* branch, const std::string& text, ws::CheckpointRecord* record) {
    auto r = ws::saveDraft(s, branch, kKey, text);
    QVERIFY(r.ok());
    if (record) *record = r.value();
}

// One statement on the song file; the first value of the first row, or the number of changed rows. A test may use it while a window
// holds the song: it waits for a write of the window, and it leaves the window's journal file alone.
QVariant onFile(const QString& song, const QString& sql, const QVariantList& values, bool windowOpen = false) {
    QVariant first;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4743_file"));
        db.setDatabaseName(dbFile(song));
        db.setConnectOptions(QStringLiteral("QSQLITE_BUSY_TIMEOUT=30000"));
        if (db.open()) {
            {
                QSqlQuery q(db);
                q.prepare(sql);
                for (const auto& v : values) q.addBindValue(v);
                if (q.exec()) first = q.next() ? q.value(0) : QVariant(q.numRowsAffected());
            }
            if (!windowOpen) {
                QSqlQuery wal(db);
                (void)wal.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE)"));
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4743_file"));
    return first;
}
QByteArray draftBytes(const QString& song, const ws::CheckpointRecord& r, bool windowOpen = false) {
    return onFile(song, QStringLiteral("SELECT data FROM blobs WHERE hash = ?"), {QString::fromStdString(*r.draftHash)}, windowOpen).toByteArray();
}
// Changes one byte of the stored draft, as a disk fault does.
void damage(const QString& song, const ws::CheckpointRecord& r, bool windowOpen = false) {
    QByteArray data = draftBytes(song, r, windowOpen);
    QVERIFY(!data.isEmpty());
    data[data.size() / 2] = static_cast<char>(data[data.size() / 2] ^ 0x01);
    QCOMPARE(onFile(song, QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"), {data, QString::fromStdString(*r.draftHash)}, windowOpen).toInt(), 1);
}
// Makes the record itself unusable: its time is no time any more. Every look at the drafts of its branch fails then.
// ';' sorts it before the other records of its hour, as if it were the newest one; '.' leaves it older.
void breakRecord(const QString& song, const ws::CheckpointRecord& r, bool windowOpen = false, const char* sign = ";") {
    QCOMPARE(onFile(song, QStringLiteral("UPDATE checkpoints SET created_at = replace(created_at, ':', ?) WHERE id = ?"),
                    {QString::fromLatin1(sign), QString::fromStdString(r.id.str())}, windowOpen).toInt(), 1);
}
QString timeOf(const QString& song, const ws::CheckpointRecord& r, bool windowOpen = false) {
    return onFile(song, QStringLiteral("SELECT created_at FROM checkpoints WHERE id = ?"), {QString::fromStdString(r.id.str())}, windowOpen).toString();
}
// The song file and its write-ahead journal as one value.
QByteArray songBytes(const QString& song) {
    QByteArray all;
    for (const QString& p : {dbFile(song), dbFile(song) + QStringLiteral("-wal")}) {
        QFile f(p);
        if (f.open(QIODevice::ReadOnly)) all += f.readAll();
        all += '\n';
    }
    return all;
}

// The warnings about drafts, newest first. The list also keeps every status line as information; those don't count.
QStringList warnings(MainWindow& w) {
    QStringList out;
    if (auto* hub = w.findChild<NotificationHub*>())
        for (const auto& n : hub->center().notices())
            // A warning only about the branch in front has a short title and its own key (MG-1638); the text is the same.
            if (const std::string& text = n.key == "draft:unreadable" ? n.happened : n.title;
                n.severity == shell::Severity::Warning && text.find("could not be read and was not restored") != std::string::npos)
                out << QString::fromStdString(text);
    return out;
}
// The warnings that the saved text could not be checked.
QStringList notChecked(MainWindow& w) {
    QStringList out;
    if (auto* hub = w.findChild<NotificationHub*>())
        for (const auto& n : hub->center().notices())
            if (n.severity == shell::Severity::Warning && n.title.rfind("The saved drafts of this branch could not be checked (", 0) == 0)
                out << QString::fromStdString(n.title);
    return out;
}
QString kept(quint64 sequence) {
    return QStringLiteral("). What is stored of them is kept in the song folder. The song you hear is version #%1.").arg(sequence);
}
QString named(const ws::CheckpointRecord& r, const char* branch) {
    return QString::fromStdString("The saved draft of branch '" + std::string(branch) + "' of " + ws::utcWords(r.createdAt) +
                                  " could not be read and was not restored. It can hold the song text, the brief and the composer session. "
                                  "What is stored of it is kept in the song folder (" + r.id.str() + ").");
}
QString older(const ws::CheckpointRecord& r, const char* end) {
    return QString::fromStdString(" An older saved draft of that branch, of " + ws::utcWords(r.createdAt) + ", " + end);
}
// Every song of these tests is heard at the newest version of its branch.
QString heard(quint64 sequence, const char* branch) {
    return QStringLiteral(" The song you hear is version #%1 of branch '%2'.").arg(sequence).arg(QLatin1String(branch));
}
QString status(MainWindow& w) { return w.statusBar()->currentMessage(); }
std::string notes(MainWindow& w) { return toJson(w.document()->comp()).dump(); }
struct Accepted {
    std::string notes;
    quint64 sequence = 0;
};
Accepted accepted(const QString& song, const char* branch) {
    Accepted out;
    withSong(song, [&](ws::WorkspaceService& s) {
        auto head = s.snapshot(branch);
        QVERIFY(head.ok());
        out = {toJson(head->envelope.score).dump(), head->revision.sequence};
    });
    return out;
}
void close(MainWindow& w) {
    w.setCloseDecider([] { return 1; });
    QVERIFY(w.close());
}
}  // namespace

class TestDamagedDraftOpens : public QObject {
    Q_OBJECT
private slots:
    // Stories 1 to 3 on the branch in front: the music, the older text, one warning, nothing stored, the same again next time.
    void damagedNewestDraftOpens() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song);
        ws::CheckpointRecord first, bad;
        withSong(song, [&](ws::WorkspaceService& s) {
            saveText(s, "main", kOld, &first);
            saveText(s, "main", kNew, &bad);
        });
        const Accepted expected = accepted(song, "main");
        damage(song, bad);
        const QByteArray before = songBytes(song);
        for (int opening = 0; opening < 2; ++opening) {
            MainWindow w(options(tmp, song));
            QVERIFY2(w.document()->attached(), qPrintable(status(w)));
            QCOMPARE(notes(w), expected.notes);
            QCOMPARE(w.mglEditor()->planText(), QString::fromStdString(kOld));
            QTRY_COMPARE(warnings(w).size(), 1);
            QCOMPARE(warnings(w).front(), named(bad, "main") + older(first, "is shown instead.") + heard(expected.sequence, "main"));
            QVERIFY2(status(w).contains(QStringLiteral("the song file is damaged")) &&
                         status(w).contains(QStringLiteral("A saved draft of branch 'main' could not be read; what is stored of it is kept.")),
                     qPrintable(status(w)));
            // The rule of MG-4049 holds for a draft too; its report says what the damaged part is.
            QVERIFY(w.document()->workspaceReadOnly());
            const QString problem = w.document()->songDamage().problems.join(QLatin1Char('\n'));
            QVERIFY2(problem.contains(QStringLiteral("a saved draft of branch 'main' of ")) && problem.contains(QString::fromStdString(bad.id.str())) &&
                         !problem.contains(QStringLiteral("no version uses it")),
                     qPrintable(problem));
            auto* edit = w.mglEditor()->findChild<QPlainTextEdit*>(QStringLiteral("mglText"));
            QVERIFY(edit);
            edit->moveCursor(QTextCursor::End);
            QTest::keyClick(edit, 'x');
            QString why;
            QVERIFY(!w.document()->apply(QStringLiteral("edit"), [](Composition& c) { c = music(67); return okStatus(); }, &why));
            QVERIFY2(why.contains(QStringLiteral("Not stored: the song file is damaged")), qPrintable(why));
            close(w);
        }
        QVERIFY(songBytes(song) == before);
    }

    // Story 1, scenarios 2 and 3: named at the opening on main; the switch succeeds and brings the older text, with no second warning.
    void damagedDraftOnAnotherBranch() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song);
        ws::CheckpointRecord first, bad;
        withSong(song, [&](ws::WorkspaceService& s) {
            saveText(s, "main", "main text", nullptr);
            saveText(s, "alt", kOld, &first);
            saveText(s, "alt", kNew, &bad);
        });
        const Accepted expected = accepted(song, "alt"), main = accepted(song, "main");
        damage(song, bad);
        const QByteArray before = songBytes(song);
        {
            MainWindow w(options(tmp, song));
            QCOMPARE(w.document()->activeBranch(), QStringLiteral("main"));
            QCOMPARE(w.mglEditor()->planText(), QStringLiteral("main text"));
            QTRY_COMPARE(warnings(w).size(), 1);
            QCOMPARE(warnings(w).front(),
                     named(bad, "alt") + older(first, "can be read; it is shown when you switch to that branch.") + heard(main.sequence, "main"));
            QVERIFY2(w.switchBranchInteractive("alt"), qPrintable(status(w)));
            QCOMPARE(notes(w), expected.notes);
            QCOMPARE(w.mglEditor()->planText(), QString::fromStdString(kOld));
            const QString said = QStringLiteral("A saved draft of branch 'alt' could not be read; what is stored of it is kept.");
            QTRY_VERIFY2(status(w).startsWith(QStringLiteral("Active branch: alt.")) && status(w).contains(said), qPrintable(status(w)));
            QCOMPARE(warnings(w).size(), 1);
            QVERIFY2(w.switchBranchInteractive("main"), qPrintable(status(w)));
            QTest::qWait(100);
            QVERIFY2(!status(w).contains(said), qPrintable(status(w)));
            close(w);
        }
        QVERIFY(songBytes(song) == before);
    }

    // Five damaged drafts, the last one named again by a pause, a start mark on top, and no older draft: the first record counts,
    // three are named, nothing is said about an older draft, and the editor is empty. The core functions on the same song file.
    void manyUnderNewerRecords() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song);
        const quint64 newest = accepted(song, "main").sequence;
        std::vector<ws::CheckpointRecord> bad(5);
        withSong(song, [&](ws::WorkspaceService& s) {
            for (std::size_t i = 0; i < bad.size(); ++i) saveText(s, "main", kNew + std::to_string(i), &bad[i]);
            const auto pause = s.checkpointKeepingDraft("main", ws::CheckpointReason::Stage, ws::Actor::user());
            QVERIFY(pause.ok() && pause.value().draftHash == bad.back().draftHash && !(pause.value().id == bad.back().id));
            QVERIFY(s.checkpoint("main", ws::CheckpointReason::Stage, ws::DraftBundle{}.dump(), ws::Actor::user()).ok());
        });
        for (const auto& r : bad) damage(song, r);
        const QByteArray before = songBytes(song);
        {
            MainWindow w(options(tmp, song));
            QCOMPARE(w.mglEditor()->planText(), QString());
            QTRY_COMPARE(warnings(w).size(), 1);
            QCOMPARE(warnings(w).front(), named(bad[4], "main") + ' ' + named(bad[3], "main") + ' ' + named(bad[2], "main") +
                                              QStringLiteral(" 2 more saved drafts could not be read.") + heard(newest, "main"));
            QVERIFY2(status(w).contains(QStringLiteral("5 saved drafts could not be read; what is stored of them is kept.")), qPrintable(status(w)));
            close(w);
        }
        QVERIFY(songBytes(song) == before);
        withSong(song, [&](ws::WorkspaceService& s) {
            const auto all = ws::damagedDrafts(s);
            QVERIFY2(all.ok(), all.ok() ? "" : all.error().message.c_str());
            QCOMPARE(all->size(), bad.size());
            QVERIFY(all->front().record.id == bad.back().id && all->front().damaged && !all->front().older);
            const auto restored = ws::restoredTexts(s, "main");
            QVERIFY(restored.ok());
            const auto here = ws::unreadableDrafts(s, "main", restored.value());
            QVERIFY(here.ok() && here->size() == bad.size() && here->front().record.id == bad.back().id);
            QVERIFY(!ws::saveDraft(s, "main", kKey, "over it").ok());  // nobody writes a new text over them
        });
    }

    // A draft that another program wrote as something else: whole bytes, no damage. The song opens for writing and says it.
    void noDraftAtAllOpensWritable() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song);
        const quint64 newest = accepted(song, "main").sequence;
        ws::CheckpointRecord first, strange;
        withSong(song, [&](ws::WorkspaceService& s) {
            saveText(s, "main", kOld, &first);
            const auto r = s.checkpoint("main", ws::CheckpointReason::Manual, "not a draft", ws::Actor::user());
            QVERIFY(r.ok());
            strange = r.value();
        });
        {
            MainWindow w(options(tmp, song));
            QVERIFY(!w.document()->workspaceReadOnly() && w.document()->songDamage().problems.isEmpty());
            QCOMPARE(w.mglEditor()->planText(), QString::fromStdString(kOld));
            QTRY_COMPARE(warnings(w).size(), 1);
            QCOMPARE(warnings(w).front(), named(strange, "main") + older(first, "is shown instead.") + heard(newest, "main"));
            close(w);
        }
        {  // that opening has stored the older text again, so it is the newest draft now and nothing is said any more
            MainWindow w(options(tmp, song));
            QTest::qWait(100);
            QCOMPARE(w.mglEditor()->planText(), QString::fromStdString(kOld));
            QVERIFY2(warnings(w).isEmpty() && !status(w).contains(QStringLiteral("could not be read")), qPrintable(status(w)));
            close(w);
        }
        QCOMPARE(draftBytes(song, strange), QByteArray("not a draft"));
    }

    // An older draft is damaged under a whole newest one: the newest is restored and nothing is said about an older one. A song
    // without damage says nothing.
    void songWithoutDamageSaysNothing() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song);
        const quint64 newest = accepted(song, "main").sequence;
        ws::CheckpointRecord bad;
        withSong(song, [&](ws::WorkspaceService& s) {
            saveText(s, "main", kOld, &bad);
            saveText(s, "main", kNew, nullptr);
        });
        {
            MainWindow w(options(tmp, song));
            QTest::qWait(100);
            QCOMPARE(w.mglEditor()->planText(), QString::fromStdString(kNew));
            QVERIFY(warnings(w).isEmpty() && !w.document()->workspaceReadOnly());
            QVERIFY2(!status(w).contains(QStringLiteral("could not be read")), qPrintable(status(w)));
            close(w);
        }
        damage(song, bad);
        MainWindow w(options(tmp, song));
        QCOMPARE(w.mglEditor()->planText(), QString::fromStdString(kNew));
        QTRY_COMPARE(warnings(w).size(), 1);
        QCOMPARE(warnings(w).front(), named(bad, "main") + heard(newest, "main"));
        close(w);
    }

    // The look at the saved text fails (a record that is no record any more): the song opens with its music, says so, shows none of
    // the text and leaves the file alone. The broken record is damage of the file, so the opening is read-only (MG-4049).
    void opensWhenTextCannotBeChecked() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song);
        ws::CheckpointRecord first;
        withSong(song, [&](ws::WorkspaceService& s) {
            saveText(s, "main", kOld, &first);
            saveText(s, "main", kNew, nullptr);
        });
        const Accepted expected = accepted(song, "main");
        breakRecord(song, first);
        const QByteArray before = songBytes(song);
        {
            MainWindow w(options(tmp, song));
            QVERIFY2(w.document()->attached(), qPrintable(status(w)));
            QCOMPARE(notes(w), expected.notes);
            QCOMPARE(w.mglEditor()->planText(), QString());
            QVERIFY(!w.document()->draft(QString::fromLatin1(kKey)) && w.document()->workspaceReadOnly());
            QTRY_COMPARE(notChecked(w).size(), 1);
            QVERIFY2(notChecked(w).front().endsWith(kept(expected.sequence)), qPrintable(notChecked(w).front()));
            QVERIFY2(status(w).contains(QStringLiteral("The saved drafts of this branch could not be checked.")), qPrintable(status(w)));
            close(w);
        }
        QVERIFY(songBytes(song) == before);
    }

    // The check of the last session says it too, with the reason, when an older record is the broken one. (The check itself needs the
    // newest record.)
    void recoveryCheckSaysWhatWasNotChecked() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song);
        ws::CheckpointRecord first;
        withSong(song, [&](ws::WorkspaceService& s) {
            saveText(s, "main", kOld, &first);
            saveText(s, "main", kNew, nullptr);
        });
        breakRecord(song, first, false, ".");
        MainWindow w(options(tmp, song));
        QVERIFY2(w.document()->attached(), qPrintable(status(w)));
        const QString check = w.document()->recoverySummary();
        QVERIFY2(QRegularExpression(QStringLiteral("the saved drafts could not be checked \\([^)]+\\)")).match(check).hasMatch(), qPrintable(check));
        QTRY_COMPARE(notChecked(w).size(), 1);
        close(w);
    }

    // The same at a change of the branch in a song that is open for writing: the branch comes to the front with its music, its text
    // isn't shown, and what is typed then is stored on its own. No answer of the composer for that branch is built on it either.
    void switchesWhenTextCannotBeChecked() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song);
        ws::CheckpointRecord text;
        withSong(song, [&](ws::WorkspaceService& s) {
            saveText(s, "main", "main text", nullptr);
            saveText(s, "alt", kOld, &text);
        });
        const Accepted expected = accepted(song, "alt");
        const QByteArray bytes = draftBytes(song, text);
        {
            MainWindow w(options(tmp, song));
            QVERIFY(!w.document()->workspaceReadOnly());
            breakRecord(song, text, true);
            const QString broken = timeOf(song, text, true);
            const Status refused = w.document()->saveDraftOn(QString::fromStdString(text.branch.str()), QStringLiteral("composer.session"), QStringLiteral("{}"));
            QVERIFY(!refused.ok());
            QVERIFY2(refused.error().message.rfind("the saved drafts of that branch could not be checked (", 0) == 0, refused.error().message.c_str());
            QVERIFY2(w.switchBranchInteractive("alt"), qPrintable(status(w)));
            QCOMPARE(w.document()->activeBranch(), QStringLiteral("alt"));
            QCOMPARE(notes(w), expected.notes);
            QCOMPARE(w.mglEditor()->planText(), QString());
            QTRY_COMPARE(notChecked(w).size(), 1);
            QVERIFY2(notChecked(w).front().endsWith(kept(expected.sequence)), qPrintable(notChecked(w).front()));
            QVERIFY(w.document()->setDraftDirty(QStringLiteral("composer.brief"), QStringLiteral("typed now")).ok() && w.document()->keepDraftsNow().ok());
            QCOMPARE(timeOf(song, text, true), broken);
            QVERIFY(w.switchBranchInteractive("main"));
            QCOMPARE(w.mglEditor()->planText(), QStringLiteral("main text"));
            QVERIFY(w.switchBranchInteractive("alt"));  // again: the status line says it, the list of notices has it already
            QTRY_VERIFY2(status(w).contains(QStringLiteral("The saved drafts of this branch could not be checked.")), qPrintable(status(w)));
            QCOMPARE(notChecked(w).size(), 1);
            close(w);
        }
        QVERIFY(draftBytes(song, text) == bytes);
    }

    // The newest text of a branch gets damaged while the song is open for writing. The older one is shown and named as older; no
    // record of the window builds on it, so the damaged one stays the newest until the person types something, which stands alone.
    void nothingBuiltOnAnOlderText() {
        QTemporaryDir tmp;
        const QString song = tmp.filePath("song.mgworkspace");
        makeSong(song);
        ws::CheckpointRecord first, bad;
        withSong(song, [&](ws::WorkspaceService& s) {
            saveText(s, "alt", kOld, &first);
            saveText(s, "alt", kNew, &bad);
        });
        const Accepted expected = accepted(song, "alt");
        const auto newest = [&] {  // read beside the window, which holds the song
            return onFile(song, QStringLiteral("SELECT id FROM checkpoints WHERE branch_id = ? AND draft_hash IS NOT NULL "
                                               "ORDER BY created_at DESC, rowid DESC LIMIT 1"),
                          {QString::fromStdString(bad.branch.str())}, true).toString().toStdString();
        };
        QByteArray bytes;
        {
            MainWindow w(options(tmp, song));
            QVERIFY(!w.document()->workspaceReadOnly());
            damage(song, bad, true);
            bytes = draftBytes(song, bad, true);
            const Status refused = w.document()->saveDraftOn(QString::fromStdString(bad.branch.str()), QStringLiteral("composer.session"), QStringLiteral("{}"));
            QVERIFY(!refused.ok());
            QCOMPARE(QString::fromStdString(refused.error().message),
                     QStringLiteral("the newest saved draft of that branch could not be read, and nothing is stored over it"));
            QVERIFY2(w.switchBranchInteractive("alt"), qPrintable(status(w)));
            QCOMPARE(notes(w), expected.notes);
            QCOMPARE(w.mglEditor()->planText(), QString::fromStdString(kOld));
            QTRY_COMPARE(warnings(w).size(), 1);
            QCOMPARE(warnings(w).front(), named(bad, "alt") + older(first, "is shown instead.") + heard(expected.sequence, "alt"));
            QVERIFY(w.document()->checkpointStage().ok());
            QCOMPARE(newest(), bad.id.str());
            QVERIFY(w.document()->setDraftDirty(QStringLiteral("composer.brief"), QStringLiteral("typed now")).ok() && w.document()->keepDraftsNow().ok());
            close(w);
        }
        QVERIFY(draftBytes(song, bad) == bytes);
        withSong(song, [&](ws::WorkspaceService& s) {
            const auto now = ws::latestDrafts(s, "alt");
            QVERIFY(now.ok());
            QVERIFY(now->get("composer.brief") == std::string("typed now") && !now->get(kKey));
        });
    }
};

MG_QTEST_MAIN(test_damaged_draft_opens, TestDamagedDraftOpens)
#include "test_damaged_draft_opens.moc"
