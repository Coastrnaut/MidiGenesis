// MG-690 (R6-068) cli.r6_studio_branch: `midigenesis_ws studio branch|revision|history ...` on real (SQLite) project
// directories. Each fixture is built once and copied byte for byte: the studio family runs on copy A (in process through
// mg::wscli::run, the code of midigenesis_ws), the plan item 025 command `midigenesis_ws merge|promote --apply` on copy B and
// the studio's own path (stageMerge + commitMerge / stagePromotion + commitPromotion / restoreVersion on a DocumentBridge
// of the target after requireOrigin) on copy C. The stored versions must agree on envelope hash, score hash, operation,
// parent count, second parent, decision and restore target. Refusals (promotion without --promote, conflicts, stale base)
// leave the store state unchanged; dry runs and read commands leave the database bytes unchanged. The stale-base exit
// code is also checked through the real midigenesis_ws executable. A transcript (command, exit code, error code) is
// written to MG_R6_STUDIO_BRANCH_TRANSCRIPT for the evidence. Offline: no provider, no network.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <cstdlib>
#include <fstream>
#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/workbench_bridge.h"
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

// One midigenesis_ws call in process; the transcript records the command (project paths shortened) and its outcome.
Out ws(std::vector<std::string> args, const std::string& label) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    const mg::Json j = r.json();
    std::string err = j["error"]["code"].asString();
    transcript() << label << " | exit " << r.code << (err.empty() ? "" : " | " + err) << "\n";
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

mg::Composition song(int bar1, int bar2, int bar5) {
    mg::Composition c;
    for (int i = 0; i < 2; ++i) {
        mg::Section s;
        s.label = i == 0 ? "verse" : "chorus";
        s.type = s.label;
        s.startBar = i * 4;
        s.bars = 4;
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
        n.pitch = 60 + bar + (bar == 1 ? bar1 : 0) + (bar == 2 ? bar2 : 0) + (bar == 5 ? bar5 : 0);
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool commitScore(WorkspaceService& svc, const std::string& branch, const mg::Composition& score) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(score).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "fixture edit";
    return svc.commit(r, Actor::user()).ok();
}

enum class Fixture { Clean, Conflict, Candidate };

// main: base song; draft `idea` forked from it. Clean: idea bar 1, main bar 2. Conflict: both bar 1 differently.
// Candidate: idea bar 2 by the person, plus an assistant candidate (bar 1) on its own draft branch.
bool buildFixture(const std::string& dir, Fixture f, std::string* candRev = nullptr, std::string* candHash = nullptr) {
    auto opened = openWorkspaceDirectory(dir, "test-r6-studio-branch");
    if (!opened.ok() || opened->readOnly) return false;
    auto svc = WorkspaceService::create(*opened->store, "R6 studio branch song");
    if (!svc.ok()) return false;
    if (!commitScore(svc.value(), "main", song(0, 0, 0))) return false;
    if (!svc->createBranch("idea", BranchKind::Draft, "main", Actor::user()).ok()) return false;
    switch (f) {
        case Fixture::Clean: return commitScore(svc.value(), "idea", song(5, 0, 0)) && commitScore(svc.value(), "main", song(0, 3, 0));
        case Fixture::Conflict: return commitScore(svc.value(), "idea", song(5, 0, 0)) && commitScore(svc.value(), "main", song(7, 0, 0));
        case Fixture::Candidate: {
            if (!commitScore(svc.value(), "idea", song(0, 2, 0))) return false;
            auto head = svc->snapshot("main");
            if (!head.ok()) return false;
            auto saved = saveCandidate(svc.value(), head.value(), "assistant/c", envelopeFromScore(song(5, 0, 0)).value(), "assistant",
                                       "assistant candidate: bar 2 up");
            if (!saved.ok()) return false;
            if (candRev) *candRev = saved->revision.str();
            if (candHash) *candHash = saved->hash;
            return true;
        }
    }
    return false;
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
    std::string envelopeHash, scoreHash, operation, decision, secondParent, restoreTarget;
    std::size_t parents = 0;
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
    if (meta->target) f.restoreTarget = meta->target->str();
    if (auto rd = store.value()->read(); rd.ok())
        if (auto d = rd.value()->decisions(1); d.ok() && !d->empty()) f.decision = std::string(decisionKindName(d->front().kind));
    return f;
}

QString factsText(const Facts& f) {
    return QString::fromStdString(f.envelopeHash.substr(0, 12) + "/" + f.scoreHash.substr(0, 12) + "/" + f.operation + "/" +
                                  std::to_string(f.parents) + "/" + f.secondParent + "/" + f.decision + "/" + f.restoreTarget);
}

std::string headOf(const std::string& dir, const std::string& branch, bool token = false, std::size_t back = 0) {
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dir + "/workspace.sqlite", ro);
    if (!store.ok()) return {};
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return {};
    auto h = svc->history(branch, back + 1);
    if (!h.ok() || h->size() <= back) return {};
    return token ? h.value()[back].token.str() : h.value()[back].record.id.str();
}

// The studio's own paths on copy C.
template <typename F>
std::string onStudio(const std::string& dir, F f) {
    auto opened = openWorkspaceDirectory(dir, "test-r6-studio-path");
    if (!opened.ok() || opened->readOnly) return {};
    auto svc = WorkspaceService::open(*opened->store);
    if (!svc.ok()) return {};
    return f(svc.value());
}

std::string studioMerge(const std::string& dir, const std::string& from, const std::string& into) {
    return onStudio(dir, [&](WorkspaceService& svc) -> std::string {
        auto bridge = DocumentBridge::attach(svc, into);
        if (!bridge.ok()) return {};
        auto staged = stageMerge(svc, bridge->head().branch.id.str(), from, MergeScope{});
        if (!staged.ok() || !requireOrigin(bridge->head().branch, staged->target.id, staged->target.name).ok()) return {};
        auto c = commitMerge(bridge.value(), staged.value(), "Merge from " + from);
        return c.ok() ? c->revision.str() : std::string();
    });
}

std::string studioPromote(const std::string& dir, const std::string& rev, const std::string& hash, const std::string& into) {
    return onStudio(dir, [&](WorkspaceService& svc) -> std::string {
        auto bridge = DocumentBridge::attach(svc, into);
        if (!bridge.ok()) return {};
        auto staged = stagePromotion(svc, bridge->head().branch.id.str(), rev, hash);
        if (!staged.ok() || !requireOrigin(bridge->head().branch, staged->merge.target.id, staged->merge.target.name).ok()) return {};
        auto c = commitPromotion(bridge.value(), staged.value(), "promote candidate");
        return c.ok() ? c->revision.str() : std::string();
    });
}

std::string studioRestore(const std::string& dir, const std::string& branch, const std::string& target) {
    return onStudio(dir, [&](WorkspaceService& svc) -> std::string {
        auto bridge = DocumentBridge::attach(svc, branch);
        if (!bridge.ok()) return {};
        auto c = restoreVersion(bridge.value(), target, "restore " + target);
        return c.ok() ? c->revision.str() : std::string();
    });
}
}  // namespace

class TestR6StudioBranch : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;

    // Builds the fixture in <name>-a and copies it to <name>-b and <name>-c.
    bool fixture(const QString& name, Fixture f, std::string* rev = nullptr, std::string* hash = nullptr) {
        const QString a = tmp_.path() + "/" + name + "-a";
        QDir().mkpath(a);
        if (!buildFixture(u8(a), f, rev, hash)) return false;
        return copyWorkspace(a, tmp_.path() + "/" + name + "-b") && copyWorkspace(a, tmp_.path() + "/" + name + "-c");
    }
    std::string dir(const QString& name, const char* copy) { return u8(tmp_.path() + "/" + name + "-" + copy); }

private slots:
    void mergeEqualsWsAndStudio() {
        QVERIFY(fixture("merge", Fixture::Clean));
        const std::string a = dir("merge", "a"), b = dir("merge", "b"), c = dir("merge", "c");
        QCOMPARE(dbHash(a), dbHash(b));
        // Dry run: exit 0, database bytes unchanged.
        const QByteArray before = dbHash(a);
        auto dry = ws({"studio", "branch", "merge", "--branch", "main", "--from", "idea", "--dry-run", "--project", a, "--json"},
                      "studio branch merge --branch main --from idea --dry-run");
        QVERIFY2(dry.code == 0 && dry.json()["result"]["applied"].asBool(), dry.out.c_str());
        QCOMPARE(dbHash(a), before);
        // A: studio family, B: midigenesis_ws merge --apply, C: the studio path.
        auto ra = ws({"studio", "branch", "merge", "--branch", "main", "--from", "idea", "--base-revision", headOf(a, "main"), "--project", a, "--json"},
                     "studio branch merge --branch main --from idea --base-revision <head>");
        QVERIFY2(ra.code == 0, ra.out.c_str());
        auto rb = ws({"merge", b, "--from", "idea", "--into", "main", "--base", headOf(b, "main", true), "--apply", "--json"},
                     "merge B --from idea --into main --base <token> --apply");
        QVERIFY2(rb.code == 0, rb.out.c_str());
        const std::string revC = studioMerge(c, "idea", "main");
        const Facts fa = factsOf(a, ra.json()["result"]["result"]["revision"].asString());
        const Facts fb = factsOf(b, rb.json()["result"]["revision"].asString());
        const Facts fc = factsOf(c, revC);
        QVERIFY(!fa.envelopeHash.empty());
        QVERIFY2(fa == fb, qPrintable(factsText(fa) + " vs " + factsText(fb)));
        QVERIFY2(fa == fc, qPrintable(factsText(fa) + " vs " + factsText(fc)));
        QCOMPARE(fa.operation, std::string("merge"));
        QCOMPARE(fa.parents, std::size_t(2));
    }

    void promoteEqualsWsAndStudio() {
        std::string rev, hash;
        QVERIFY(fixture("promote", Fixture::Candidate, &rev, &hash));
        const std::string a = dir("promote", "a"), b = dir("promote", "b"), c = dir("promote", "c");
        // Without --promote nothing is promoted and nothing is written.
        const std::string before = stateOf(a);
        auto noFlag = ws({"studio", "branch", "promote", "--branch", "main", "--candidate", rev, "--hash", hash, "--base-revision", headOf(a, "main"),
                          "--project", a, "--json"},
                         "studio branch promote --branch main --candidate <rev> --hash <hash> --base-revision <head> (no --promote)");
        QCOMPARE(noFlag.code, 2);
        QCOMPARE(noFlag.json()["error"]["code"].asString(), std::string("studio.usage.promote"));
        QCOMPARE(stateOf(a), before);
        auto ra = ws({"studio", "branch", "promote", "--branch", "main", "--promote", "--candidate", rev, "--hash", hash, "--base-revision",
                      headOf(a, "main"), "--project", a, "--json"},
                     "studio branch promote --branch main --promote --candidate <rev> --hash <hash> --base-revision <head>");
        QVERIFY2(ra.code == 0, ra.out.c_str());
        auto rb = ws({"promote", b, "--candidate", rev, "--hash", hash, "--into", "main", "--base", headOf(b, "main", true), "--apply", "--json"},
                     "promote B --candidate <rev> --hash <hash> --into main --base <token> --apply");
        QVERIFY2(rb.code == 0, rb.out.c_str());
        const std::string revC = studioPromote(c, rev, hash, "main");
        const Facts fa = factsOf(a, ra.json()["result"]["result"]["revision"].asString());
        const Facts fb = factsOf(b, rb.json()["result"]["revision"].asString());
        const Facts fc = factsOf(c, revC);
        QVERIFY(!fa.envelopeHash.empty());
        QVERIFY2(fa == fb, qPrintable(factsText(fa) + " vs " + factsText(fb)));
        QVERIFY2(fa == fc, qPrintable(factsText(fa) + " vs " + factsText(fc)));
        QCOMPARE(fa.decision, std::string("promote"));
        QCOMPARE(fa.secondParent, rev);
    }

    void conflictsCommitNothing() {
        QVERIFY(fixture("conflict", Fixture::Conflict));
        const std::string a = dir("conflict", "a");
        const std::string before = stateOf(a);
        auto r = ws({"studio", "branch", "merge", "--branch", "main", "--from", "idea", "--base-revision", headOf(a, "main"), "--project", a, "--json"},
                    "studio branch merge --branch main --from idea --base-revision <head> (conflict)");
        QCOMPARE(r.code, 7);
        const auto j = r.json();
        QCOMPARE(j["error"]["code"].asString(), std::string("ws.merge.conflicts"));
        QVERIFY(j["result"]["conflicts"].size() > 0);
        QCOMPARE(j["result"]["conflicts"].asArray()[0]["reason"].asString(), std::string("both_changed"));
        QCOMPARE(stateOf(a), before);
        // The dry run gives the same refusal and leaves the bytes unchanged.
        const QByteArray bytes = dbHash(a);
        auto d = ws({"studio", "branch", "merge", "--branch", "main", "--from", "idea", "--dry-run", "--project", a, "--json"},
                    "studio branch merge --branch main --from idea --dry-run (conflict)");
        QCOMPARE(d.code, 7);
        QCOMPARE(dbHash(a), bytes);
    }

    // MG-3564: the window's conflict answers through both command lines store the same song.
    void answeredMergeEqualsWsAndStudio() {
        QVERIFY(fixture("answered", Fixture::Conflict));
        const std::string a = dir("answered", "a"), b = dir("answered", "b");
        auto d = ws({"studio", "branch", "merge", "--branch", "main", "--from", "idea", "--dry-run", "--project", a, "--json"},
                    "studio branch merge --branch main --from idea --dry-run (answered)");
        const auto cf = d.json()["result"]["conflicts"];
        QVERIFY(cf.size() == 1);
        const std::string answers = cf.asArray()[0]["kind"].asString() + ":" + cf.asArray()[0]["identity"].asString() + "=take_incoming";
        auto ra = ws({"studio", "branch", "merge", "--branch", "main", "--from", "idea", "--answers", answers, "--base-revision", headOf(a, "main"),
                      "--project", a, "--json"},
                     "studio branch merge --branch main --from idea --answers <key>=take_incoming --base-revision <head>");
        QVERIFY2(ra.code == 0, ra.out.c_str());
        auto rb = ws({"merge", b, "--from", "idea", "--into", "main", "--answers", answers, "--base", headOf(b, "main", true), "--apply", "--json"},
                     "merge B --from idea --into main --answers <key>=take_incoming --base <token> --apply");
        QVERIFY2(rb.code == 0, rb.out.c_str());
        const Facts fa = factsOf(a, ra.json()["result"]["result"]["revision"].asString());
        const Facts fb = factsOf(b, rb.json()["result"]["revision"].asString());
        QVERIFY(!fa.scoreHash.empty());
        QVERIFY2(fa == fb, qPrintable(factsText(fa) + " vs " + factsText(fb)));
    }

    void staleBaseThroughTheExecutable() {
        QVERIFY(fixture("stale", Fixture::Clean));
        const std::string a = dir("stale", "a");
        const std::string older = headOf(a, "main", false, 1);
        QVERIFY(!older.empty());
        const std::string before = stateOf(a);
        QProcess p;
        p.start(QStringLiteral(MG_WS_EXE), {"studio", "branch", "merge", "--branch", "main", "--from", "idea", "--base-revision",
                                            QString::fromStdString(older), "--project", QString::fromStdString(a), "--json"});
        QVERIFY(p.waitForStarted(20000));
        QVERIFY(p.waitForFinished(120000));
        const auto j = mg::Json::parse(p.readAllStandardOutput().toStdString());
        transcript() << "midigenesis_ws studio branch merge --branch main --from idea --base-revision <older> | exit " << p.exitCode()
                     << " | " << (j.ok() ? j.value()["error"]["code"].asString() : std::string("unparsed")) << "\n";
        QCOMPARE(p.exitCode(), 7);
        QVERIFY(j.ok());
        QCOMPARE(j.value()["error"]["code"].asString(), std::string("ws.service.stale"));
        QCOMPARE(stateOf(a), before);
    }

    void restoreEqualsStudioAndKeepsHistory() {
        QVERIFY(fixture("restore", Fixture::Clean));
        const std::string a = dir("restore", "a"), c = dir("restore", "c");
        const std::string target = headOf(a, "main", false, 1);
        auto hist = ws({"studio", "history", "list", "--project", a, "--json"}, "studio history list");
        QCOMPARE(hist.code, 0);
        const std::size_t n = hist.json()["result"]["revisions"].size();
        auto ra = ws({"studio", "revision", "restore", "--target", target, "--base-revision", headOf(a, "main"), "--project", a, "--json"},
                     "studio revision restore --target <older> --base-revision <head>");
        QVERIFY2(ra.code == 0, ra.out.c_str());
        const std::string revC = studioRestore(c, "main", target);
        const Facts fa = factsOf(a, ra.json()["result"]["revision"].asString()), fc = factsOf(c, revC);
        QVERIFY(!fa.envelopeHash.empty());
        QVERIFY2(fa == fc, qPrintable(factsText(fa) + " vs " + factsText(fc)));
        QCOMPARE(fa.operation, std::string("restore"));
        QCOMPARE(fa.restoreTarget, target);
        auto after = ws({"studio", "history", "list", "--project", a, "--json"}, "studio history list (after restore)");
        QCOMPARE(after.json()["result"]["revisions"].size(), n + 1);
        for (std::size_t i = 0; i < n; ++i)
            QCOMPARE(after.json()["result"]["revisions"].asArray()[i + 1]["id"].asString(),
                     hist.json()["result"]["revisions"].asArray()[i]["id"].asString());
        // Read commands leave the bytes unchanged.
        const QByteArray bytes = dbHash(a);
        for (const auto& words : std::vector<std::vector<std::string>>{
                 {"branch", "list"}, {"revision", "show"}, {"history", "search", "--author", "user"}, {"branch", "switch", "--branch", "idea"}}) {
            std::vector<std::string> args = {"studio"};
            args.insert(args.end(), words.begin(), words.end());
            args.insert(args.end(), {"--project", a, "--json"});
            std::string label = "studio";
            for (const auto& w : words) label += " " + w;
            auto r = ws(args, label);
            QVERIFY2(r.code == 0, r.out.c_str());
        }
        QCOMPARE(dbHash(a), bytes);
    }

    void cleanupTestCase() {
        const char* path = std::getenv("MG_R6_STUDIO_BRANCH_TRANSCRIPT");
        if (path && *path) {
            std::ofstream f(path, std::ios::binary);
            f << "# cli.r6_studio_branch transcript (MG-690): command | exit code | error code\n" << transcript().str();
        }
    }
};

MG_QTEST_GUILESS_MAIN(r6_studio_branch, TestR6StudioBranch)
#include "test_r6_studio_branch.moc"
