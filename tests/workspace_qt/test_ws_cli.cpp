// MG-332: workspace command line (midigenesis_ws) driven in-process through mg::wscli::run on real workspace files.
// Oracles: the legacy .mgproj loader + the content hash of the canonical score equals the version's score hash;
// SHA-256 of workspace.sqlite and workspace.lock before/after read commands (also while another handle holds the
// project lock); a damaged copy fails validation and is not modified; writes are refused while the lock is held; the
// command entry point always records the person ("user") whatever the request claims.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ws_cli.h"

using namespace mg::ws;

namespace {
std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

struct Out {
    int code = -1;
    std::string out, err;
    mg::Json json() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
};

Out runCli(std::vector<std::string> args, const std::string& stdinText = {}) {
    std::ostringstream o, e;
    std::istringstream in(stdinText);
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}

mg::Composition scoreWith(int pitch) {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = pitch + i;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// MG-202 FR-006 (Round 5 fix): two 4-bar sections, "chorus" = bars 4-7; one note per bar.
mg::Composition sectionScore(bool lockChorus, int chorusDelta) {
    mg::Composition c;
    for (int i = 0; i < 2; ++i) {
        mg::Section s;
        s.label = i == 0 ? "verse" : "chorus";
        s.type = s.label;
        s.startBar = i * 4;
        s.bars = 4;
        s.locked = lockChorus && i == 1;
        c.sections.push_back(s);
    }
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int bar = 0; bar < 8; ++bar) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 960;
        n.pitch = 60 + bar + (bar >= 4 ? chorusDelta : 0);
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// Workspace with versions 1 (initial), 2 and 3 on main and a draft branch "idea" at version 3.
void buildFixture(const std::string& dir) {
    auto opened = openWorkspaceDirectory(dir, "test-ws-cli");
    QVERIFY2(opened.ok() && !opened->readOnly, "fixture open");
    auto svc = WorkspaceService::create(*opened->store, "CLI song");
    QVERIFY(svc.ok());
    for (int pitch : {60, 62}) {
        auto head = svc->snapshot("main");
        QVERIFY(head.ok());
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head->token.str();
        r.proposed = envelopeFromScore(scoreWith(pitch)).value();
        r.reason = "edit " + std::to_string(pitch);
        QVERIFY(svc->commit(r, Actor::user()).ok());
    }
    QVERIFY(svc->createBranch("idea", BranchKind::Draft, "main", Actor::user()).ok());
}
}  // namespace

class TestWsCli : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    QString ws_;

private slots:
    void initTestCase() {
        QVERIFY(tmp_.isValid());
        ws_ = tmp_.filePath("song.mgworkspace");
        QVERIFY(QDir().mkpath(ws_));
        buildFixture(u8(ws_));
    }

    void infoReportsWorkspace() {
        const Out r = runCli({"info", u8(ws_), "--json"});
        QCOMPARE(r.code, 0);
        const mg::Json j = r.json();
        QVERIFY(j["ok"].asBool());
        QCOMPARE(QString::fromStdString(j["workspace"]["title"].asString()), QStringLiteral("CLI song"));
        QVERIFY(j["workspace"]["id"].asString().rfind("wsp_", 0) == 0 || !j["workspace"]["id"].asString().empty());
        QCOMPARE(j["branches"].size(), std::size_t(2));
        QCOMPARE(j["latest"]["sequence"].asInt(), std::int64_t(3));
        QCOMPARE(QString::fromStdString(j["latest"]["author"].asString()), QStringLiteral("user"));
        QVERIFY(!j["inUse"].asBool());
        const Out text = runCli({"info", u8(ws_)});
        QCOMPARE(text.code, 0);
        QVERIFY(text.out.find("in use    no") != std::string::npos);
    }

    void historyAndLimits() {
        const Out r = runCli({"history", u8(ws_), "--json"});
        QCOMPARE(r.code, 0);
        QCOMPARE(r.json()["revisions"].size(), std::size_t(3));
        QCOMPARE(r.json()["revisions"].asArray()[0]["sequence"].asInt(), std::int64_t(3));
        QCOMPARE(runCli({"history", u8(ws_), "--limit", "1", "--json"}).json()["revisions"].size(), std::size_t(1));
        QCOMPARE(runCli({"history", u8(ws_), "--limit", "0"}).code, mg::wscli::kExitUsage);
        QCOMPARE(runCli({"history", u8(ws_), "--limit", "1001"}).code, mg::wscli::kExitUsage);
        QCOMPARE(runCli({"history", u8(ws_), "--branch", "nope"}).code, mg::wscli::kExitUsage);
        QCOMPARE(runCli({"history", u8(ws_), "--branch", "idea", "--json"}).json()["revisions"].size(), std::size_t(3));
    }

    void notAWorkspaceCreatesNothing() {
        const QString empty = tmp_.filePath("empty");
        QVERIFY(QDir().mkpath(empty));
        const Out r = runCli({"info", u8(empty)});
        QCOMPARE(r.code, mg::wscli::kExitIo);
        QVERIFY(r.err.find("no song workspace") != std::string::npos);
        QVERIFY(QDir(empty).entryList(QDir::NoDotAndDotDot | QDir::AllEntries | QDir::Hidden).isEmpty());
        const QString missing = tmp_.filePath("missing");
        QCOMPARE(runCli({"validate", u8(missing)}).code, mg::wscli::kExitIo);
        QVERIFY(!QFileInfo::exists(missing));
        const Out j = runCli({"info", u8(missing), "--json"});
        QVERIFY(!j.json()["ok"].asBool());
        QCOMPARE(QString::fromStdString(j.json()["error"]["code"].asString()), QStringLiteral("ws.cli.not_found"));
    }

    void readCommandsLeaveFilesUnchanged() {
        const QString db = QDir(ws_).filePath("workspace.sqlite"), lock = QDir(ws_).filePath("workspace.lock");
        const QByteArray dbBefore = fileHash(db), lockBefore = fileHash(lock);
        QVERIFY(!dbBefore.isEmpty());
        const QString out = tmp_.filePath("unchanged.mgproj");
        QCOMPARE(runCli({"info", u8(ws_)}).code, 0);
        QCOMPARE(runCli({"history", u8(ws_)}).code, 0);
        QCOMPARE(runCli({"validate", u8(ws_)}).code, 0);
        QCOMPARE(runCli({"export", u8(ws_), "--out", u8(out)}).code, 0);
        QCOMPARE(runCli({"command", u8(ws_), "--request", "-"}, makeCommand("branch.list").dump()).code, 0);
        QCOMPARE(fileHash(db), dbBefore);
        QCOMPARE(fileHash(lock), lockBefore);
    }

    void readsWorkWhileHeldAndLeaveFilesUnchanged() {
        auto held = ProjectLock::tryAcquire(u8(ws_), "studio-under-test");
        QVERIFY(held.ok() && held->lock);
        const QString db = QDir(ws_).filePath("workspace.sqlite"), lock = QDir(ws_).filePath("workspace.lock");
        const QByteArray dbBefore = fileHash(db), lockBefore = fileHash(lock);
        const Out r = runCli({"info", u8(ws_), "--json"});
        QCOMPARE(r.code, 0);
        QVERIFY(r.json()["inUse"].asBool());
        QCOMPARE(QString::fromStdString(r.json()["holder"]["app"].asString()), QStringLiteral("MidiGenesis"));
        QVERIFY(r.out.find("pid") == std::string::npos);
        QCOMPARE(runCli({"validate", u8(ws_)}).code, 0);
        QCOMPARE(runCli({"history", u8(ws_)}).code, 0);
        QCOMPARE(fileHash(db), dbBefore);
        QCOMPARE(fileHash(lock), lockBefore);
        QVERIFY(held->lock->held());
    }

    void writesRefusedWhileHeld() {
        auto held = ProjectLock::tryAcquire(u8(ws_), "studio-under-test");
        QVERIFY(held.ok() && held->lock);
        mg::Json p = mg::Json::object();
        p["name"] = "blocked";
        p["kind"] = "draft";
        p["from"] = "main";
        const Out r = runCli({"command", u8(ws_), "--request", "-"}, makeCommand("branch.create", p).dump());
        QCOMPARE(r.code, mg::wscli::kExitRefused);
        QVERIFY(r.out.find("ws.cli.in_use") != std::string::npos);
        QVERIFY(r.out.find("nothing was written") != std::string::npos);
        held->lock->release();
        QCOMPARE(runCli({"info", u8(ws_), "--json"}).json()["branches"].size(), std::size_t(2));
    }

    void validateCleanAndDamagedCopy() {
        const Out ok = runCli({"validate", u8(ws_), "--json"});
        QCOMPARE(ok.code, 0);
        QCOMPARE(ok.json()["versionsChecked"].asInt(), std::int64_t(3));
        // Damaged copy: everything after the first page overwritten.
        const QString copyDir = tmp_.filePath("damaged.mgworkspace");
        QVERIFY(QDir().mkpath(copyDir));
        const QString copy = QDir(copyDir).filePath("workspace.sqlite");
        QVERIFY(QFile::copy(QDir(ws_).filePath("workspace.sqlite"), copy));
        {
            QFile f(copy);
            QVERIFY(f.open(QIODevice::ReadWrite));
            const qint64 size = f.size();
            QVERIFY(size > 8192);
            QVERIFY(f.seek(4096));
            QByteArray junk(static_cast<int>(size - 4096), static_cast<char>(0x5A));
            QCOMPARE(f.write(junk), qint64(junk.size()));
        }
        const QByteArray before = fileHash(copy);
        const Out bad = runCli({"validate", u8(copyDir)});
        QCOMPARE(bad.code, mg::wscli::kExitValidation);
        QVERIFY(bad.out.find("problem: ") != std::string::npos);
        QCOMPARE(fileHash(copy), before);
        // The original is still valid.
        QCOMPARE(runCli({"validate", u8(ws_)}).code, 0);
    }

    // RP-178 F2-04: the recovery advice names actions that exist (the CLI export and, since MG-1644, restore commands
    // and the studio's restore and archive import commands).
    void validateAdviceNamesRealRecovery() {
        const QString copyDir = tmp_.filePath("advice.mgworkspace");
        QVERIFY(QDir().mkpath(copyDir));
        const QString copy = QDir(copyDir).filePath("workspace.sqlite");
        QVERIFY(QFile::copy(QDir(ws_).filePath("workspace.sqlite"), copy));
        {
            QFile f(copy);
            QVERIFY(f.open(QIODevice::ReadWrite));
            QVERIFY(f.seek(4096));
            QByteArray junk(static_cast<int>(f.size() - 4096), static_cast<char>(0x5A));
            QCOMPARE(f.write(junk), qint64(junk.size()));
        }
        const Out bad = runCli({"validate", u8(copyDir)});
        QCOMPARE(bad.code, mg::wscli::kExitValidation);
        QVERIFY2(bad.out.find("File > Restore Backup as New Workspace") != std::string::npos, bad.out.c_str());
        QVERIFY2(bad.out.find("midigenesis_ws restore ") != std::string::npos, bad.out.c_str());
        QVERIFY2(bad.out.find("restore a backup") == std::string::npos, bad.out.c_str());
        // A database too damaged to open names the restore command and the studio commands.
        const QString brokenDir = tmp_.filePath("advice-broken.mgworkspace");
        QVERIFY(QDir().mkpath(brokenDir));
        {
            QFile f(QDir(brokenDir).filePath("workspace.sqlite"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(8192, static_cast<char>(0x5A)));
        }
        const Out broken = runCli({"validate", u8(brokenDir)});
        QCOMPARE(broken.code, mg::wscli::kExitValidation);
        QVERIFY2(broken.out.find("File > Restore Backup as New Workspace") != std::string::npos, broken.out.c_str());
        QVERIFY2(broken.out.find("Import Portable Archive as New Workspace") != std::string::npos, broken.out.c_str());
        QVERIFY2(broken.out.find("midigenesis_ws restore ") != std::string::npos, broken.out.c_str());
        QVERIFY2(broken.out.find("restore a backup") == std::string::npos, broken.out.c_str());
    }

    void exportMgprojRoundtripsScoreHash() {
        const QString out = tmp_.filePath("main.mgproj");
        const Out r = runCli({"export", u8(ws_), "--out", u8(out), "--json"});
        QCOMPARE(r.code, 0);
        const std::string scoreHash = r.json()["scoreHash"].asString();
        QVERIFY(isContentHash(scoreHash));
        auto loaded = mg::loadProject(u8(out));
        QVERIFY(loaded.ok());
        QCOMPARE(contentHash(BlobKind::Score, mg::toJson(loaded.value()).dump()), scoreHash);
        QVERIFY(!QFileInfo::exists(out + ".bak"));
        QVERIFY(!QFileInfo::exists(out + ".tmp"));
        // A named older version.
        const mg::Json hist = runCli({"history", u8(ws_), "--json"}).json();
        const std::string older = hist["revisions"].asArray()[1]["id"].asString();
        const QString out2 = tmp_.filePath("older.json");
        const Out r2 = runCli({"export", u8(ws_), "--revision", older, "--out", u8(out2), "--json"});
        QCOMPARE(r2.code, 0);
        QFile f(out2);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(contentHash(BlobKind::Score, f.readAll().toStdString()), r2.json()["scoreHash"].asString());
        QVERIFY(r2.json()["scoreHash"].asString() != scoreHash);
    }

    void exportMidiParses() {
        const QString out = tmp_.filePath("main.mid");
        QCOMPARE(runCli({"export", u8(ws_), "--out", u8(out)}).code, 0);
        auto bytes = mg::midi::readFileBytes(u8(out));
        QVERIFY(bytes.ok());
        auto smf = mg::midi::readSmf(bytes.value());
        QVERIFY(smf.ok());
    }

    void exportRefusals() {
        const QString out = tmp_.filePath("twice.mgproj");
        QCOMPARE(runCli({"export", u8(ws_), "--out", u8(out)}).code, 0);
        const QByteArray first = fileHash(out);
        const Out again = runCli({"export", u8(ws_), "--branch", "idea", "--out", u8(out)});
        QCOMPARE(again.code, mg::wscli::kExitRefused);
        QVERIFY(again.err.find("--overwrite") != std::string::npos);
        QCOMPARE(fileHash(out), first);
        QCOMPARE(runCli({"export", u8(ws_), "--out", u8(out), "--overwrite"}).code, 0);
        const QString inside = QDir(ws_).filePath("inside.mid");
        QCOMPARE(runCli({"export", u8(ws_), "--out", u8(inside)}).code, mg::wscli::kExitRefused);
        QVERIFY(!QFileInfo::exists(inside));
        QCOMPARE(runCli({"export", u8(ws_), "--revision", "rev_00000000-0000-7000-8000-000000000000", "--out",
                         u8(tmp_.filePath("x.mid"))}).code,
                 mg::wscli::kExitUsage);
        QCOMPARE(runCli({"export", u8(ws_), "--out", u8(tmp_.filePath("x.wav"))}).code, mg::wscli::kExitUsage);
        QCOMPARE(runCli({"export", u8(ws_), "--out", u8(tmp_.filePath("no/such/dir/x.mid"))}).code, mg::wscli::kExitIo);
    }

    void createOnlyInNewOrEmptyDirectory() {
        const QString fresh = tmp_.filePath("fresh.mgworkspace");
        const Out c = runCli({"create", u8(fresh), "--title", "Fresh", "--json"});
        QCOMPARE(c.code, 0);
        QVERIFY(!c.json()["workspace"].asString().empty());
        QCOMPARE(QString::fromStdString(runCli({"info", u8(fresh), "--json"}).json()["workspace"]["title"].asString()), QStringLiteral("Fresh"));
        const QString busy = tmp_.filePath("busy");
        QVERIFY(QDir().mkpath(busy));
        QFile keep(QDir(busy).filePath("keep.txt"));
        QVERIFY(keep.open(QIODevice::WriteOnly));
        keep.write("mine");
        keep.close();
        QCOMPARE(runCli({"create", u8(busy), "--title", "X"}).code, mg::wscli::kExitRefused);
        QCOMPARE(QDir(busy).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).size(), qsizetype(1));
        QCOMPARE(runCli({"create", u8(ws_), "--title", "X"}).code, mg::wscli::kExitRefused);
    }

    void commandCommitsAsTheUser() {
        const QString dir = tmp_.filePath("cmd.mgworkspace");
        QCOMPARE(runCli({"create", u8(dir), "--title", "Cmd"}).code, 0);
        const std::string token = runCli({"history", u8(dir), "--json"}).json()["revisions"].asArray()[0]["token"].asString();
        mg::Json p = mg::Json::object();
        p["branch"] = "main";
        p["base"] = token;
        p["kind"] = "manual_edit";
        p["reason"] = "from a script";
        p["score"] = mg::toJson(scoreWith(64));
        p["actor"] = "agent:composer";
        p["caller"] = "agent:composer";
        mg::Json req = makeCommand("change.commit", p);
        req["actor"] = "agent:composer";
        const Out r = runCli({"command", u8(dir), "--request", "-"}, req.dump());
        QCOMPARE(r.code, 0);
        QVERIFY(r.json()["ok"].asBool());
        const mg::Json hist = runCli({"history", u8(dir), "--json"}).json();
        QCOMPARE(hist["revisions"].size(), std::size_t(2));
        QCOMPARE(QString::fromStdString(hist["revisions"].asArray()[0]["author"].asString()), QStringLiteral("user"));
        // The same (now stale) base token is refused and nothing is stored.
        p["score"] = mg::toJson(scoreWith(65));
        const Out stale = runCli({"command", u8(dir), "--request", "-"}, makeCommand("change.commit", p).dump());
        QCOMPARE(stale.code, mg::wscli::kExitRefused);
        QCOMPARE(QString::fromStdString(stale.json()["error"]["code"].asString()), QStringLiteral("ws.service.stale"));
        QCOMPARE(runCli({"history", u8(dir), "--json"}).json()["revisions"].size(), std::size_t(2));
        // The lock was released when the command ended.
        auto again = ProjectLock::tryAcquire(u8(dir), "after");
        QVERIFY(again.ok() && again->lock);
    }

    void lockedSectionNotesRefused() {
        // A whole-score change of a note inside a locked section's bars is refused with exit 7 and nothing is stored.
        const QString dir = tmp_.filePath("section-lock.mgworkspace");
        QCOMPARE(runCli({"create", u8(dir), "--title", "Locked section"}).code, 0);
        auto commitScore = [&](const mg::Composition& score, const char* kind) {
            const std::string token = runCli({"history", u8(dir), "--json"}).json()["revisions"].asArray()[0]["token"].asString();
            mg::Json p = mg::Json::object();
            p["branch"] = "main";
            p["base"] = token;
            p["kind"] = kind;
            p["reason"] = "section lock";
            p["score"] = mg::toJson(score);
            return runCli({"command", u8(dir), "--request", "-"}, makeCommand("change.commit", p).dump());
        };
        QCOMPARE(commitScore(sectionScore(false, 0), "manual_edit").code, 0);
        QCOMPARE(commitScore(sectionScore(true, 0), "lock_change").code, 0);
        const std::size_t versions = runCli({"history", u8(dir), "--json"}).json()["revisions"].size();
        const Out refused = commitScore(sectionScore(true, 2), "manual_edit");
        QCOMPARE(refused.code, mg::wscli::kExitRefused);
        QCOMPARE(QString::fromStdString(refused.json()["error"]["code"].asString()), QStringLiteral("ws.service.locked"));
        QVERIFY(refused.out.find("section:chorus") != std::string::npos);
        QCOMPARE(runCli({"history", u8(dir), "--json"}).json()["revisions"].size(), versions);
        // Edits outside the locked bars still commit.
        mg::Composition outside = sectionScore(true, 0);
        outside.tracks[0].notes[1].pitch += 1;
        QCOMPARE(commitScore(outside, "manual_edit").code, 0);
    }

    // RP-179 C07-R3: the command line clears a lock only with --allow-lock-override, recorded as the version's author.
    // RP-179 C07 #6: a lock_change that also edits the material it unlocks is refused.
    void clearingALockNeedsTheOverrideFlag() {
        const QString dir = tmp_.filePath("lock-override.mgworkspace");
        QCOMPARE(runCli({"create", u8(dir), "--title", "Lock override"}).code, 0);
        auto request = [&](const mg::Composition& score, const char* kind) {
            const std::string token = runCli({"history", u8(dir), "--json"}).json()["revisions"].asArray()[0]["token"].asString();
            mg::Json p = mg::Json::object();
            p["branch"] = "main";
            p["base"] = token;
            p["kind"] = kind;
            p["reason"] = "lock override";
            p["score"] = mg::toJson(score);
            return makeCommand("change.commit", p).dump();
        };
        mg::Composition lockedScore = scoreWith(60);
        lockedScore.tracks[0].notes[0].locked = true;
        QCOMPARE(runCli({"command", u8(dir), "--request", "-"}, request(lockedScore, "lock_change")).code, 0);
        auto versions = [&] { return runCli({"history", u8(dir), "--json"}).json()["revisions"].size(); };
        const std::size_t before = versions();

        // Without the flag: refused with exit 7, nothing stored.
        const mg::Composition unlockedScore = scoreWith(60);
        const Out refused = runCli({"command", u8(dir), "--request", "-"}, request(unlockedScore, "lock_change"));
        QCOMPARE(refused.code, mg::wscli::kExitRefused);
        QCOMPARE(QString::fromStdString(refused.json()["error"]["code"].asString()), QStringLiteral("ws.service.lock_override_required"));
        QCOMPARE(versions(), before);

        // Unlock and edit in one lock_change: refused even with the flag, nothing stored.
        mg::Composition unlockEdit = scoreWith(60);
        unlockEdit.tracks[0].notes[0].pitch += 4;
        const Out mixed = runCli({"command", u8(dir), "--request", "-", "--allow-lock-override"}, request(unlockEdit, "lock_change"));
        QCOMPARE(mixed.code, mg::wscli::kExitRefused);
        QCOMPARE(QString::fromStdString(mixed.json()["error"]["code"].asString()), QStringLiteral("ws.service.lock_change_content"));
        QCOMPARE(versions(), before);

        // With the flag: the pure unlock is stored and its author records the override of this process's real driver
        // (MG-1226: a test run has no terminal on standard input, so a script, or an agent session under an agent marker).
        const Out allowed = runCli({"command", u8(dir), "--request", "-", "--allow-lock-override"}, request(unlockedScore, "lock_change"));
        QVERIFY2(allowed.code == 0, allowed.out.c_str());
        const mg::Json hist = runCli({"history", u8(dir), "--json"}).json();
        QCOMPARE(hist["revisions"].size(), before + 1);
        QCOMPARE(QString::fromStdString(hist["revisions"].asArray()[0]["author"].asString()), QString::fromLatin1(lockOverrideAuthor(detectedCliDriver())));
    }

    void commandRequestBounds() {
        const std::string big(mg::wscli::kMaxRequestBytes + 10, ' ');
        QCOMPARE(runCli({"command", u8(ws_), "--request", "-"}, big).code, mg::wscli::kExitParse);
        QCOMPARE(runCli({"command", u8(ws_), "--request", "-"}, "{not json").code, mg::wscli::kExitParse);
        QCOMPARE(runCli({"command", u8(ws_), "--request", "-"}, R"({"schema":"other","command":"branch.list"})").code, mg::wscli::kExitParse);
        QCOMPARE(runCli({"command", u8(ws_), "--request", "-"}, makeCommand("no.such").dump()).code, mg::wscli::kExitParse);
    }

    // MG-4202: the newest record of the recovery file lost only its line break and a torn one stands right behind it.
    void importJournalRecordWithoutItsLineBreak() {
        const QString jr = tmp_.filePath("cut.mgj");
        QVERIFY(mg::RecoveryJournal(u8(jr)).append(scoreWith(60)).ok());
        QVERIFY(mg::RecoveryJournal(u8(jr)).append(scoreWith(70)).ok());
        QFile f(jr);
        QVERIFY(f.resize(f.size() - 1));
        QVERIFY(f.open(QIODevice::Append));
        QVERIFY(f.write("MGJ1 99999 deadbeef\n{\"tracks\":[") > 0);
        f.close();
        const QByteArray before = fileHash(jr);
        const QString dir = tmp_.filePath("cut.mgworkspace"), out = tmp_.filePath("cut.mgproj");
        const Out r = runCli({"import", "--journal", u8(jr), "--into", u8(dir), "--json"});
        QVERIFY2(r.code == 0, (r.out + r.err).c_str());
        QCOMPARE(runCli({"export", u8(dir), "--out", u8(out)}).code, 0);
        auto song = mg::loadProject(u8(out));
        QVERIFY(song.ok());
        QCOMPARE(song.value().tracks[0].notes[0].pitch, scoreWith(70).tracks[0].notes[0].pitch);
        QCOMPARE(fileHash(jr), before);
    }

    // MG-333: legacy import through the command line on real workspace files.
    void importProjectAndJournal() {
        mg::Composition proj = scoreWith(60);
        proj.title = "Old song";
        proj.tracks[0].notes[0].locked = true;
        const QString src = tmp_.filePath("old.mgproj");
        QVERIFY(mg::saveProject(u8(src), proj).ok());
        const QString jr = tmp_.filePath("recovery.mgj");
        QVERIFY(mg::RecoveryJournal(u8(jr)).append(scoreWith(70)).ok());
        const QByteArray srcBefore = fileHash(src), jrBefore = fileHash(jr);
        QFile f(src);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray srcBytes = f.readAll();
        f.close();

        const QString dir = tmp_.filePath("imported.mgworkspace");
        const Out r = runCli({"import", u8(src), "--into", u8(dir), "--journal", u8(jr), "--json"});
        QVERIFY2(r.code == 0, r.out.c_str());
        const mg::Json j = r.json();
        QCOMPARE(QString::fromStdString(j["main"]["fileName"].asString()), QStringLiteral("old.mgproj"));
        QVERIFY(!j["recovered"].isNull());
        auto legacy = mg::loadProject(u8(src));
        QVERIFY(legacy.ok());
        QCOMPARE(j["main"]["scoreHash"].asString(), contentHash(BlobKind::Score, mg::toJson(legacy.value()).dump()));
        QCOMPARE(QString::fromStdString(runCli({"info", u8(dir), "--json"}).json()["workspace"]["title"].asString()), QStringLiteral("Old song"));
        QCOMPARE(runCli({"history", u8(dir), "--json"}).json()["revisions"].size(), std::size_t(2));
        QCOMPARE(runCli({"history", u8(dir), "--branch", "recovered-journal", "--json"}).json()["revisions"].size(), std::size_t(2));
        // Roundtrip: the imported version exported back is byte-identical to the canonical source.
        const QString back = tmp_.filePath("roundtrip.mgproj");
        QCOMPARE(runCli({"export", u8(dir), "--out", u8(back)}).code, 0);
        QFile b(back);
        QVERIFY(b.open(QIODevice::ReadOnly));
        QCOMPARE(b.readAll(), srcBytes);
        QCOMPARE(fileHash(src), srcBefore);
        QCOMPARE(fileHash(jr), jrBefore);
        QCOMPARE(runCli({"validate", u8(dir)}).code, 0);
    }

    // MG-4054 (MG-333 US4/3): beside a project, a journal that holds no complete snapshot is named in one warning and the
    // project is imported alone; the journal alone, or a missing journal, is still refused and leaves no folder.
    void importTornJournalBesideProject() {
        const QString src = tmp_.filePath("torn_old.mgproj");
        QVERIFY(mg::saveProject(u8(src), scoreWith(60)).ok());
        // A one-snapshot journal cut in the middle of its record: no record verifies.
        const QString whole = tmp_.filePath("whole.mgj");
        QVERIFY(mg::RecoveryJournal(u8(whole)).append(scoreWith(70)).ok());
        QFile w(whole);
        QVERIFY(w.open(QIODevice::ReadOnly));
        const QByteArray bytes = w.readAll();
        w.close();
        const QString torn = tmp_.filePath("torn.mgj");
        QFile t(torn);
        QVERIFY(t.open(QIODevice::WriteOnly));
        QVERIFY(t.write(bytes.left(bytes.size() / 2)) == bytes.size() / 2);
        t.close();
        const QString empty = tmp_.filePath("empty.mgj");
        QFile e(empty);
        QVERIFY(e.open(QIODevice::WriteOnly));
        e.close();
        const QByteArray srcBefore = fileHash(src), tornBefore = fileHash(torn);
        const std::string warning = "torn.mgj: the journal holds no complete snapshot; only the project was imported";
        // The verdict the real run and the planted fault both go through: exit 0 and the warning exactly once.
        auto goesOn = [&](const Out& r) {
            const std::string all = r.out + r.err;
            const auto first = all.find(warning);
            return r.code == 0 && first != std::string::npos && all.find(warning, first + 1) == std::string::npos;
        };

        // (a) text report.
        const QString a = tmp_.filePath("torn_a.mgworkspace");
        const Out text = runCli({"import", u8(src), "--into", u8(a), "--journal", u8(torn)});
        QVERIFY2(goesOn(text), (text.out + text.err).c_str());
        QVERIFY2(text.out.find("warning: " + warning) != std::string::npos, text.out.c_str());
        QCOMPARE(runCli({"history", u8(a), "--json"}).json()["revisions"].size(), std::size_t(2));
        QCOMPARE(runCli({"history", u8(a), "--branch", "recovered-journal"}).code, mg::wscli::kExitUsage);
        // (b) --json report.
        const QString a2 = tmp_.filePath("torn_a2.mgworkspace");
        const Out json = runCli({"import", u8(src), "--into", u8(a2), "--journal", u8(torn), "--json"});
        QVERIFY2(goesOn(json), json.out.c_str());
        const mg::Json j = json.json();
        QVERIFY(j["ok"].asBool());
        QVERIFY(j["recovered"].isNull());
        bool listed = false;
        for (const auto& x : j["warnings"].asArray()) listed = listed || x.asString() == warning;
        QVERIFY(listed);
        // (c) a 0-byte journal beside the project.
        const Out zero = runCli({"import", u8(src), "--into", u8(tmp_.filePath("torn_c.mgworkspace")), "--journal", u8(empty)});
        QVERIFY2(zero.code == 0 && zero.out.find("empty.mgj: the journal holds no complete snapshot") != std::string::npos, zero.out.c_str());
        // (d) the torn journal alone: refused with exit 5 and no folder.
        const QString b = tmp_.filePath("torn_b.mgworkspace");
        const Out alone = runCli({"import", "--into", u8(b), "--journal", u8(torn)});
        QCOMPARE(alone.code, mg::wscli::kExitValidation);
        QVERIFY2(alone.err.find("ws.import.journal") != std::string::npos, alone.err.c_str());
        QVERIFY(!QFileInfo::exists(b));
        // (e) a journal that cannot be read beside the project: refused, no folder.
        const QString cdir = tmp_.filePath("torn_c2.mgworkspace");
        const Out missing = runCli({"import", u8(src), "--into", u8(cdir), "--journal", u8(tmp_.filePath("missing.mgj"))});
        QVERIFY(missing.code != 0);
        QVERIFY2(missing.err.find("ws.import.read") != std::string::npos, missing.err.c_str());
        QVERIFY(!QFileInfo::exists(cdir));
        // (e2) a missing journal without a project: refused the same way, and nothing is created.
        const QString cdir2 = tmp_.filePath("torn_c3.mgworkspace");
        const Out missingAlone = runCli({"import", "--into", u8(cdir2), "--journal", u8(tmp_.filePath("missing.mgj"))});
        QCOMPARE(missingAlone.code, missing.code);
        QVERIFY2(missingAlone.err.find("ws.import.read") != std::string::npos, missingAlone.err.c_str());
        QVERIFY(!QFileInfo::exists(cdir2));
        QVERIFY(!QFileInfo::exists(tmp_.filePath("missing.mgj")));
        // (e3) a project with a warning of its own: a MIDI file with a note-off that ends no note (that event is left
        // out). The journal's warning comes after it, as the last one, in the text and in the --json report.
        const QString mid = tmp_.filePath("dropped_event.mid");
        QFile m(mid);
        QVERIFY(m.open(QIODevice::WriteOnly));
        const QByteArray midi = QByteArray::fromHex("4d546864000000060000000101e0"  // header: format 0, 1 track, 480 ticks
                                                    "4d54726b00000011"              // track of 17 bytes
                                                    "00903c408360803c40"            // C4 for one quarter note
                                                    "00803e40"                      // a note-off for D4, which never started
                                                    "00ff2f00");
        QVERIFY(m.write(midi) == midi.size());
        m.close();
        const std::string own = "import.unmatched_note_off x1";
        const Out ownText = runCli({"import", u8(mid), "--into", u8(tmp_.filePath("torn_d.mgworkspace")), "--journal", u8(torn)});
        QVERIFY2(goesOn(ownText), (ownText.out + ownText.err).c_str());
        const auto ownAt = ownText.out.find("warning: " + own), journalAt = ownText.out.find("warning: " + warning);
        QVERIFY2(ownAt != std::string::npos && journalAt != std::string::npos && ownAt < journalAt, ownText.out.c_str());
        QVERIFY2(ownText.out.find("warning: ", journalAt + 1) == std::string::npos, ownText.out.c_str());
        const Out ownJson = runCli({"import", u8(mid), "--into", u8(tmp_.filePath("torn_d2.mgworkspace")), "--journal", u8(torn), "--json"});
        QVERIFY2(goesOn(ownJson), ownJson.out.c_str());
        const mg::Json ownReport = ownJson.json();
        const auto& all = ownReport["warnings"].asArray();
        QVERIFY2(all.size() >= 2 && all.back().asString() == warning, ownJson.out.c_str());
        QVERIFY2(std::any_of(all.begin(), all.end(), [&](const mg::Json& x) { return x.asString() == own; }), ownJson.out.c_str());
        // (f) the sources are not changed.
        QCOMPARE(fileHash(src), srcBefore);
        QCOMPARE(fileHash(torn), tornBefore);
        // (g) planted journal-blocks-project: the old result (exit 5, no warning) fails the verdict.
        Out old;
        old.code = mg::wscli::kExitValidation;
        old.err = "error: ws.import.journal: the recovery journal holds no complete snapshot (no complete snapshot in recovery journal)";
        QVERIFY(!goesOn(old));
    }

    // docs/lab/macos.md MAC-RUN-010: `import <song> --into <tmpdir>/a` works in a fresh QTemporaryDir as given (on macOS
    // /var/folders/..., reached through the /var -> /private/var link, which the no-follow open maps to its real
    // folder). A symbolic link the person made in a parent folder is still refused on POSIX; macOS names it with
    // ws.store.permission. Windows has no POSIX links here (QFile::link makes a shortcut), so that half is skipped.
    void importIntoTemporaryDirAsGiven() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString src = tmp.filePath("song.mgproj");
        QVERIFY(mg::saveProject(u8(src), scoreWith(64)).ok());
        const QString into = tmp.path() + QStringLiteral("/a");
        const Out r = runCli({"import", u8(src), "--into", u8(into), "--json"});
        QVERIFY2(r.code == 0, (r.out + r.err).c_str());
        QCOMPARE(runCli({"validate", u8(into)}).code, 0);
        QCOMPARE(runCli({"info", u8(into), "--json"}).code, 0);
#if !defined(Q_OS_WIN)
        QVERIFY(QDir().mkpath(tmp.filePath("real")));
        QVERIFY(QFile::link(tmp.filePath("real"), tmp.filePath("lnk")));
        const Out linked = runCli({"import", u8(src), "--into", u8(tmp.filePath("lnk/b")), "--json"});
        QVERIFY2(linked.code != 0, (linked.out + linked.err).c_str());
#if defined(Q_OS_MACOS)
        QVERIFY2((linked.out + linked.err).find("ws.store.permission") != std::string::npos, (linked.out + linked.err).c_str());
        QVERIFY2((linked.out + linked.err).find("/lnk") != std::string::npos, (linked.out + linked.err).c_str());
#endif
#endif
    }

    void importRefusalsLeaveNothing() {
        const QString src = tmp_.filePath("r.mgproj");
        QVERIFY(mg::saveProject(u8(src), scoreWith(62)).ok());
        // Non-empty target: refused, untouched.
        const QString busy = tmp_.filePath("import-busy");
        QVERIFY(QDir().mkpath(busy));
        QFile keep(QDir(busy).filePath("mine.txt"));
        QVERIFY(keep.open(QIODevice::WriteOnly));
        keep.write("x");
        keep.close();
        QCOMPARE(runCli({"import", u8(src), "--into", u8(busy)}).code, mg::wscli::kExitRefused);
        QCOMPARE(QDir(busy).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).size(), qsizetype(1));
        // Invalid plan: refused before the target is created.
        const QString plan = tmp_.filePath("broken.mgl");
        QFile p(plan);
        QVERIFY(p.open(QIODevice::WriteOnly));
        p.write("not a plan {{{");
        p.close();
        const QString target = tmp_.filePath("import-plan.mgworkspace");
        QCOMPARE(runCli({"import", u8(plan), "--into", u8(target)}).code, mg::wscli::kExitValidation);
        QVERIFY(!QFileInfo::exists(target));
        // Source inside the target directory, unknown format, nothing to import.
        const QString holder = tmp_.filePath("import-inside");
        QVERIFY(QDir().mkpath(holder));
        const QString inner = QDir(holder).filePath("in.mgproj");
        QVERIFY(mg::saveProject(u8(inner), scoreWith(64)).ok());
        QCOMPARE(runCli({"import", u8(inner), "--into", u8(holder)}).code, mg::wscli::kExitRefused);
        QCOMPARE(runCli({"import", u8(tmp_.filePath("x.wav")), "--into", u8(tmp_.filePath("w1"))}).code, mg::wscli::kExitUsage);
        QCOMPARE(runCli({"import", "--into", u8(tmp_.filePath("w2"))}).code, mg::wscli::kExitUsage);
        QVERIFY(!QFileInfo::exists(tmp_.filePath("w1")) && !QFileInfo::exists(tmp_.filePath("w2")));
        // A missing source: I/O refusal, nothing created.
        QCOMPARE(runCli({"import", u8(tmp_.filePath("missing.mid")), "--into", u8(tmp_.filePath("w3"))}).code, mg::wscli::kExitIo);
        QVERIFY(!QFileInfo::exists(tmp_.filePath("w3")));
    }

    // MG-334: workspace library on real folders.
    void libraryRebuildResolveAndInterrupted() {
        const QString r1 = tmp_.filePath("lib-root1"), r2 = tmp_.filePath("lib-root2");
        QVERIFY(QDir().mkpath(r1) && QDir().mkpath(QDir(r2).filePath("sub")));
        const QString a = QDir(r1).filePath("a.mgworkspace"), b = QDir(r2).filePath("sub/b.mgworkspace");
        QCOMPARE(runCli({"create", u8(a), "--title", "Alpha"}).code, 0);
        QCOMPARE(runCli({"create", u8(b), "--title", "Beta"}).code, 0);
        const std::string idA = runCli({"info", u8(a), "--json"}).json()["workspace"]["id"].asString();
        const std::string idB = runCli({"info", u8(b), "--json"}).json()["workspace"]["id"].asString();
        const QString index = tmp_.filePath("songs.library.json");
        auto hashes = [&]() {
            QStringList all;
            for (const QString& d : {a, b})
                for (const QString& f : {QStringLiteral("workspace.sqlite"), QStringLiteral("workspace.lock")})
                    all << QString::fromLatin1(fileHash(QDir(d).filePath(f)).toHex());
            return all;
        };
        const QStringList before = hashes();

        // Rebuild over two roots (one missing) while another session holds Alpha.
        {
            auto held = ProjectLock::tryAcquire(u8(a), "studio-under-test");
            QVERIFY(held.ok() && held->lock);
            const Out r = runCli({"library", "rebuild", "--index", u8(index), "--root", u8(r1), "--root", u8(r2), "--root",
                                  u8(tmp_.filePath("no-such-root")), "--json"});
            QVERIFY2(r.code == 0, r.out.c_str());
            QCOMPARE(r.json()["entries"].asInt(), std::int64_t(2));
            QCOMPARE(r.json()["absentRoots"].size(), std::size_t(1));
        }
        QCOMPARE(runCli({"library", "opened", u8(b), "--index", u8(index)}).code, 0);
        const mg::Json recent = runCli({"library", "list", "--index", u8(index), "--recent", "5", "--json"}).json();
        QCOMPARE(recent["entries"].size(), std::size_t(1));
        QCOMPARE(recent["entries"].asArray()[0]["id"].asString(), idB);
        QCOMPARE(hashes().mid(2), before.mid(2));  // Beta untouched (Alpha's lock description changed by the held lock above)
        QCOMPARE(hashes()[0], before[0]);

        // Delete the library: rebuild lists every song again. Damage it: reported, then replaced.
        QVERIFY(QFile::remove(index));
        QCOMPARE(runCli({"library", "list", "--index", u8(index)}).code, mg::wscli::kExitIo);
        QCOMPARE(runCli({"library", "rebuild", "--index", u8(index), "--root", u8(r1), "--root", u8(r2)}).code, 0);
        QCOMPARE(runCli({"library", "list", "--index", u8(index), "--json"}).json()["entries"].size(), std::size_t(2));
        {
            QFile f(index);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("{\"schema\":\"mg.workspace.library/1\",\"entries\":[");
        }
        const Out damaged = runCli({"library", "list", "--index", u8(index)});
        QCOMPARE(damaged.code, mg::wscli::kExitIo);
        QVERIFY(damaged.err.find("library rebuild") != std::string::npos);
        const Out rebuilt = runCli({"library", "rebuild", "--index", u8(index), "--root", u8(r1), "--root", u8(r2), "--json"});
        QCOMPARE(rebuilt.code, 0);
        QVERIFY(rebuilt.json()["note"].asString().find("replaced") != std::string::npos);
        QCOMPARE(runCli({"library", "list", "--index", u8(index), "--json"}).json()["entries"].size(), std::size_t(2));
        QCOMPARE(hashes()[0], before[0]);
        QCOMPARE(hashes()[2], before[2]);

        // Moved: found at the single new location and recorded.
        QVERIFY(QDir().mkpath(QDir(r1).filePath("moved")));
        const QString moved = QDir(r1).filePath("moved/a.mgworkspace");
        QVERIFY(QDir().rename(a, moved));
        Out res = runCli({"library", "resolve", idA, "--index", u8(index), "--root", u8(r1), "--root", u8(r2), "--json"});
        QCOMPARE(res.code, 0);
        QCOMPARE(QString::fromStdString(res.json()["kind"].asString()), QStringLiteral("moved"));
        QVERIFY(res.json()["path"].asString().find("moved") != std::string::npos);

        // Copied: while the remembered location still holds the song it is used (copies listed); once it is gone, two
        // locations remain and no choice is made.
        const QString copy = QDir(r2).filePath("copy.mgworkspace");
        QVERIFY(QDir().mkpath(copy));
        for (const QString& f : QDir(moved).entryList(QDir::Files)) QVERIFY(QFile::copy(QDir(moved).filePath(f), QDir(copy).filePath(f)));
        res = runCli({"library", "resolve", idA, "--index", u8(index), "--root", u8(r1), "--root", u8(r2), "--json"});
        QCOMPARE(res.code, 0);
        QCOMPARE(QString::fromStdString(res.json()["kind"].asString()), QStringLiteral("found"));
        QCOMPARE(res.json()["candidates"].size(), std::size_t(1));
        const QString moved2 = QDir(r1).filePath("moved2.mgworkspace");
        QVERIFY(QDir().rename(moved, moved2));
        res = runCli({"library", "resolve", idA, "--index", u8(index), "--root", u8(r1), "--root", u8(r2), "--json"});
        QCOMPARE(res.code, mg::wscli::kExitRefused);
        QCOMPARE(QString::fromStdString(res.json()["kind"].asString()), QStringLiteral("ambiguous"));
        QCOMPARE(res.json()["candidates"].size(), std::size_t(2));
        QVERIFY(QDir(copy).removeRecursively());
        QVERIFY(QDir().rename(moved2, moved));

        // Replaced: another song now lives at the remembered location; it is rejected, the real one is found.
        const QString elsewhere = QDir(r2).filePath("elsewhere.mgworkspace");
        QVERIFY(QDir().rename(moved, elsewhere));
        QCOMPARE(runCli({"create", u8(moved), "--title", "Impostor"}).code, 0);
        res = runCli({"library", "resolve", idA, "--index", u8(index), "--root", u8(r1), "--root", u8(r2), "--json"});
        QCOMPARE(res.code, 0);
        QVERIFY(res.json()["oldPathRejected"].asBool());
        QVERIFY(res.json()["path"].asString().find("elsewhere") != std::string::npos);

        // Crashed session description (state "held" with no holder) and a damaged workspace.
        {
            QFile lock(QDir(b).filePath("workspace.lock"));
            QVERIFY(lock.open(QIODevice::WriteOnly | QIODevice::Truncate));
            lock.write(R"({"schema":"mg.workspace.lock/1","pid":4242,"app":"MidiGenesis","appVersion":"test","startedAt":"2026-11-30T10:00:00.000Z","session":"00000000000000000000000000000000","state":"held"})");
        }
        const QString broken = QDir(r2).filePath("broken.mgworkspace");
        QVERIFY(QDir().mkpath(broken));
        {
            QFile db(QDir(broken).filePath("workspace.sqlite"));
            QVERIFY(db.open(QIODevice::WriteOnly));
            db.write(QByteArray(8192, 'x'));
        }
        const QByteArray brokenHash = fileHash(QDir(broken).filePath("workspace.sqlite"));
        const Out last = runCli({"library", "rebuild", "--index", u8(index), "--root", u8(r1), "--root", u8(r2), "--json"});
        QCOMPARE(last.code, 0);
        QCOMPARE(last.json()["unreadable"].asInt(), std::int64_t(1));
        QCOMPARE(fileHash(QDir(broken).filePath("workspace.sqlite")), brokenHash);
        const mg::Json all = runCli({"library", "list", "--index", u8(index), "--json"}).json();
        bool betaInterrupted = false, alphaInterrupted = true;
        for (const auto& e : all["entries"].asArray()) {
            if (e["id"].asString() == idB) betaInterrupted = e["interrupted"].asBool();
            if (e["id"].asString() == idA) alphaInterrupted = e["interrupted"].asBool();
        }
        QVERIFY(betaInterrupted);
        QVERIFY(!alphaInterrupted);
        // Forget removes the entry only.
        QCOMPARE(runCli({"library", "forget", idB, "--index", u8(index)}).code, 0);
        QVERIFY(QFileInfo::exists(QDir(b).filePath("workspace.sqlite")));
        QCOMPARE(runCli({"library", "forget", idB, "--index", u8(index)}).code, mg::wscli::kExitRefused);

        // Scan depth bound: five levels below the root is beyond the default depth 4.
        const QString deepRoot = tmp_.filePath("lib-deep");
        const QString deep = QDir(deepRoot).filePath("1/2/3/4/deep.mgworkspace");
        QVERIFY(QDir().mkpath(QDir(deepRoot).filePath("1/2/3/4")));
        QCOMPARE(runCli({"create", u8(deep), "--title", "Deep"}).code, 0);
        const QString deepIndex = tmp_.filePath("deep.library.json");
        QCOMPARE(runCli({"library", "rebuild", "--index", u8(deepIndex), "--root", u8(deepRoot), "--json"}).json()["entries"].asInt(), std::int64_t(0));
        QCOMPARE(runCli({"library", "rebuild", "--index", u8(deepIndex), "--root", u8(deepRoot), "--depth", "6", "--json"}).json()["entries"].asInt(),
                 std::int64_t(1));
        QCOMPARE(runCli({"library", "rebuild", "--index", u8(deepIndex), "--root", u8(deepRoot), "--depth", "9"}).code, mg::wscli::kExitUsage);
    }

    // MG-335: health report and guarded writes on real files.
    void healthReportAndGuardedWrites() {
        const QString dir = tmp_.filePath("health.mgworkspace");
        QCOMPARE(runCli({"create", u8(dir), "--title", "Health"}).code, 0);
        const QString db = QDir(dir).filePath("workspace.sqlite"), lock = QDir(dir).filePath("workspace.lock");
        auto historyOf = [&](const QString& d) { return runCli({"history", u8(d), "--json"}).out; };
        auto commitReq = [&](const QString& d, int pitch) {
            const std::string token = runCli({"history", u8(d), "--json"}).json()["revisions"].asArray()[0]["token"].asString();
            mg::Json p = mg::Json::object();
            p["branch"] = "main";
            p["base"] = token;
            p["kind"] = "manual_edit";
            p["reason"] = "health test";
            p["score"] = mg::toJson(scoreWith(pitch));
            return makeCommand("change.commit", p).dump();
        };
        QCOMPARE(runCli({"command", u8(dir), "--request", "-"}, commitReq(dir, 60)).code, 0);

        // Clean: writes allowed, last save shown; the check changes nothing.
        const QByteArray dbBefore = fileHash(db), lockBefore = fileHash(lock);
        Out h = runCli({"health", u8(dir), "--json"});
        QCOMPARE(h.code, 0);
        QVERIFY(h.json()["writesAllowed"].asBool());
        QCOMPARE(h.json()["integrity"].asString(), std::string("ok"));
        QCOMPARE(h.json()["lastCommit"]["sequence"].asInt(), std::int64_t(2));
        QCOMPARE(h.json()["lastCommit"]["author"].asString(), std::string("user"));
        QVERIFY(h.json()["freeBytes"].isInt());
        QCOMPARE(fileHash(db), dbBefore);
        QCOMPARE(fileHash(lock), lockBefore);

        // Held by another session: read-only cause with the holder, exit 7.
        {
            auto held = ProjectLock::tryAcquire(u8(dir), "studio-under-test");
            QVERIFY(held.ok() && held->lock);
            h = runCli({"health", u8(dir), "--json"});
            QCOMPARE(h.code, mg::wscli::kExitRefused);
            QCOMPARE(h.json()["readOnly"].asString(), std::string("held_by_other_session"));
            QVERIFY(h.out.find("studio-under-test") != std::string::npos);
        }

        // Low space (margin above the drive's free space): writes refused before anything is written.
        const std::string before = historyOf(dir);
        const Out low = runCli({"command", u8(dir), "--request", "-", "--min-free-mb", "1000000000"}, commitReq(dir, 61));
        QCOMPARE(low.code, mg::wscli::kExitRefused);
        QCOMPARE(QString::fromStdString(low.json()["error"]["code"].asString()), QStringLiteral("ws.health.low_space"));
        QCOMPARE(historyOf(dir), before);
        QCOMPARE(runCli({"health", u8(dir), "--min-free-mb", "1000000000"}).code, mg::wscli::kExitRefused);
        QCOMPARE(runCli({"import", u8(tmp_.filePath("nothing.mgproj")), "--into", u8(tmp_.filePath("h-imp")), "--min-free-mb", "x"}).code,
                 mg::wscli::kExitUsage);

        // File marked read-only: reported with its cause.
        QVERIFY(QFile::setPermissions(db, QFileDevice::ReadOwner | QFileDevice::ReadUser));
        h = runCli({"health", u8(dir), "--json"});
        QCOMPARE(h.json()["readOnly"].asString(), std::string("file_not_writable"));
        QCOMPARE(h.code, mg::wscli::kExitRefused);
        QVERIFY(QFile::setPermissions(db, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser));

        // Damaged copy: problems listed (exit 5); a write is refused and the copy's bytes do not change.
        const QString copyDir = tmp_.filePath("health-damaged.mgworkspace");
        QVERIFY(QDir().mkpath(copyDir));
        const QString copy = QDir(copyDir).filePath("workspace.sqlite");
        QVERIFY(QFile::copy(db, copy));
        {
            QFile f(copy);
            QVERIFY(f.open(QIODevice::ReadWrite));
            QVERIFY(f.size() > 12288);
            QVERIFY(f.seek(8192));
            QCOMPARE(f.write(QByteArray(4096, static_cast<char>(0x5A))), qint64(4096));
        }
        const QByteArray damaged = fileHash(copy);
        h = runCli({"health", u8(copyDir), "--json"});
        QCOMPARE(h.code, mg::wscli::kExitValidation);
        QVERIFY(!h.json()["writesAllowed"].asBool());
        QVERIFY(h.json()["problems"].size() >= 1);
        QCOMPARE(fileHash(copy), damaged);
        mg::Json p = mg::Json::object();
        p["name"] = "after-damage";
        p["kind"] = "draft";
        p["from"] = "main";
        const Out refused = runCli({"command", u8(copyDir), "--request", "-"}, makeCommand("branch.create", p).dump());
        QCOMPARE(refused.code, mg::wscli::kExitValidation);
        const std::string refusedCode = refused.json()["error"]["code"].asString();
        QVERIFY2(refusedCode == "ws.health.corrupt" || refusedCode == "ws.store.corrupt", refusedCode.c_str());
        QCOMPARE(fileHash(copy), damaged);
        // The intact original still accepts the same write.
        QCOMPARE(runCli({"command", u8(dir), "--request", "-"}, makeCommand("branch.create", p).dump()).code, 0);
        // Header-damaged copy that cannot be opened at all: reported damaged, exit 5.
        const QString dead = tmp_.filePath("health-dead.mgworkspace");
        QVERIFY(QDir().mkpath(dead));
        {
            QFile f(QDir(dead).filePath("workspace.sqlite"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(8192, 'z'));
        }
        QCOMPARE(runCli({"health", u8(dead)}).code, mg::wscli::kExitValidation);
    }

    // FR-011: no account name, address or profile folder of the person in what is printed. All values are made up; the paths
    // that the command names are the only ones that may be shown.
    void printsNothingAboutThePerson() {
        const std::vector<std::pair<QByteArray, QByteArray>> planted = {{"USERNAME", "FAKE-person"},
                                                                        {"USER", "FAKE-person"},
                                                                        {"USERPROFILE", tmp_.filePath("FAKE-profile").toUtf8()},
                                                                        {"HOME", tmp_.filePath("FAKE-profile").toUtf8()},
                                                                        {"EMAIL", "FAKE-address@example.invalid"}};
        std::vector<std::pair<bool, QByteArray>> before;
        for (const auto& [name, value] : planted) {
            before.emplace_back(qEnvironmentVariableIsSet(name.constData()), qgetenv(name.constData()));
            qputenv(name.constData(), value);
        }
        const std::string song = u8(ws_), missing = u8(tmp_.filePath("nowhere"));
        const std::vector<std::vector<std::string>> commands = {
            {"info", song}, {"info", song, "--json"}, {"history", song}, {"history", song, "--json"}, {"validate", song},
            {"validate", song, "--json"}, {"health", song}, {"health", song, "--json"}, {"export", song, "--out", u8(tmp_.filePath("person.mgproj")), "--json"},
            {"export", song, "--out", u8(tmp_.filePath("person.wav"))}, {"info", missing}, {"info", missing, "--json"}, {"validate", missing}, {"frobnicate"}};
        std::vector<Out> shown;
        for (const auto& c : commands) shown.push_back(runCli(c));
        for (std::size_t i = 0; i < planted.size(); ++i) {
            if (before[i].first) qputenv(planted[i].first.constData(), before[i].second);
            else qunsetenv(planted[i].first.constData());
        }
        for (std::size_t i = 0; i < shown.size(); ++i) {
            const std::string text = shown[i].out + shown[i].err;
            QVERIFY2(!text.empty(), commands[i].front().c_str());
            QVERIFY2(text.find("FAKE-") == std::string::npos, (commands[i].front() + ": " + text).c_str());
        }
    }

    void usageAndVersion() {
        QCOMPARE(runCli({}).code, mg::wscli::kExitUsage);
        QCOMPARE(runCli({"frobnicate"}).code, mg::wscli::kExitUsage);
        const Out v = runCli({"--version"});
        QCOMPARE(v.code, 0);
        QVERIFY(v.out.rfind("midigenesis_ws ", 0) == 0);
        static_assert(mg::wscli::kExitRefused == 7, "contract exit code");
    }
};

MG_QTEST_GUILESS_MAIN(test_ws_cli, TestWsCli)
#include "test_ws_cli.moc"
