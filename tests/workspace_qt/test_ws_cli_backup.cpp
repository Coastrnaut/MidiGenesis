// MG-1644 backlog.cap_0232.ac01_ws_cli_backup_restore_as_new: `midigenesis_ws backup`, `export --format archive` and
// `restore` on real song folders. The versions are compared by their score hashes and the original by its file bytes.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ws_cli_support.h"

using namespace wstest;

namespace {
// A song with three versions: the empty one and two more notes one after the other.
void makeSong(const QString& dir) {
    QVERIFY(QDir().mkpath(dir));
    auto opened = mg::ws::openWorkspaceDirectory(u8(dir), "test-ws-cli-backup");
    QVERIFY(opened.ok() && !opened->readOnly);
    auto svc = mg::ws::WorkspaceService::create(*opened->store, "Backed up song");
    QVERIFY(svc.ok());
    for (const int pitch : {60, 67}) {
        auto head = svc->snapshot("main");
        QVERIFY(head.ok());
        mg::Composition score;
        mg::Track track;
        track.id = score.allocateId();
        track.name = "Lead";
        mg::Note note;
        note.id = score.allocateId();
        note.duration = 480;
        note.pitch = pitch;
        track.notes.push_back(note);
        score.tracks.push_back(track);
        mg::ws::ChangeRequest change;
        change.branch = "main";
        change.baseToken = head->token.str();
        change.proposed = mg::ws::envelopeFromScore(score).value();
        change.reason = "pitch " + std::to_string(pitch);
        QVERIFY(svc->commit(change, mg::ws::Actor::user()).ok());
    }
}

// Identity and score hash of every version, newest first.
QStringList versionsOf(const QString& dir) {
    QStringList out;
    const mg::Json history = runCli({"history", u8(dir), "--json"}).json();
    for (const auto& v : history["revisions"].asArray())
        out << QString::fromStdString(v["id"].asString() + " " + v["scoreHash"].asString());
    return out;
}
}  // namespace

class TestWsCliBackup : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    QString song_;

    QString at(const char* name) const { return tmp_.filePath(QString::fromLatin1(name)); }
    QByteArray songFile() const { return bytesOf(QDir(song_).filePath("workspace.sqlite")); }
    // `name` must not exist after a refused restore, nor a half-made folder beside it.
    bool nothingMade(const char* name) const {
        return !QFileInfo::exists(at(name)) && QDir(tmp_.path()).entryList({".restoring-*", ".importing-*"}, QDir::AllEntries | QDir::Hidden).isEmpty();
    }

private slots:
    void initTestCase() {
        QVERIFY(tmp_.isValid());
        song_ = at("song.mgworkspace");
        makeSong(song_);
        QCOMPARE(versionsOf(song_).size(), 3);
    }

    void backupRestoredAsNewSong() {
        const Out made = runCli({"backup", u8(song_), "--label", "before the mix", "--json"});
        QVERIFY2(made.code == 0, made.out.c_str());
        QCOMPARE(made.json()["label"].asString(), std::string("before the mix"));
        QVERIFY(made.json()["leftOut"].asString().find("AI transcripts") != std::string::npos);
        const QString backup = QString::fromStdString(made.json()["backup"].asString());
        QCOMPARE(QFileInfo(backup).dir(), QDir(QDir(song_).filePath("backups")));
        QCOMPARE(versionsOf(song_).size(), 3);  // a backup adds no version

        const QByteArray before = songFile();
        QVERIFY(!before.isEmpty());
        const Out restored = runCli({"restore", u8(backup), "--into", u8(at("restored")), "--json"});
        QVERIFY2(restored.code == 0, restored.out.c_str());
        QCOMPARE(restored.json()["versionsChecked"].asInt(), std::int64_t(3));
        QCOMPARE(versionsOf(at("restored")), versionsOf(song_));
        QCOMPARE(runCli({"validate", u8(at("restored"))}).code, 0);

        // The original and every other folder that exists are refused.
        for (const QString& target : {song_, at("restored")}) {
            const QByteArray held = bytesOf(QDir(target).filePath("workspace.sqlite"));
            const Out refused = runCli({"restore", u8(backup), "--into", u8(target)});
            QVERIFY2(refused.code == mg::wscli::kExitRefused, refused.err.c_str());
            QCOMPARE(bytesOf(QDir(target).filePath("workspace.sqlite")), held);
        }
        QCOMPARE(runCli({"restore", u8(backup), "--into", u8(QDir(backup).filePath("inside"))}).code, mg::wscli::kExitRefused);
        QVERIFY(!QFileInfo::exists(QDir(backup).filePath("inside")));
        // Nowhere inside a song's folder, also two levels down.
        for (const char* inside : {"new", "backups/new", "backups/deep/new"}) {
            QCOMPARE(runCli({"restore", u8(backup), "--into", u8(QDir(song_).filePath(inside))}).code, mg::wscli::kExitRefused);
            QVERIFY(!QFileInfo::exists(QDir(song_).filePath(inside)));
        }

        // One changed byte.
        const QString copy = QDir(backup).filePath("backup.sqlite");
        QByteArray bytes = bytesOf(copy);
        QVERIFY(bytes.size() > 5000);
        bytes[5000] = static_cast<char>(bytes[5000] ^ 1);
        QVERIFY(writeBytes(copy, bytes));
        const Out damaged = runCli({"restore", u8(backup), "--into", u8(at("from-damaged")), "--json"});
        QVERIFY2(damaged.code == mg::wscli::kExitValidation, damaged.out.c_str());
        QCOMPARE(damaged.json()["error"]["code"].asString(), std::string("ws.backup.hash"));
        QVERIFY(runCli({"restore", u8(backup), "--into", u8(at("no/parent/song"))}).code != 0);
        QVERIFY(!QFileInfo::exists(at("no")));
        QVERIFY(nothingMade("from-damaged"));
        QCOMPARE(songFile(), before);
    }

    void archiveRestoredAsNewSong() {
        const QString file = at("song.mgarchive");
        const Out made = runCli({"export", u8(song_), "--out", u8(file), "--json"});
        QVERIFY2(made.code == 0, made.out.c_str());
        QCOMPARE(made.json()["format"].asString(), std::string("archive"));
        QVERIFY(made.json()["leftOut"].asString().find("AI transcripts") != std::string::npos);
        QCOMPARE(runCli({"restore", u8(file), "--into", u8(QDir(song_).filePath("from-archive"))}).code, mg::wscli::kExitRefused);
        QVERIFY(!QFileInfo::exists(QDir(song_).filePath("from-archive")));
        const Out restored = runCli({"restore", u8(file), "--into", u8(at("from-archive"))});
        QVERIFY2(restored.code == 0, restored.err.c_str());
        QCOMPARE(versionsOf(at("from-archive")), versionsOf(song_));
        // MG-2535: lost music and unavailable transcripts are two separate lines, both always present.
        QVERIFY2(restored.out.find("\nmusic lost: none\n") != std::string::npos, restored.out.c_str());
        QVERIFY2(restored.out.find("\ntranscripts unavailable: ") != std::string::npos, restored.out.c_str());
        QVERIFY2(restored.out.find("\nno candidate or approval followed: ") != std::string::npos, restored.out.c_str());
        {
            const Out again = runCli({"restore", u8(file), "--into", u8(at("from-archive-json")), "--json"});
            QVERIFY2(again.code == 0, again.err.c_str());
            const mg::Json rep = again.json()["archive_open_report"];
            QVERIFY(rep.isObject());
            QCOMPARE(rep["transcript_policy"].asString(), std::string("excluded"));
            QCOMPARE(rep["music_lost"]["count"].asInt(), std::int64_t(0));
            QVERIFY(rep["transcripts_unavailable"].isObject() && rep["no_candidate_or_approval"].isObject());
        }

        const QByteArray before = bytesOf(file);
        QCOMPARE(runCli({"export", u8(song_), "--out", u8(file)}).code, mg::wscli::kExitRefused);
        QCOMPARE(bytesOf(file), before);
        QCOMPARE(runCli({"export", u8(song_), "--out", u8(file), "--overwrite"}).code, 0);
        QVERIFY(bytesOf(file) != before);  // a new archive has its own identity and time

        QCOMPARE(runCli({"export", u8(song_), "--out", u8(at("b.mgarchive")), "--branch", "main"}).code, mg::wscli::kExitUsage);
        QCOMPARE(runCli({"export", u8(song_), "--out", u8(at("b.zip")), "--format", "archive"}).code, mg::wscli::kExitUsage);
        QCOMPARE(runCli({"export", u8(song_), "--out", u8(QDir(song_).filePath("b.mgarchive"))}).code, mg::wscli::kExitRefused);

        QByteArray bytes = bytesOf(file);
        QVERIFY(writeBytes(at("cut.mgarchive"), bytes.left(bytes.size() / 2)));
        QCOMPARE(runCli({"restore", u8(at("cut.mgarchive")), "--into", u8(at("from-cut"))}).code, mg::wscli::kExitValidation);
        QVERIFY(nothingMade("from-cut"));
    }

    // MG-4921: with 70 branches, each with its own newest version, both exports and the check name the same 6 branches, never main.
    void branchesWithoutReadableCopiesAreNamed() {
        const QString many = at("many.mgworkspace");
        QVERIFY(QDir().mkpath(many));
        {
            auto opened = mg::ws::openWorkspaceDirectory(u8(many), "test-ws-cli-backup");
            QVERIFY(opened.ok() && !opened->readOnly);
            auto svc = mg::ws::WorkspaceService::create(*opened->store, "Many branches");
            QVERIFY(svc.ok());
            for (int i = 0; i < 70; ++i) {
                const std::string name = i ? "b" + std::to_string(100 + i) : "main";
                if (i) QVERIFY(svc->createBranch(name, mg::ws::BranchKind::Alternative, "main", mg::ws::Actor::user()).ok());
                mg::Composition score;
                score.title = name;
                mg::ws::ChangeRequest change;
                change.branch = name;
                change.baseToken = svc->snapshot(name)->token.str();
                change.proposed = mg::ws::envelopeFromScore(score).value();
                change.reason = name;
                QVERIFY(svc->commit(change, mg::ws::Actor::user()).ok());
            }
        }
        const Out made = runCli({"export", u8(many), "--out", u8(at("many.mgarchive")), "--json"});
        QVERIFY2(made.code == 0, made.err.c_str());
        const mg::Json listed = made.json()["withoutReadableCopy"];
        QCOMPARE(listed.size(), std::size_t(6));
        std::string names;
        for (const auto& h : listed.asArray()) {
            QVERIFY(h["branch"].asString() != "main" && h["reason"].asString() == "room" && !h["revision"].asString().empty());
            names += (names.empty() ? "'" : ", '") + h["branch"].asString() + "'";
        }
        const std::string sentence = "the readable copies (MIDI file and list of notes) of 6 branches, because an archive has room for 64: " + names +
                                     "; a restore returns these branches with every version";
        const std::string always = "stored AI transcripts, the records of AI exchanges, and AI drafts that were refused or not accepted";
        const Out text = runCli({"export", u8(many), "--out", u8(at("many-text.mgarchive"))});
        QVERIFY2(text.code == 0 && text.out.find("\nleft out: " + always + "\nleft out: " + sentence + "\n") != std::string::npos, text.out.c_str());

        const Out checked = runCli({"check-archive", u8(at("many.mgarchive"))});
        QCOMPARE(checked.code, 0);
        QVERIFY2(checked.out.rfind("the archive holds the whole song, but 6 branches can only be read with this program: " + names + "\n", 0) == 0, checked.out.c_str());
        const Out checkedJson = runCli({"check-archive", u8(at("many.mgarchive")), "--json"});
        QVERIFY(checkedJson.json()["ok"].asBool());
        QCOMPARE(checkedJson.json()["without_readable_copy"].size(), std::size_t(6));

        QVERIFY(QDir().mkpath(at("studio-out")));
        const Out studio = runCli({"studio", "export", "--project", u8(many), "--format", "archive", "--out", u8(at("studio-out")), "--json"});
        QVERIFY2(studio.code == 0, (studio.out + studio.err).c_str());
        const mg::Json result = studio.json()["result"];
        QCOMPARE(result["left_out"].asString(), always);
        QCOMPARE(result["without_readable_copy"].dump(), listed.dump());
        QVERIFY2(studio.out.find("studio.export.left_out: " + sentence) != std::string::npos, studio.out.c_str());

        // A song with few branches says nothing about copies.
        const Out few = runCli({"export", u8(song_), "--out", u8(at("few.mgarchive")), "--json"});
        QVERIFY(few.code == 0 && !few.json().contains("withoutReadableCopy"));
        QVERIFY(runCli({"check-archive", u8(at("few.mgarchive"))}).out.rfind("the archive is the whole song\n", 0) == 0);
    }

    void refusalsWriteNothing() {
        QCOMPARE(runCli({"backup", u8(at("no-such-song"))}).code, mg::wscli::kExitIo);
        QVERIFY(!QFileInfo::exists(at("no-such-song")));
        QCOMPARE(runCli({"backup", u8(song_), "--label", std::string(121, 'x')}).code, mg::wscli::kExitUsage);
        QCOMPARE(runCli({"restore", u8(at("nothing-here")), "--into", u8(at("new"))}).code, mg::wscli::kExitIo);
        // A song folder is not a backup; the message names what is.
        const Out song = runCli({"restore", u8(song_), "--into", u8(at("new"))});
        QCOMPARE(song.code, mg::wscli::kExitUsage);
        QVERIFY(song.err.find("backup folder") != std::string::npos && song.err.find(".mgarchive") != std::string::npos);
        QVERIFY(nothingMade("new"));

        // The song is open elsewhere.
        auto held = mg::ws::ProjectLock::tryAcquire(u8(song_), "studio-under-test");
        QVERIFY(held.ok() && held->lock);
        QCOMPARE(runCli({"backup", u8(song_), "--into", u8(at("copies"))}).code, mg::wscli::kExitRefused);
        QVERIFY(!QFileInfo::exists(at("copies")));
    }
};

MG_QTEST_GUILESS_MAIN(test_ws_cli_backup, TestWsCliBackup)
#include "test_ws_cli_backup.moc"
