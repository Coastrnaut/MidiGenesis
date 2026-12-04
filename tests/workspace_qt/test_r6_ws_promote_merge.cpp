// MG-654 (R6-025): `midigenesis_ws merge` / `promote` and the `midigenesis_ws_mcp --grant-merge` host flag, driven
// in-process through mg::wscli::run on real workspace directories. Oracle for "the same revisions as the GUI path": every
// fixture is built once and copied byte for byte; the command line runs on copy A and the studio's path
// (StudioDocument::commitMerge / acceptPromotion = ws::stageMerge + ws::commitMerge and ws::stagePromotion +
// ws::commitPromotion on a DocumentBridge of the target branch after ws::requireOrigin) runs on copy B. The stored
// versions must agree on envelope hash, score hash, operation, parent count, second parent and decision kind. Negative
// cases (stale token, locked region, both-changed conflict, wrong hash, a person's version as candidate, already merged,
// unknown source, malformed token, missing flags, workspace in use) must refuse with the contract's diagnostic and exit
// code and leave the workspace database byte-identical. Offline: no provider, no network.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <map>
#include <memory>
#include <set>
#include <optional>
#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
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

Out runCli(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

// Bytes of the database and its write-ahead journal (previews open read-only and must leave both byte-identical).
QByteArray dbHash(const std::string& dir) {
    QCryptographicHash h(QCryptographicHash::Sha256);
    for (const char* name : {"/workspace.sqlite", "/workspace.sqlite-wal"}) {
        QFile f(QString::fromStdString(dir) + name);
        h.addData(QByteArray(name));
        if (f.open(QIODevice::ReadOnly)) h.addData(f.readAll());
    }
    return h.result();
}

// Logical store state: every branch head, the highest version sequence and the event and decision counts. A refused
// apply (which opens the workspace as the writer) must leave it unchanged.
std::string stateOf(const std::string& dir) {
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dir + "/workspace.sqlite", ro);
    if (!store.ok()) return "unreadable";
    auto rd = store.value()->read();
    if (!rd.ok()) return "unreadable";
    std::string out;
    for (const auto& b : rd.value()->branches().value()) out += b.name + "=" + (b.head ? b.head->str() : std::string("-")) + ";";
    out += "seq=" + std::to_string(rd.value()->maxSequence().value());
    out += ";events=" + std::to_string(rd.value()->events(100000).value().size());
    out += ";decisions=" + std::to_string(rd.value()->decisions(100000).value().size());
    return out;
}

// Verse bars 0-3, chorus bars 4-7 (optionally locked); one Lead note per bar; per-bar pitch offsets.
mg::Composition song(int bar1, int bar2, int bar5, bool lockChorus, bool lockTrack = false) {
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
    t.locked = lockTrack;
    for (int bar = 0; bar < 8; ++bar) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 960;
        n.pitch = 60 + bar + (bar == 1 ? bar1 : 0) + (bar == 2 ? bar2 : 0) + (bar == 5 ? bar5 : 0);
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool commitScore(WorkspaceService& svc, const std::string& branch, const mg::Composition& score, ChangeKind kind = ChangeKind::ManualEdit) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(score).value();
    r.kind = kind;
    r.reason = "fixture edit";
    auto c = svc.commit(r, Actor::user());
    if (!c.ok()) qWarning("fixture commit refused: %s %s", c.error().code.c_str(), c.error().message.c_str());
    return c.ok();
}

enum class Fixture { Clean, Conflict, Locked, LockedSection, Candidate };

// main: base song; draft `idea` forked from it; then per fixture:
//  Clean     - idea changes bar 1, main changes bar 2 (a real three-way merge, no conflict)
//  Conflict  - idea and main change bar 1 differently (both_changed)
//  Locked    - main locks the Lead track after the fork, idea changes one of its notes (conflict `locked`)
//  LockedSection - main locks the chorus region after the fork, idea changes bar 5 inside it (ws.merge.locked)
//  Candidate - an assistant candidate (agent:assistant) changing bar 1 on its own draft branch, plus `idea` by the person
bool buildFixture(const std::string& dir, Fixture f, std::string* candidateRev = nullptr, std::string* candidateHash = nullptr,
                  std::string* personRev = nullptr) {
    auto opened = openWorkspaceDirectory(dir, "test-r6-promote-merge");
    if (!opened.ok() || opened->readOnly) return false;
    auto svc = WorkspaceService::create(*opened->store, "R6 merge song");
    if (!svc.ok()) return false;
    if (!commitScore(svc.value(), "main", song(0, 0, 0, false))) return false;
    if (!svc->createBranch("idea", BranchKind::Draft, "main", Actor::user()).ok()) return false;
    switch (f) {
        case Fixture::Clean:
            if (!commitScore(svc.value(), "idea", song(5, 0, 0, false))) return false;
            if (!commitScore(svc.value(), "main", song(0, 3, 0, false))) return false;
            break;
        case Fixture::Conflict:
            if (!commitScore(svc.value(), "idea", song(5, 0, 0, false))) return false;
            if (!commitScore(svc.value(), "main", song(7, 0, 0, false))) return false;
            break;
        case Fixture::Locked:  // the Lead track is locked on main after the fork; idea changes one of its notes
            if (!commitScore(svc.value(), "idea", song(0, 0, 4, false))) return false;
            if (!commitScore(svc.value(), "main", song(0, 0, 0, false, true), ChangeKind::LockChange)) return false;
            break;
        case Fixture::LockedSection:  // the chorus section (a locked region) on main after the fork; idea changes bar 5
            if (!commitScore(svc.value(), "idea", song(0, 0, 4, false))) return false;
            if (!commitScore(svc.value(), "main", song(0, 0, 0, true), ChangeKind::LockChange)) return false;
            break;
        case Fixture::Candidate: {
            if (!commitScore(svc.value(), "idea", song(0, 2, 0, false))) return false;
            auto head = svc->snapshot("main");
            if (!head.ok()) return false;
            auto saved = saveCandidate(svc.value(), head.value(), "assistant/c", envelopeFromScore(song(5, 0, 0, false)).value(), "assistant",
                                       "assistant candidate: bar 2 up");
            if (!saved.ok()) return false;
            if (candidateRev) *candidateRev = saved->revision.str();
            if (candidateHash) *candidateHash = saved->hash;
            auto idea = svc->snapshot("idea");
            if (!idea.ok()) return false;
            if (personRev) *personRev = idea->revision.id.str();
            break;
        }
    }
    return true;  // the store closes, then the lock is released
}

bool copyWorkspace(const QString& from, const QString& to) {
    QDir().mkpath(to);
    for (const QString& name : QDir(from).entryList(QDir::Files)) {
        if (name == "workspace.lock") continue;
        if (!QFile::copy(from + "/" + name, to + "/" + name)) return false;
    }
    return true;
}

struct Facts {
    std::string envelopeHash, scoreHash, operation, decision;
    std::size_t parents = 0;
    std::string secondParent;
    bool operator==(const Facts&) const = default;
};

Facts factsOf(const std::string& dir, const std::string& revision) {
    Facts f;
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dir + "/workspace.sqlite", ro);
    if (!store.ok()) return f;
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return f;
    auto snap = svc->snapshotAt(revision);
    auto meta = svc->revisionMetadata(revision);
    if (!snap.ok() || !meta.ok()) return f;
    f.envelopeHash = snap->revision.envelopeHash;
    f.scoreHash = snap->revision.scoreHash;
    f.operation = meta->operation;
    f.parents = snap->revision.parents.size();
    if (f.parents > 1) f.secondParent = snap->revision.parents[1].str();
    if (auto rd = store.value()->read(); rd.ok())
        if (auto d = rd.value()->decisions(1); d.ok() && !d->empty()) f.decision = std::string(decisionKindName(d->front().kind));
    return f;
}

std::string mainHead(const std::string& dir) {
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dir + "/workspace.sqlite", ro);
    if (!store.ok()) return {};
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return {};
    auto s = svc->snapshot("main");
    return s.ok() ? s->revision.id.str() : std::string();
}

std::string headToken(const std::string& dir, const std::string& branch) {
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dir + "/workspace.sqlite", ro);
    if (!store.ok()) return {};
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return {};
    auto s = svc->snapshot(branch);
    return s.ok() ? s->token.str() : std::string();
}

// The studio path on copy B: what StudioDocument::commitMerge / acceptPromotion do for the active (target) branch.
std::string studioMerge(const std::string& dir, const std::string& from, const std::string& into) {
    auto opened = openWorkspaceDirectory(dir, "test-r6-studio-path");
    if (!opened.ok() || opened->readOnly) return {};
    auto svc = WorkspaceService::open(*opened->store);
    if (!svc.ok()) return {};
    auto bridge = DocumentBridge::attach(svc.value(), into);
    if (!bridge.ok()) return {};
    auto staged = stageMerge(svc.value(), bridge->head().branch.id.str(), from, MergeScope{});
    if (!staged.ok()) return {};
    if (!requireOrigin(bridge->head().branch, staged->target.id, staged->target.name).ok()) return {};
    auto c = commitMerge(bridge.value(), staged.value(), "Merge from " + from);
    return c.ok() ? c->revision.str() : std::string();
}

std::string studioPromote(const std::string& dir, const std::string& rev, const std::string& hash, const std::string& into) {
    auto opened = openWorkspaceDirectory(dir, "test-r6-studio-path");
    if (!opened.ok() || opened->readOnly) return {};
    auto svc = WorkspaceService::open(*opened->store);
    if (!svc.ok()) return {};
    auto bridge = DocumentBridge::attach(svc.value(), into);
    if (!bridge.ok()) return {};
    auto staged = stagePromotion(svc.value(), bridge->head().branch.id.str(), rev, hash);
    if (!staged.ok()) return {};
    if (!requireOrigin(bridge->head().branch, staged->merge.target.id, staged->merge.target.name).ok()) return {};
    auto c = commitPromotion(bridge.value(), staged.value(), "promote candidate");
    return c.ok() ? c->revision.str() : std::string();
}

// One MCP session with the real host: returns the replies by id.
std::map<std::int64_t, mg::Json> mcpSession(const QStringList& args, const std::vector<std::string>& lines, int* exitCode) {
    std::map<std::int64_t, mg::Json> out;
    QProcess p;
    p.start(QStringLiteral(MG_WS_MCP_EXE), args);
    if (!p.waitForStarted(20000)) {
        qWarning("cannot start %s: %s", MG_WS_MCP_EXE, qPrintable(p.errorString()));
        return out;
    }
    for (const auto& l : lines) p.write(QByteArray::fromStdString(l + "\n"));
    p.closeWriteChannel();
    if (!p.waitForFinished(60000)) qWarning("host did not finish: %s", qPrintable(p.errorString()));
    if (exitCode) *exitCode = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
    for (const QByteArray& line : p.readAllStandardOutput().split('\n')) {
        auto j = mg::Json::parse(line.trimmed().toStdString());
        if (j.ok() && j.value().contains("id")) out[j.value()["id"].asInt()] = j.value();
    }
    return out;
}
}  // namespace

class TestR6WsPromoteMerge : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

    std::string fresh(const QString& name, Fixture f, std::string* rev = nullptr, std::string* hash = nullptr, std::string* person = nullptr) {
        const std::string dir = u8(tmp_.path() + "/" + name);
        QDir().mkpath(QString::fromStdString(dir));
        if (!buildFixture(dir, f, rev, hash, person)) return {};
        return dir;
    }

private slots:
    void mergeEqualsStudioPath() {
        const std::string a = fresh("clean-a", Fixture::Clean);
        QVERIFY(!a.empty());
        const std::string b = u8(tmp_.path() + "/clean-b");
        QVERIFY(copyWorkspace(QString::fromStdString(a), QString::fromStdString(b)));
        QCOMPARE(dbHash(a), dbHash(b));

        // Preview: exit 0, no conflict, target token reported, database byte-identical.
        const QByteArray before = dbHash(a);
        auto pv = runCli({"merge", a, "--from", "idea", "--into", "main", "--json"});
        QVERIFY2(pv.code == 0, pv.out.c_str());
        const auto pj = pv.json();
        QCOMPARE(pj["operation"].asString(), std::string("merge"));
        QCOMPARE(pj["applied"].asBool(true), false);
        QVERIFY(pj["conflicts"].asArray().empty());
        QVERIFY(!pj["taken"].asArray().empty());
        const std::string token = pj["target"]["token"].asString();
        QVERIFY(!token.empty());
        QCOMPARE(dbHash(a), before);

        // Apply on A vs the studio path on B.
        auto ap = runCli({"merge", a, "--from", "idea", "--into", "main", "--base", token, "--apply", "--json"});
        QVERIFY2(ap.code == 0, ap.out.c_str());
        const std::string revA = ap.json()["result"]["revision"].asString();
        const std::string revB = studioMerge(b, "idea", "main");
        QVERIFY(!revA.empty() && !revB.empty());
        const Facts fa = factsOf(a, revA), fb = factsOf(b, revB);
        QVERIFY(!fa.envelopeHash.empty());
        QCOMPARE(fa.envelopeHash, fb.envelopeHash);
        QCOMPARE(fa.scoreHash, fb.scoreHash);
        QCOMPARE(fa.operation, std::string("merge"));
        QCOMPARE(fa.operation, fb.operation);
        QCOMPARE(fa.parents, std::size_t{2});
        QCOMPARE(fa.parents, fb.parents);
        QCOMPARE(fa.secondParent, pj["incoming_revision"].asString());
        QCOMPARE(fa.secondParent, fb.secondParent);
        QCOMPARE(fa.decision, std::string("merge"));
        QCOMPARE(fa.decision, fb.decision);
        QCOMPARE(ap.json()["result"]["envelope_hash"].asString(), fa.envelopeHash);

        // Merging the same source again: already contained, refused, nothing written.
        const QByteArray after = dbHash(a);
        auto again = runCli({"merge", a, "--from", "idea", "--into", "main", "--json"});
        QCOMPARE(again.code, 7);
        QCOMPARE(again.json()["error"]["code"].asString(), std::string("ws.merge.nothing"));
        QCOMPARE(dbHash(a), after);
    }

    void staleTokenRefused() {
        const std::string a = fresh("stale", Fixture::Clean);
        QVERIFY(!a.empty());
        auto pv = runCli({"merge", a, "--from", "idea", "--into", "main", "--json"});
        QCOMPARE(pv.code, 0);
        const std::string token = pv.json()["target"]["token"].asString();
        {  // main moves after the preview (another edit by the person)
            auto opened = openWorkspaceDirectory(a, "test-r6-edit");
            QVERIFY(opened.ok() && !opened->readOnly);
            auto svc = WorkspaceService::open(*opened->store);
            QVERIFY(svc.ok());
            QVERIFY(commitScore(svc.value(), "main", song(0, 9, 0, false)));
        }
        const std::string head = mainHead(a);
        const std::string before = stateOf(a);
        auto ap = runCli({"merge", a, "--from", "idea", "--into", "main", "--base", token, "--apply", "--json"});
        QCOMPARE(ap.code, 7);
        QCOMPARE(ap.json()["error"]["code"].asString(), std::string("ws.service.stale"));
        QCOMPARE(mainHead(a), head);
        QCOMPARE(stateOf(a), before);
    }

    void lockedRegionRefused() {
        const std::string a = fresh("locked", Fixture::Locked);
        QVERIFY(!a.empty());
        auto pv = runCli({"merge", a, "--from", "idea", "--into", "main", "--json"});
        QVERIFY2(pv.code == 0, pv.out.c_str());
        bool locked = false;
        const mg::Json pvj = pv.json();
        for (const auto& c : pvj["conflicts"].asArray()) locked = locked || c["reason"].asString() == "locked";
        QVERIFY2(locked, pv.out.c_str());
        const std::string head = mainHead(a);
        const std::string before = stateOf(a);
        auto ap = runCli({"merge", a, "--from", "idea", "--into", "main", "--base", pv.json()["target"]["token"].asString(), "--apply", "--json"});
        QCOMPARE(ap.code, 7);
        QCOMPARE(ap.json()["error"]["code"].asString(), std::string("ws.merge.conflicts"));
        QCOMPARE(mainHead(a), head);
        QCOMPARE(stateOf(a), before);
    }

    void lockedSectionRefused() {
        const std::string a = fresh("locked-section", Fixture::LockedSection);
        QVERIFY(!a.empty());
        const std::string before = stateOf(a);
        const QByteArray bytes = dbHash(a);
        // MG-655: notes sounding in the locked section are `locked` conflicts in the preview (which writes nothing);
        // the apply is refused while they remain
        auto pv = runCli({"merge", a, "--from", "idea", "--into", "main", "--json"});
        QCOMPARE(pv.code, 0);
        bool locked = false;
        const auto pvj = pv.json();
        for (const auto& c : pvj["conflicts"].asArray()) locked = locked || c["reason"].asString() == "locked";
        QVERIFY(locked);
        QCOMPARE(dbHash(a), bytes);
        auto ap = runCli({"merge", a, "--from", "idea", "--into", "main", "--base", headToken(a, "main"), "--apply", "--json"});
        QCOMPARE(ap.code, 7);
        QCOMPARE(ap.json()["error"]["code"].asString(), std::string("ws.merge.conflicts"));
        QCOMPARE(stateOf(a), before);
    }

    void bothChangedConflictRefused() {
        const std::string a = fresh("conflict", Fixture::Conflict);
        QVERIFY(!a.empty());
        auto pv = runCli({"merge", a, "--from", "idea", "--into", "main", "--json"});
        QCOMPARE(pv.code, 0);
        const std::string before = stateOf(a);
        auto ap = runCli({"merge", a, "--from", "idea", "--into", "main", "--base", pv.json()["target"]["token"].asString(), "--apply", "--json"});
        QCOMPARE(ap.code, 7);
        const auto j = ap.json();
        QCOMPARE(j["error"]["code"].asString(), std::string("ws.merge.conflicts"));
        bool both = false;
        for (const auto& c : j["conflicts"].asArray()) both = both || (c["reason"].asString() == "both_changed" && c["kind"].asString() == "note");
        QVERIFY2(both, ap.out.c_str());
        QCOMPARE(stateOf(a), before);
    }

    void usageAndUnknownRefused() {
        const std::string a = fresh("usage", Fixture::Clean);
        QVERIFY(!a.empty());
        const std::string before = stateOf(a);
        QCOMPARE(runCli({"merge", a, "--from", "idea"}).code, 2);                                 // no --into
        QCOMPARE(runCli({"merge", a, "--from", "idea", "--into", "main", "--apply"}).code, 2);    // --apply without --base
        QCOMPARE(runCli({"merge", a, "--from", "idea", "--into", "main", "--base", "nonsense", "--apply"}).code, 2);  // malformed
        auto unknown = runCli({"merge", a, "--from", "nosuch", "--into", "main", "--json"});
        QCOMPARE(unknown.code, 2);
        QCOMPARE(unknown.json()["error"]["code"].asString(), std::string("ws.merge.unknown"));
        QCOMPARE(runCli({"promote", a, "--candidate", "x", "--into", "main"}).code, 2);         // no --hash
        QCOMPARE(runCli({"merge", a, "--from", "idea", "--into", "main", "--bogus", "1"}).code, 2);
        QCOMPARE(stateOf(a), before);

        // Workspace held by another session: apply refused (in use), nothing written.
        auto pv = runCli({"merge", a, "--from", "idea", "--into", "main", "--json"});
        QCOMPARE(pv.code, 0);
        auto held = ProjectLock::tryAcquire(a, "test-r6-holder");
        QVERIFY(held.ok() && held->lock);
        auto ap = runCli({"merge", a, "--from", "idea", "--into", "main", "--base", pv.json()["target"]["token"].asString(), "--apply", "--json"});
        QCOMPARE(ap.code, 7);
        QCOMPARE(ap.json()["error"]["code"].asString(), std::string("ws.cli.in_use"));
        held->lock.reset();
        QCOMPARE(stateOf(a), before);
    }

    void promoteEqualsStudioPath() {
        std::string rev, hash, person;
        const std::string a = fresh("cand-a", Fixture::Candidate, &rev, &hash, &person);
        QVERIFY(!a.empty() && !rev.empty() && !hash.empty());
        const std::string b = u8(tmp_.path() + "/cand-b");
        QVERIFY(copyWorkspace(QString::fromStdString(a), QString::fromStdString(b)));

        const std::string before = stateOf(a);
        const QByteArray bytes = dbHash(a);
        auto pv = runCli({"promote", a, "--candidate", rev, "--hash", hash, "--into", "main", "--json"});
        QVERIFY2(pv.code == 0, pv.out.c_str());
        const auto pj = pv.json();
        QCOMPARE(pj["operation"].asString(), std::string("promote"));
        QCOMPARE(pj["candidate"]["revision"].asString(), rev);
        QCOMPARE(stateOf(a), before);
        QCOMPARE(dbHash(a), bytes);
        const std::string token = pj["target"]["token"].asString();

        // Wrong hash and a person's version are refused with nothing written.
        std::string wrong = hash;
        wrong[0] = wrong[0] == '0' ? '1' : '0';
        auto wh = runCli({"promote", a, "--candidate", rev, "--hash", wrong, "--into", "main", "--base", token, "--apply", "--json"});
        QCOMPARE(wh.code, 7);
        QCOMPARE(wh.json()["error"]["code"].asString(), std::string("ws.promote.hash"));
        auto personHash = factsOf(a, person).envelopeHash;
        auto pc = runCli({"promote", a, "--candidate", person, "--hash", personHash, "--into", "main", "--base", token, "--apply", "--json"});
        QCOMPARE(pc.code, 7);
        QCOMPARE(pc.json()["error"]["code"].asString(), std::string("ws.promote.candidate"));
        // Stale token (a well-formed token of another version) is refused.
        const std::string otherToken = headToken(a, "idea");
        QVERIFY(!otherToken.empty() && otherToken != token);
        auto st = runCli({"promote", a, "--candidate", rev, "--hash", hash, "--into", "main", "--base", otherToken, "--apply", "--json"});
        QCOMPARE(st.code, 7);
        QCOMPARE(st.json()["error"]["code"].asString(), std::string("ws.service.stale"));
        QCOMPARE(stateOf(a), before);

        auto ap = runCli({"promote", a, "--candidate", rev, "--hash", hash, "--into", "main", "--base", token, "--apply", "--json"});
        QVERIFY2(ap.code == 0, ap.out.c_str());
        const std::string revA = ap.json()["result"]["revision"].asString();
        const std::string revB = studioPromote(b, rev, hash, "main");
        QVERIFY(!revA.empty() && !revB.empty());
        const Facts fa = factsOf(a, revA), fb = factsOf(b, revB);
        QVERIFY(!fa.envelopeHash.empty());
        QVERIFY(fa == fb);
        QCOMPARE(fa.operation, std::string("merge"));
        QCOMPARE(fa.parents, std::size_t{2});
        QCOMPARE(fa.secondParent, rev);
        QCOMPARE(fa.decision, std::string("promote"));
    }

    void mcpHostGrantFlag() {
        const std::string a = fresh("host", Fixture::Clean);
        QVERIFY(!a.empty());
        const std::string init = R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"t","version":"1"}}})";
        const std::string inited = R"({"jsonrpc":"2.0","method":"notifications/initialized"})";
        const std::string list = R"({"jsonrpc":"2.0","id":2,"method":"tools/list"})";
        const std::string preview = R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"song.merge","arguments":{"from":"idea","into":"main"}}})";
        auto names = [](const mg::Json& r) {
            std::set<std::string> n;
            for (const auto& t : r["result"]["tools"].asArray()) n.insert(t["name"].asString());
            return n;
        };
        int code = -1;
        auto plain = mcpSession({"--workspace", QString::fromStdString(a)}, {init, inited, list, preview}, &code);
        QCOMPARE(code, 0);
        QVERIFY(plain.count(2));
        QVERIFY(names(plain[2]).count("song.info"));
        QVERIFY(!names(plain[2]).count("song.merge") && !names(plain[2]).count("song.promote"));
        QVERIFY(plain[3].contains("error") || plain[3]["result"]["isError"].asBool(false));

        auto granted = mcpSession({"--workspace", QString::fromStdString(a), "--grant-merge", "main"}, {init, inited, list, preview}, &code);
        QCOMPARE(code, 0);
        QVERIFY(names(granted[2]).count("song.merge") && names(granted[2]).count("song.promote"));
        QVERIFY2(!granted[3]["result"]["isError"].asBool(true), granted[3].dump().c_str());

        auto bad = mcpSession({"--workspace", QString::fromStdString(a), "--grant-merge", "bad branch!"}, {init}, &code);
        QCOMPARE(code, 2);
    }
};

MG_QTEST_GUILESS_MAIN(r6_ws_promote_merge, TestR6WsPromoteMerge)
#include "test_r6_ws_promote_merge.moc"
