// MG-4145: a person can edit a kept candidate as a child, on the command line
// (specs/4145-mg-4145-kept-candidate-edited-as-child). A song whose Lead has one locked note inside bars 2-3; kept
// candidate P raises the other notes of bars 2-3. `candidate edit DIR --id P --from F` keeps F as a child of P: the child
// names P, P and the song head are unchanged. A change of the locked note, a change outside P's scope, F equal to P, an
// unknown id and a file that is not JSON are refused and keep nothing. Planted: keepEdit not called, or keep with a
// proposal made from the head (no parent scope or locks); these checks fail.
#include "mg_test_main.h"
#include <QDir>
#include <QCryptographicHash>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <functional>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "../../core_standalone/damaged_candidate_plant.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg;

namespace {

struct Out {
    int code = -1;
    std::string out, err;
    Json json() const {
        auto j = Json::parse(out);
        return j.ok() ? j.value() : Json();
    }
};

Out runWs(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

constexpr Tick kLockedStart = 2400;  // inside the scope [1920, 3840)

struct Made {
    std::string parent;
    Composition parentResult;
};

bool inScope(const Note& n) { return n.start >= 1920 && n.start < 3840 && !n.locked; }
void raiseScope(Composition& c) {
    for (auto& n : c.tracks[0].notes)
        if (inScope(n)) n.pitch += 2;
}

// The song, then kept candidate P: by default bars 2-3 of Lead raised a tone, the locked note kept. `change` makes another
// candidate; it is kept as the AI verbs keep theirs, which may change controllers and bends too (MG-4133).
std::optional<Made> makeSong(const std::string& dir, const std::function<void(Composition&)>& change = raiseScope) {
    if (runWs({"create", dir, "--title", "Child"}).code != 0) return std::nullopt;
    auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, false);
    if (!store.ok()) return std::nullopt;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return std::nullopt;
    Composition c;
    c.title = "Child";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.controls.push_back({1920, ControlType::ControlChange, 11, 100});
    for (int b = 0; b < 16; ++b) {
        Note n{c.allocateId(), b * 480, 400, 60 + b % 5, 90};
        n.locked = n.start == kLockedStart;
        t.notes.push_back(n);
    }
    c.tracks = {t};
    auto head = svc->snapshot("main").value();
    ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::LockChange, "song", "song", {}};  // the locked note
    if (!svc->commit(req, ws::Actor::user()).ok()) return std::nullopt;
    head = svc->snapshot("main").value();
    const Composition& base = head.envelope.score;
    edit::ScopedProposal p;
    p.baseToken = head.token.str();
    p.base = base;
    p.result = base;
    change(p.result);
    p.scope.tracks = {base.tracks[0].id};
    p.scope.begin = 1920;
    p.scope.end = 3840;
    p.report.scope = p.scope;
    p.report.eventHash = edit::canonicalEventHash(p.result, p.scope.tracks);
    auto flow = orch::CandidateFlow::open(svc.value(), "main");
    if (!flow.ok()) return std::nullopt;
    edit::CandidateDetails d;
    d.tool = "generator.apply";
    d.seed = 1;
    auto kept = flow->keep(p, d, orch::CandidateSource::Tool);
    if (!kept.ok()) return std::nullopt;
    const Composition* res = flow->resultOf(kept.value());
    if (!res) return std::nullopt;
    return Made{kept.value(), *res};
}

std::optional<Composition> readScore(const std::string& path) {
    QFile f(QString::fromStdString(path));
    if (!f.open(QIODevice::ReadOnly)) return std::nullopt;
    auto j = Json::parse(f.readAll().toStdString());
    if (!j.ok()) return std::nullopt;
    auto c = compositionFromJson(j.value());
    if (!c.ok()) return std::nullopt;
    return c.value();
}

std::string writeScore(QTemporaryDir& d, const QString& name, const Composition& c) {
    const QString path = d.filePath(name);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return {};
    f.write(QByteArray::fromStdString(toJson(c).dump(1)));
    return path.toStdString();
}

// The score with the note starting at `start` raised by one semitone.
Composition raised(Composition c, Tick start) {
    for (auto& n : c.tracks[0].notes)
        if (n.start == start) n.pitch += 1;
    return c;
}

std::string headOf(const std::string& dir) { return runWs({"history", dir, "--json"}).json()["revisions"].asArray().front()["id"].asString(); }

QByteArray dbHash(const std::string& dir) {
    QFile f(QDir(QString::fromStdString(dir)).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}

// One letter of "base_revision" in the newest commit record, the JSON still valid (MG-4050's planted history damage).
bool damageCommitRecord(const std::string& dir) {
    static std::atomic<int> n{0};
    const QString name = QStringLiteral("mg4145_edit_%1").arg(n++);
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(QDir(QString::fromStdString(dir)).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
        if (db.open()) {
            QSqlQuery q(db);
            ok = q.exec(QStringLiteral("UPDATE events SET payload = replace(payload, '\"base_revision\"', '\"base_revisiom\"') "
                                       "WHERE seq = (SELECT max(seq) FROM events WHERE kind = 'revision.committed' AND payload LIKE '%\"base_revision\"%')")) &&
                 q.numRowsAffected() == 1;
            if (!ok) qWarning() << q.lastError().text();
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return ok;
}

std::vector<Json> kept(const std::string& dir) { return runWs({"candidates", dir, "--json"}).json()["candidates"].asArray(); }

}  // namespace

class TestMg4145CandidateEditCli : public QObject {
    Q_OBJECT
private slots:
    // AC-1: the child names its parent; the parent and the song are unchanged.
    void commandLineChild() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        const std::string head = headOf(dir);
        const auto before = kept(dir);
        QCOMPARE(before.size(), std::size_t(1));
        const std::string f = writeScore(d, "child.json", raised(m->parentResult, 1920));
        const Out e = runWs({"candidate", "edit", dir, "--id", m->parent, "--from", f, "--json"});
        QVERIFY2(e.code == 0, (e.out + e.err).c_str());
        const std::string child = e.json()["child"].asString();
        QCOMPARE(QString::fromStdString(e.json()["parent"].asString()), QString::fromStdString(m->parent));
        const auto after = kept(dir);
        QCOMPARE(after.size(), std::size_t(2));
        bool parentSame = false, childNamesParent = false;
        for (const Json& k : after) {
            if (k["id"].asString() == m->parent) parentSame = k["state"].asString() == before[0]["state"].asString() && k["parent"].isNull();
            if (k["id"].asString() == child) childNamesParent = k["parent"].asString() == m->parent && k["tool"].asString() == "person.edit";
        }
        QVERIFY(parentSame);
        QVERIFY(childNamesParent);
        QCOMPARE(QString::fromStdString(headOf(dir)), QString::fromStdString(head));  // the song is unchanged
        const Out text = runWs({"candidates", dir});
        QVERIFY2(text.out.find("child of " + m->parent.substr(0, 12)) != std::string::npos, text.out.c_str());
        // a child of the child
        const std::string f2 = writeScore(d, "grandchild.json", raised(raised(m->parentResult, 1920), 2880));
        const Out g = runWs({"candidate", "edit", dir, "--id", child, "--from", f2});
        QVERIFY2(g.code == 0 && g.out.find("as a child of " + child) != std::string::npos, (g.out + g.err).c_str());
    }

    // Reader W fault 2: the person gets a kept candidate's notes with `candidate export`, edits that file and keeps it as
    // a child. A file written from the song (`export --format json`, the README's earlier way) holds the song's notes
    // where the candidate changed them; it is refused by name, nothing is kept and the database is unchanged.
    void exportThenEditAndSongFileRefused() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        const std::string out = d.filePath("candidate.json").toStdString();
        const Out ex = runWs({"candidate", "export", dir, "--id", m->parent, "--out", out});
        QVERIFY2(ex.code == 0 && ex.out.find("candidate edit " + dir + " --id " + m->parent) != std::string::npos, (ex.out + ex.err).c_str());
        const auto exported = readScore(out);
        QVERIFY(exported);
        QCOMPARE(QString::fromStdString(toJson(*exported).dump()), QString::fromStdString(toJson(m->parentResult).dump()));
        const Out exj = runWs({"candidate", "export", dir, "--id", m->parent, "--out", out, "--overwrite", "--json"});
        QVERIFY2(exj.code == 0 && exj.json()["candidate"].asString() == m->parent && exj.json()["number"].asInt() == 1, exj.out.c_str());
        // the exported file, one note in bar 2 changed, is kept as a child
        const std::string edited = writeScore(d, "edited.json", raised(*exported, 1920));
        const Out e = runWs({"candidate", "edit", dir, "--id", m->parent, "--from", edited, "--json"});
        QVERIFY2(e.code == 0 && e.json()["parent"].asString() == m->parent, (e.out + e.err).c_str());
        QCOMPARE(kept(dir).size(), std::size_t(2));
        // the song's notes with the same change: refused by name
        const std::string song = d.filePath("song-export.json").toStdString();
        QCOMPARE(runWs({"export", dir, "--format", "json", "--out", song}).code, 0);
        const auto songScore = readScore(song);
        QVERIFY(songScore);
        const std::string fromSong = writeScore(d, "from-song.json", raised(*songScore, 1920));
        const QByteArray before = dbHash(dir);
        const Out r = runWs({"candidate", "edit", dir, "--id", m->parent, "--from", fromSong});
        const std::string rAll = r.out + r.err;
        QVERIFY2(r.code != 0 && rAll.find("error: candidate.not_from_candidate: ") == 0 && rAll.find("candidate export") != std::string::npos &&
                     rAll.find("nothing was kept") != std::string::npos,
                 rAll.c_str());
        QCOMPARE(kept(dir).size(), std::size_t(2));
        QCOMPARE(dbHash(dir), before);
        // export refusals: an unknown id, an existing file, a file inside the song folder
        const Out unknown = runWs({"candidate", "export", dir, "--id", std::string(64, 'a'), "--out", d.filePath("u.json").toStdString()});
        QVERIFY2(unknown.code != 0 && (unknown.out + unknown.err).find("error: candidate.unknown: ") == 0, (unknown.out + unknown.err).c_str());
        QVERIFY(runWs({"candidate", "export", dir, "--id", m->parent, "--out", out}).err.find("ws.cli.exists") != std::string::npos);
        QVERIFY(runWs({"candidate", "export", dir, "--id", m->parent, "--out", dir + "/inside.json"}).err.find("ws.cli.inside_workspace") != std::string::npos);
        QCOMPARE(dbHash(dir), before);
    }

    // Reader II fault 1: a candidate that only takes notes away, and one that changes only a controller or only a bend,
    // are told from the song's file too. The song's file with one note changed is refused by name and keeps nothing; the
    // candidate's own file with the same change is kept, and the child still has what the candidate changed.
    // Planted: `if (added.empty()) return false;` -> the removed notes come back without a word.
    void songFileRefusedForEveryChange() {
        struct Case {
            const char* name;
            std::function<void(Composition&)> change;
        };
        const std::vector<Case> cases = {
            {"removes notes", [](Composition& c) { std::erase_if(c.tracks[0].notes, [](const Note& n) { return n.start == 2880 || n.start == 3360; }); }},
            {"changes a controller", [](Composition& c) { c.tracks[0].controls[0].b = 40; }},
            {"removes a controller", [](Composition& c) { c.tracks[0].controls.clear(); }},
            {"adds a bend", [](Composition& c) { c.tracks[0].controls.push_back({2880, ControlType::PitchBend, 0, 2000}); }},
        };
        for (const Case& k : cases) {
            QTemporaryDir d;
            const std::string dir = d.filePath("song").toStdString();
            const auto m = makeSong(dir, k.change);
            QVERIFY2(m, k.name);
            const std::string song = d.filePath("song.json").toStdString(), own = d.filePath("own.json").toStdString();
            QCOMPARE(runWs({"export", dir, "--format", "json", "--out", song}).code, 0);
            QCOMPARE(runWs({"candidate", "export", dir, "--id", m->parent, "--out", own}).code, 0);
            const auto songScore = readScore(song), ownScore = readScore(own);
            QVERIFY2(songScore && ownScore, k.name);
            const Out r = runWs({"candidate", "edit", dir, "--id", m->parent, "--from", writeScore(d, "from-song.json", raised(*songScore, 1920))});
            QVERIFY2(r.code != 0 && r.err.find("error: candidate.not_from_candidate: ") == 0 && r.err.find("candidate export") != std::string::npos,
                     (std::string(k.name) + ": " + r.out + r.err).c_str());
            QCOMPARE(kept(dir).size(), std::size_t(1));
            const Out e = runWs({"candidate", "edit", dir, "--id", m->parent, "--from", writeScore(d, "from-own.json", raised(*ownScore, 1920)), "--json"});
            QVERIFY2(e.code == 0, (std::string(k.name) + ": " + e.out + e.err).c_str());
            const std::string child = d.filePath("child.json").toStdString();
            QCOMPARE(runWs({"candidate", "export", dir, "--id", e.json()["child"].asString(), "--out", child}).code, 0);
            const auto childScore = readScore(child);
            QVERIFY2(childScore && childScore->tracks[0].controls == m->parentResult.tracks[0].controls &&
                         childScore->tracks[0].notes.size() == m->parentResult.tracks[0].notes.size(),
                     k.name);
        }
    }

    // AC-2: locks and scope hold for the child; refusals keep nothing.
    void commandLineLocksScope() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        const std::string head = headOf(dir);
        auto refused = [&](const std::vector<std::string>& args, const char* what) {
            const Out r = runWs(args);
            const std::string all = r.out + r.err;
            QVERIFY2(r.code != 0 && all.find("error: ") == 0 && all.find("nothing was kept") != std::string::npos, (std::string(what) + ": " + all).c_str());
            QCOMPARE(kept(dir).size(), std::size_t(1));
        };
        refused({"candidate", "edit", dir, "--id", m->parent, "--from", writeScore(d, "locked.json", raised(m->parentResult, kLockedStart))}, "locked note");
        refused({"candidate", "edit", dir, "--id", m->parent, "--from", writeScore(d, "outside.json", raised(m->parentResult, 0))}, "outside the scope");
        refused({"candidate", "edit", dir, "--id", m->parent, "--from", writeScore(d, "same.json", m->parentResult)}, "unchanged");
        refused({"candidate", "edit", dir, "--id", std::string(64, 'a'), "--from", writeScore(d, "x.json", raised(m->parentResult, 1920))}, "unknown id");
        {
            QFile f(d.filePath("notjson.json"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("not json");
        }
        const Out nj = runWs({"candidate", "edit", dir, "--id", m->parent, "--from", d.filePath("notjson.json").toStdString()});
        QCOMPARE(nj.code, 2);
        QVERIFY2(nj.err.find("error: ws.cli.usage: ") == 0, nj.err.c_str());
        // the way it names is one that `candidate edit` takes (reader II fault 2)
        QVERIFY2(nj.err.find("midigenesis_ws candidate export " + dir + " --id " + m->parent) != std::string::npos, nj.err.c_str());
        QVERIFY2(nj.err.find("export --format json") == std::string::npos, nj.err.c_str());
        QCOMPARE(QString::fromStdString(headOf(dir)), QString::fromStdString(head));
    }
    // FR-006 and FR-008 (converge, on paper 2026-12-23): the child is recorded as the person's edit from the command
    // line (tool person.edit, surface "command line"); the command takes the song's lock like every writing command
    // (refused with ws.cli.in_use while another session holds it, nothing kept); `--branch` defaults to main and an
    // unknown branch is refused with nothing kept.
    void commandLineLockSurfaceBranch() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        const Out e = runWs({"candidate", "edit", dir, "--id", m->parent, "--from", writeScore(d, "child.json", raised(m->parentResult, 1920)), "--note", "my edit", "--json"});
        QVERIFY2(e.code == 0, (e.out + e.err).c_str());
        const std::string child = e.json()["child"].asString();
        QCOMPARE(QString::fromStdString(e.json()["branch"].asString()), QStringLiteral("main"));  // FR-003 (T014)
        {
            auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, true);
            QVERIFY(store.ok());
            auto svc = ws::WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            auto flow = orch::CandidateFlow::open(svc.value(), "main");  // the default branch
            QVERIFY(flow.ok());
            const auto* c = flow->find(child);
            QVERIFY2(c, "the child is not on main");
            QCOMPARE(QString::fromStdString(c->record.details.tool), QStringLiteral("person.edit"));
            QCOMPARE(QString::fromStdString(c->note), QStringLiteral("my edit"));  // FR-003 --note (T014)
            const auto& ps = c->record.details.parameters;
            QVERIFY2(ps.count("surface") && ps.at("surface") == "command line", "the child does not name the command line");
        }
        QCOMPARE(kept(dir).size(), std::size_t(2));
        {
            auto held = ws::ProjectLock::tryAcquire(dir, "studio-under-test");
            QVERIFY(held.ok() && held->lock);
            const Out r = runWs({"candidate", "edit", dir, "--id", m->parent, "--from", writeScore(d, "while-held.json", raised(m->parentResult, 2880))});
            QVERIFY2(r.code != 0 && (r.out + r.err).find("ws.cli.in_use") != std::string::npos, (r.out + r.err).c_str());
        }
        QCOMPARE(kept(dir).size(), std::size_t(2));  // nothing kept while the song was held
        const Out nb = runWs({"candidate", "edit", dir, "--id", m->parent, "--branch", "no-such-branch", "--from", writeScore(d, "nb.json", raised(m->parentResult, 2880))});
        QVERIFY2(nb.code != 0 && (nb.out + nb.err).find("error: ") == 0, (nb.out + nb.err).c_str());
        QCOMPARE(kept(dir).size(), std::size_t(2));
    }

    // US2 scenario 3 and FR-008 (second reading, 2026-12-23): a damaged kept record named by its id is refused with a
    // code, nothing kept; on a song whose history is damaged the write guard refuses `candidate edit` (ws.health.corrupt,
    // MG-4050) and the database keeps its bytes.
    void commandLineDamagedAndGuard() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        {
            auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, false);
            QVERIFY(store.ok());
            auto svc = ws::WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            auto flow = orch::CandidateFlow::open(svc.value(), "main");
            QVERIFY(flow.ok());
            QVERIFY(test4186::plantKept(svc.value(), flow->find(m->parent)->branch, "kept-damaged", "not json"));
        }
        const Out dmg = runWs({"candidate", "edit", dir, "--id", "kept-damaged", "--from", writeScore(d, "dmg.json", raised(m->parentResult, 1920))});
        const std::string dall = dmg.out + dmg.err;
        QVERIFY2(dmg.code != 0 && dall.find("error: candidate.") == 0 && dall.find("nothing was kept") != std::string::npos, dall.c_str());
        QCOMPARE(kept(dir).size(), std::size_t(1));

        const std::string other = d.filePath("history").toStdString();
        const auto m2 = makeSong(other);
        QVERIFY(m2);
        QVERIFY(damageCommitRecord(other));
        const QByteArray before = dbHash(other);
        const Out g = runWs({"candidate", "edit", other, "--id", m2->parent, "--from", writeScore(d, "g.json", raised(m2->parentResult, 1920))});
        const std::string gall = g.out + g.err;
        QVERIFY2(g.code != 0 && gall.find("ws.health.corrupt") != std::string::npos && gall.find("history: ws.graph.commit_record") != std::string::npos,
                 gall.c_str());
        QCOMPARE(dbHash(other), before);  // nothing written
    }
};

MG_QTEST_GUILESS_MAIN(mg4145_candidate_edit_cli, TestMg4145CandidateEditCli)
#include "test_mg4145_candidate_edit_cli.moc"
