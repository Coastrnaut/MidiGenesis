// MG-4186 on the command line: `midigenesis_ws candidates DIR` lists the readable kept candidates and names the damaged
// one by number, code and words, exits 0 and changes nothing; a song without damage has an empty damaged list
// (specs/4186-mg-4186-damaged-kept-candidate-named). In process through the command line's entry; no provider. Planted:
// the reading stops at the damaged record (the command fails) or the damaged list is left out; this test fails.
#include "mg_test_main.h"
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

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

Out runWs(const std::vector<std::string>& args, const std::string& input = {}) {
    std::ostringstream o, e;
    std::istringstream in(input);
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

Composition song() {
    Composition c;
    c.title = "damaged kept";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int beat = 0; beat < 16; ++beat) t.notes.push_back({c.allocateId(), beat * 480, 400, 64 + beat % 5, 90});
    c.tracks = {t};
    return c;
}

edit::ScopedProposal proposal(ws::WorkspaceService& svc, int semitones, const std::string& branch = "main") {
    auto head = svc.snapshot(branch).value();
    const Composition& base = head.envelope.score;
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= 1920 && n.start < 3840) n.pitch += semitones;
    edit::RegenScope s;
    s.tracks = {base.tracks[0].id};
    s.begin = 1920;
    s.end = 3840;
    return edit::makeScopedProposal(base, head.token.str(), r, s).value();
}

// A song made by the command line with kept candidates 1 and 3 and, when `damage`, a damaged kept record 2.
bool makeSong(const std::string& dir, bool damage, std::vector<std::string>* events) {
    if (runWs({"create", dir, "--title", "Kept"}).code != 0) return false;
    auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, false);
    if (!store.ok()) return false;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return false;
    auto head = svc->snapshot("main").value();
    ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song()).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
    if (!svc->commit(req, ws::Actor::user()).ok()) return false;
    auto fl = orch::CandidateFlow::open(svc.value(), "main");
    if (!fl.ok()) return false;
    edit::CandidateDetails d;
    d.tool = "generator.apply";
    d.seed = 1;
    auto a = fl.value().keep(proposal(svc.value(), 2), d, orch::CandidateSource::Tool);
    if (!a.ok()) return false;
    if (damage && !test4186::plantKept(svc.value(), fl.value().find(a.value())->branch, "kept-damaged-2", "not json")) return false;
    d.seed = 2;
    if (!fl.value().keep(proposal(svc.value(), 4), d, orch::CandidateSource::Tool).ok()) return false;
    if (events) *events = test4186::eventIds(svc.value());
    return true;
}

std::vector<std::string> eventsOf(const std::string& dir) {
    auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, true);
    if (!store.ok()) return {};
    auto svc = ws::WorkspaceService::open(*store.value());
    return svc.ok() ? test4186::eventIds(svc.value()) : std::vector<std::string>{};
}

}  // namespace

class TestMg4186CandidatesCli : public QObject {
    Q_OBJECT
private slots:
    // FR-007 (T012): `--branch B` lists only that branch's kept candidates and damaged entries; main is left as it is.
    void branchScoped() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        QVERIFY(makeSong(dir, false, nullptr));  // main: kept candidates 1 and 2, nothing damaged
        const Out b = runWs({"command", dir, "--request", "-"},
                            R"({"schema":"mg.workspace.command/1","command":"branch.create","params":{"name":"idea","kind":"draft","from":"main"}})");
        QVERIFY2(b.code == 0, (b.out + b.err).c_str());
        {
            auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, false);
            QVERIFY(store.ok());
            auto svc = ws::WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            auto fl = orch::CandidateFlow::open(svc.value(), "idea");
            QVERIFY2(fl.ok(), fl.ok() ? "" : fl.error().message.c_str());
            edit::CandidateDetails det;
            det.tool = "generator.apply";
            det.seed = 7;
            auto a = fl.value().keep(proposal(svc.value(), 5, "idea"), det, orch::CandidateSource::Tool);
            QVERIFY2(a.ok(), a.ok() ? "" : a.error().message.c_str());
            QVERIFY(test4186::plantKept(svc.value(), fl.value().find(a.value())->branch, "kept-damaged-idea", "not json"));
        }
        const std::vector<std::string> before = eventsOf(dir);
        const Out idea = runWs({"candidates", dir, "--branch", "idea", "--json"});
        QVERIFY2(idea.code == 0, (idea.out + idea.err).c_str());
        const Json ji = idea.json();
        QCOMPARE(ji["candidates"].size(), std::size_t(1));
        QCOMPARE(ji["damaged"].size(), std::size_t(1));
        QCOMPARE(ji["damaged"].asArray()[0]["id"].asString(), std::string("kept-damaged-idea"));
        const Out mainList = runWs({"candidates", dir, "--json"});
        QCOMPARE(mainList.code, 0);
        const Json jm = mainList.json();
        QCOMPARE(jm["candidates"].size(), std::size_t(2));
        QCOMPARE(jm["damaged"].size(), std::size_t(0));
        QCOMPARE(eventsOf(dir), before);  // reading wrote nothing
    }

    // FR-008 (T013): a store that cannot be read as a whole fails the command with its code and the exit value of the
    // other read commands (here `info`); nothing is listed.
    void storeUnreadable() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        QVERIFY(makeSong(dir, false, nullptr));
        {
            QFile f(QString::fromStdString(dir + "/" + ws::kDatabaseFileName));
            QVERIFY(f.open(QIODevice::ReadWrite));
            f.write(QByteArray(100, 'x'));  // the database header overwritten: no longer a database
        }
        auto codeOf = [](const Out& o) {
            const std::string all = o.out + o.err;
            const auto at = all.find("error: ");
            if (at == std::string::npos) return std::string();
            const auto end = all.find(':', at + 7);
            return all.substr(at + 7, end == std::string::npos ? std::string::npos : end - at - 7);
        };
        const Out c = runWs({"candidates", dir});
        const Out i = runWs({"info", dir});
        QVERIFY2(c.code != 0 && !codeOf(c).empty(), (c.out + c.err).c_str());
        QCOMPARE(c.code, i.code);
        QCOMPARE(QString::fromStdString(codeOf(c)), QString::fromStdString(codeOf(i)));
        QVERIFY(c.out.find("kept candidate") == std::string::npos);
    }

    void namesDamaged() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        std::vector<std::string> events;
        QVERIFY(makeSong(dir, true, &events));
        const Out text = runWs({"candidates", dir});
        QVERIFY2(text.code == 0, (text.out + text.err).c_str());
        QVERIFY2(text.out.find("kept candidate 1: ") != std::string::npos && text.out.find("kept candidate 3: ") != std::string::npos, text.out.c_str());
        QVERIFY2(text.out.find("damaged: kept candidate 2: candidate.record: the saved record is not a readable candidate") != std::string::npos,
                 text.out.c_str());
        QVERIFY(text.out.find("2 kept candidate(s), 1 cannot be read") != std::string::npos);
        QVERIFY(text.out.find("not json") == std::string::npos);
        const Out js = runWs({"candidates", dir, "--json"});
        QCOMPARE(js.code, 0);
        const Json j = js.json();
        QCOMPARE(j["candidates"].size(), std::size_t(2));
        QCOMPARE(j["candidates"].asArray()[0]["number"].asInt(), std::int64_t(1));
        QCOMPARE(j["candidates"].asArray()[1]["number"].asInt(), std::int64_t(3));
        QCOMPARE(j["damaged"].size(), std::size_t(1));
        QCOMPARE(j["damaged"].asArray()[0]["number"].asInt(), std::int64_t(2));
        QCOMPARE(j["damaged"].asArray()[0]["id"].asString(), std::string("kept-damaged-2"));
        QCOMPARE(j["damaged"].asArray()[0]["code"].asString(), std::string("candidate.record"));
        QCOMPARE(eventsOf(dir), events);  // nothing written
    }

    void noDamage() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        QVERIFY(makeSong(dir, false, nullptr));
        const Out text = runWs({"candidates", dir});
        QCOMPARE(text.code, 0);
        QVERIFY(text.out.find("damaged:") == std::string::npos);
        const Json j = runWs({"candidates", dir, "--json"}).json();
        QCOMPARE(j["candidates"].size(), std::size_t(2));
        QVERIFY(j["damaged"].isArray() && j["damaged"].size() == 0);
    }
};

MG_QTEST_GUILESS_MAIN(mg4186_candidates_cli, TestMg4186CandidatesCli)
#include "test_mg4186_candidates_cli.moc"
