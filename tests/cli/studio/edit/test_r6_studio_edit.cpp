// MG-689 (R6-067) cli.r6_studio_edit: `midigenesis_ws studio edit apply` and `studio lock` on real (SQLite) project
// directories. The plan item 004 song main-01 (seed 20261203) is imported with `midigenesis_ws import` into two directories;
// one op file through `studio edit apply` on the first and the same piano-roll edits through the studio's document
// bridge (one gesture of the person) on the second give the same content and score hash. A track locked with `studio
// lock add` refuses an op on it through the real midigenesis_ws executable (exit 7) and the database bytes stay
// unchanged. A transcript (command, exit code, error code) is written to MG_R6_STUDIO_EDIT_TRANSCRIPT for the evidence.
// Offline: no provider, no network.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg::ws;

namespace {
std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

std::ostringstream& transcript() {
    static std::ostringstream t;
    return t;
}

struct Out {
    int code = -1;
    std::string out, err;
    mg::Json json() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
};

void record(const std::string& label, const Out& r) {
    const std::string err = r.json()["error"]["code"].asString();
    transcript() << label << " | exit " << r.code << (err.empty() ? "" : " | " + err) << "\n";
}

Out ws(std::vector<std::string> args, const std::string& label) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    record(label, r);
    return r;
}

QByteArray dbHash(const std::string& dir) {
    QCryptographicHash h(QCryptographicHash::Sha256);
    for (const char* name : {"/workspace.sqlite", "/workspace.sqlite-wal"}) {
        QFile f(QString::fromStdString(dir) + name);
        h.addData(QByteArray(name));
        if (f.open(QIODevice::ReadOnly)) h.addData(f.readAll());
    }
    return h.result();
}

Snapshot headOf(const std::string& dir) {
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dir + "/workspace.sqlite", ro);
    if (!store.ok()) return {};
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return {};
    auto s = svc->snapshot("main");
    return s.ok() ? s.value() : Snapshot{};
}
}  // namespace

class TestR6StudioEdit : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    std::string path(const QString& name) { return u8(tmp_.path() + "/" + name); }

    bool imported(const std::string& dir) {
        auto r = ws({"import", std::string(MG_R6_SONGS_DIR) + "/main-01.mgl", "--into", dir, "--seed", "20261203", "--json"},
                    "midigenesis_ws import main-01.mgl --into <dir> --seed 20261203");
        return r.code == 0;
    }

private slots:
    void cliEqualsStudioPathAndLockRefuses() {
        const std::string a = path("cli"), b = path("studio");
        QVERIFY(imported(a));
        QVERIFY(imported(b));
        const Snapshot head = headOf(a);
        QVERIFY(!head.revision.id.str().empty());
        QCOMPARE(head.revision.envelopeHash, headOf(b).revision.envelopeHash);
        const mg::Composition& s = head.envelope.score;
        QVERIFY(s.tracks.size() >= 2 && !s.tracks[0].notes.empty() && s.tracks[1].notes.size() >= 2);
        const auto t0 = s.tracks[0].id, t1 = s.tracks[1].id;
        const auto n0 = s.tracks[0].notes[0].id, n1 = s.tracks[1].notes[1].id;
        const int p0 = s.tracks[0].notes[0].pitch;
        const int semis = p0 < 120 ? 1 : -1;
        const std::string opsFile = path("ops.json");
        {
            std::ofstream f(opsFile, std::ios::binary);
            f << "[{\"op\":\"transpose\",\"notes\":[" << n0 << "],\"semitones\":" << semis << "},{\"op\":\"move\",\"notes\":[" << n1
              << "],\"delta_ticks\":120},{\"op\":\"remove\",\"notes\":[" << s.tracks[1].notes[0].id << "]}]";
        }
        // The CLI.
        auto dry = ws({"studio", "edit", "apply", "--ops", opsFile, "--dry-run", "--project", a, "--json"}, "studio edit apply --ops ops.json --dry-run");
        QVERIFY2(dry.code == 0, dry.out.c_str());
        auto r = ws({"studio", "edit", "apply", "--ops", opsFile, "--base-revision", head.revision.id.str(), "--project", a, "--json"},
                    "studio edit apply --ops ops.json --base-revision <head>");
        QVERIFY2(r.code == 0, r.out.c_str());
        QCOMPARE(dry.json()["result"]["content_hash"].asString(), r.json()["result"]["content_hash"].asString());
        // The studio path on the identical copy.
        {
            auto opened = openWorkspaceDirectory(b, "test-r6-studio-edit");
            QVERIFY(opened.ok() && !opened->readOnly);
            auto svc = WorkspaceService::open(*opened->store);
            QVERIFY(svc.ok());
            auto bridge = DocumentBridge::attach(svc.value(), "main");
            QVERIFY(bridge.ok());
            mg::Composition c = bridge->score();
            mg::roll::EditScope scope;
            scope.mode = mg::roll::EditMode::MultiTrack;
            for (const auto& t : c.tracks) scope.tracks.push_back(t.id);
            std::sort(scope.tracks.begin(), scope.tracks.end());
            scope.tracks.erase(std::unique(scope.tracks.begin(), scope.tracks.end()), scope.tracks.end());
            auto apply = [&](mg::roll::NoteEdit e) {
                e.scopeToken = scope.token();
                return mg::roll::applyEdit(c, e, scope).ok();
            };
            mg::roll::NoteEdit tr;
            tr.kind = mg::roll::EditKind::Move;
            tr.targets = {{n0, t0}};
            tr.deltaPitch = semis;
            QVERIFY(apply(tr));
            mg::roll::NoteEdit mv;
            mv.kind = mg::roll::EditKind::Move;
            mv.targets = {{n1, t1}};
            mv.deltaTick = 120;
            QVERIFY(apply(mv));
            mg::roll::NoteEdit rm;
            rm.kind = mg::roll::EditKind::Delete;
            rm.targets = {{s.tracks[1].notes[0].id, t1}};
            QVERIFY(apply(rm));
            QVERIFY(bridge->edit(c, "edit apply --ops ops.json (studio cli)").ok());
        }
        const Snapshot cli = headOf(a), studio = headOf(b);
        transcript() << "cli content hash " << cli.revision.envelopeHash << " | studio path content hash " << studio.revision.envelopeHash
                     << (cli.revision.envelopeHash == studio.revision.envelopeHash ? " | equal" : " | DIFFERENT") << "\n";
        QCOMPARE(cli.revision.envelopeHash, studio.revision.envelopeHash);
        QCOMPARE(cli.revision.scoreHash, studio.revision.scoreHash);

        // Lock the first track with the command, then an op on it through the real executable is refused.
        auto lk = ws({"studio", "lock", "add", "--kind", "track", "--track", std::to_string(t0), "--base-revision", cli.revision.id.str(),
                      "--project", a, "--json"},
                     "studio lock add --kind track --track <id> --base-revision <head>");
        QVERIFY2(lk.code == 0, lk.out.c_str());
        auto list = ws({"studio", "lock", "list", "--project", a, "--json"}, "studio lock list");
        QCOMPARE(list.json()["result"]["tracks"].size(), std::size_t(1));
        const std::string headRev = headOf(a).revision.id.str();
        const QByteArray bytes = dbHash(a);
        QProcess p;
        p.start(QStringLiteral(MG_WS_EXE), {"studio", "edit", "apply", "--ops", QString::fromStdString(opsFile), "--base-revision",
                                            QString::fromStdString(headRev), "--project", QString::fromStdString(a), "--json"});
        QVERIFY(p.waitForStarted(20000));
        QVERIFY(p.waitForFinished(120000));
        Out ex;
        ex.code = p.exitCode();
        ex.out = p.readAllStandardOutput().toStdString();
        record("midigenesis_ws studio edit apply --ops ops.json on a locked track (executable)", ex);
        QCOMPARE(ex.code, 7);
        QCOMPARE(ex.json()["error"]["code"].asString(), std::string("ws.service.locked"));
        QCOMPARE(dbHash(a), bytes);
        // Removing the lock needs the override.
        auto noOverride = ws({"studio", "lock", "remove", "--kind", "track", "--track", std::to_string(t0), "--base-revision", headRev, "--project", a,
                              "--json"},
                             "studio lock remove --kind track --track <id> (no override)");
        QCOMPARE(noOverride.code, 7);
        QCOMPARE(dbHash(a), bytes);
        auto removed = ws({"studio", "lock", "remove", "--kind", "track", "--track", std::to_string(t0), "--allow-lock-override", "--base-revision",
                           headRev, "--project", a, "--json"},
                          "studio lock remove --kind track --track <id> --allow-lock-override");
        QVERIFY2(removed.code == 0, removed.out.c_str());
    }

    // MG-3928 FR-005, the command-line user's way: a region lock added with `studio lock add --kind region` holds against
    // `studio edit apply`: exit 7, ws.service.locked, the refusal of the roll's edit step (pianoroll.region_locked) names
    // the lock and its reason, and nothing is written.
    void regionLockRefusedByStudioEdit() {
        const std::string a = path("region");
        QVERIFY(imported(a));
        const Snapshot head = headOf(a);
        const mg::Composition& s = head.envelope.score;
        QVERIFY(!s.tracks.empty() && !s.tracks[0].notes.empty());
        const mg::Note* first = &s.tracks[0].notes[0];
        for (const auto& n : s.tracks[0].notes)
            if (n.start < first->start) first = &n;
        // The lock covers the bar of track 0's earliest note (the song need not start with a note in bar 1).
        const int bar = s.timeMap.tickToBar(first->start).bar;
        const std::string from = std::to_string(bar), to = std::to_string(bar + 1);
        auto lk = ws({"studio", "lock", "add", "--kind", "region", "--start-bar", from, "--end-bar", to, "--reason", "approved opening",
                      "--base-revision", head.revision.id.str(), "--project", a, "--json"},
                     "studio lock add --kind region --start-bar <bar of the note> --end-bar <next bar> --reason 'approved opening' --base-revision <head>");
        QVERIFY2(lk.code == 0, lk.out.c_str());
        const std::string opsFile = path("region-ops.json");
        {
            std::ofstream f(opsFile, std::ios::binary);
            f << "[{\"op\":\"transpose\",\"notes\":[" << first->id << "],\"semitones\":" << (first->pitch < 120 ? 1 : -1) << "}]";
        }
        const std::string locked = headOf(a).revision.id.str();
        const QByteArray bytes = dbHash(a);
        auto r = ws({"studio", "edit", "apply", "--ops", opsFile, "--base-revision", locked, "--project", a, "--json"},
                    "studio edit apply --ops region-ops.json (a note of bar 1 under the region lock)");
        QCOMPARE(r.code, 7);
        QCOMPARE(r.json()["error"]["code"].asString(), std::string("ws.service.locked"));
        const std::string msg = r.json()["error"]["message"].asString();
        qInfo().noquote() << "studio edit apply under a region lock:" << QString::fromStdString(msg);
        QVERIFY2(msg.find("pianoroll.region_locked") != std::string::npos, msg.c_str());
        QVERIFY2(msg.find("region:rl1") != std::string::npos && msg.find("reason: approved opening") != std::string::npos, msg.c_str());
        QCOMPARE(dbHash(a), bytes);
        QCOMPARE(headOf(a).revision.id.str(), locked);
    }

    void cleanupTestCase() {
        const char* p = std::getenv("MG_R6_STUDIO_EDIT_TRANSCRIPT");
        if (p && *p) {
            std::ofstream f(p, std::ios::binary);
            f << "# cli.r6_studio_edit transcript (MG-689): command | exit code | error code\n" << transcript().str();
        }
    }
};

MG_QTEST_GUILESS_MAIN(r6_studio_edit, TestR6StudioEdit)
#include "test_r6_studio_edit.moc"
