// MG-690 (R6-068) core.r6_studio_branch: Qt-free checks of the studio branch, revision and history commands on in-memory
// song workspaces (MemoryWorkspaceStore; every preset including core-only). A test host maps a project name to a fixture;
// each fixture is built deterministically (fixed clock, seeded ids), so a second build is an identical copy: the studio
// family runs on copy A, the studio's own path (stageMerge + commitMerge / stagePromotion + commitPromotion on a
// DocumentBridge of the target after requireOrigin, restoreVersion) on copy B, and the stored versions must agree on
// envelope hash, score hash, operation, parent count, second parent and decision. Negative cases (promotion without
// --promote or --branch, no base revision, stale base, conflicts, locked material and region, wrong hash, a person's
// version as candidate, nothing to restore, unknown targets, bad filters) must refuse with the contract's code and exit
// and leave every branch head, the version count and the event and decision counts unchanged. A dry run runs on a fresh
// copy and leaves the project unchanged. Offline: no provider, no network. Prints "r6_studio_branch_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/history_search.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/version_diff.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            ++g_failures;                                                                          \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__);      \
        }                                                                                          \
    } while (0)

// ---------------- fixtures ----------------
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

enum class Fixture { Clean, Conflict, Locked, LockedSection, DraftLocked, Candidate, CandidateTwoBars, CandidateWorkedOn };

struct Fx {
    std::shared_ptr<MemoryWorkspaceStore> store;
    std::string candidate, candidateHash, candidateBranch, person;
};

struct Seeded {
    std::int64_t ms = 1767225600000;  // 2026-01-01T00:00:00Z
    std::uint64_t state = 0x1234567;
};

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
    if (!c.ok()) std::printf("fixture commit refused: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
    return c.ok();
}

// main: base song; draft `idea` forked from it; then per fixture (as the MG-654 fixtures):
//  Clean - idea bar 1, main bar 2; Conflict - both bar 1 differently; Locked - main locks the Lead track, idea changes it;
//  LockedSection - main locks the chorus, idea changes bar 5; Candidate - an assistant candidate on its own draft branch;
//  DraftLocked - idea changes bar 5 and locks the Lead track, main changes bar 2.
Fx build(Fixture f) {
    Fx fx;
    fx.store = std::make_shared<MemoryWorkspaceStore>();
    auto seeded = std::make_shared<Seeded>();
    IdGenerator ids([seeded] { return seeded->ms += 7; },
                    [seeded](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            seeded->state = seeded->state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(seeded->state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [seeded] { return UtcTime{seeded->ms += 11}; };
    auto svc = WorkspaceService::create(*fx.store, "R6 branch song", ids, clock);
    if (!svc.ok()) return {};
    if (!commitScore(svc.value(), "main", song(0, 0, 0, false))) return {};
    if (!svc->createBranch("idea", BranchKind::Draft, "main", Actor::user()).ok()) return {};
    switch (f) {
        case Fixture::Clean:
            if (!commitScore(svc.value(), "idea", song(5, 0, 0, false)) || !commitScore(svc.value(), "main", song(0, 3, 0, false))) return {};
            break;
        case Fixture::Conflict:
            if (!commitScore(svc.value(), "idea", song(5, 0, 0, false)) || !commitScore(svc.value(), "main", song(7, 0, 0, false))) return {};
            break;
        case Fixture::Locked:
            if (!commitScore(svc.value(), "idea", song(0, 0, 4, false)) ||
                !commitScore(svc.value(), "main", song(0, 0, 0, false, true), ChangeKind::LockChange))
                return {};
            break;
        case Fixture::LockedSection:
            if (!commitScore(svc.value(), "idea", song(0, 0, 4, false)) ||
                !commitScore(svc.value(), "main", song(0, 0, 0, true), ChangeKind::LockChange))
                return {};
            break;
        case Fixture::DraftLocked:
            if (!commitScore(svc.value(), "idea", song(0, 0, 4, false)) ||
                !commitScore(svc.value(), "idea", song(0, 0, 4, false, true), ChangeKind::LockChange) ||
                !commitScore(svc.value(), "main", song(0, 3, 0, false)))
                return {};
            break;
        case Fixture::Candidate:
        case Fixture::CandidateWorkedOn:   // the person worked on afterwards: the newest version of a song always stays
        case Fixture::CandidateTwoBars: {  // MG-4263: bars 2 and 6 changed
            if (!commitScore(svc.value(), "idea", song(0, 2, 0, false))) return {};
            auto head = svc->snapshot("main");
            if (!head.ok()) return {};
            auto saved = saveCandidate(svc.value(), head.value(), "assistant/c", envelopeFromScore(song(5, 0, f == Fixture::CandidateTwoBars ? 4 : 0, false)).value(), "assistant",
                                       "assistant candidate: bar 2 up");
            if (!saved.ok()) return {};
            fx.candidate = saved->revision.str();
            fx.candidateHash = saved->hash;
            fx.candidateBranch = saved->branch;
            auto idea = svc->snapshot("idea");
            if (!idea.ok()) return {};
            fx.person = idea->revision.id.str();
            if (f == Fixture::CandidateWorkedOn && !commitScore(svc.value(), "idea", song(0, 3, 0, false))) return {};
            break;
        }
    }
    return fx;
}

// ---------------- host ----------------
std::map<std::string, Fixture> g_kinds;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;
int g_dryOpens = 0;

st::Host testHost() {
    st::Host h;
    h.program = "r6_studio_branch_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto k = g_kinds.find(dir);
        if (k == g_kinds.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        if (dryRun) {  // a copy, never the project itself
            ++g_dryOpens;
            a.store = build(k->second).store;
        } else {
            a.store = g_stores[dir];
        }
        return a;
    };
    return h;
}

Fx project(const std::string& name, Fixture f) {
    Fx fx = build(f);
    g_kinds[name] = f;
    g_stores[name] = fx.store;
    return fx;
}

struct RunOut {
    int code = -1;
    Json env;
    std::string out, err;
};

RunOut studio(std::vector<std::string> words, const std::string& projectName, std::vector<std::string> opts = {}) {
    std::vector<std::string> args = {"studio"};
    for (auto& w : words) args.push_back(w);
    for (auto& o : opts) args.push_back(o);
    args.push_back("--project");
    args.push_back(projectName);
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}

std::string code(const RunOut& r) { return r.env["error"]["code"].asString(); }

std::string why(const RunOut& r) { return " exit " + std::to_string(r.code) + " " + r.out.substr(0, 1600) + " " + r.err.substr(0, 200); }

// Every branch head, the highest sequence and the event and decision counts.
std::string stateOf(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return "unreadable";
    std::string out;
    for (const auto& b : rd.value()->branches().value()) out += b.name + "=" + (b.head ? b.head->str() : std::string("-")) + ";";
    out += "seq=" + std::to_string(rd.value()->maxSequence().value());
    out += ";events=" + std::to_string(rd.value()->events(100000).value().size());
    out += ";decisions=" + std::to_string(rd.value()->decisions(100000).value().size());
    return out;
}
std::string stateOf(const std::string& projectName) { return stateOf(*g_stores[projectName]); }

std::string head(const std::string& projectName, const std::string& branch = "main") {
    auto svc = WorkspaceService::open(*g_stores[projectName]);
    if (!svc.ok()) return {};
    auto s = svc->snapshot(branch);
    return s.ok() ? s->revision.id.str() : std::string();
}

struct Facts {
    std::string envelopeHash, scoreHash, operation, decision, secondParent, restoreTarget;
    std::size_t parents = 0;
    bool operator==(const Facts&) const = default;
};

Facts factsOf(WorkspaceStore& store, const std::string& revision) {
    Facts f;
    auto svc = WorkspaceService::open(store);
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
    if (auto rd = store.read(); rd.ok())
        if (auto d = rd.value()->decisions(1); d.ok() && !d->empty()) f.decision = std::string(decisionKindName(d->front().kind));
    return f;
}

std::string facts(const Facts& f) {
    return f.envelopeHash.substr(0, 12) + "/" + f.scoreHash.substr(0, 12) + "/" + f.operation + "/" + std::to_string(f.parents) + "/" +
           f.secondParent + "/" + f.decision + "/" + f.restoreTarget;
}

// The studio's own paths on a copy (what StudioDocument does for the active target branch).
std::string studioMerge(WorkspaceStore& store, const std::string& from, const std::string& into) {
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return {};
    auto bridge = DocumentBridge::attach(svc.value(), into);
    if (!bridge.ok()) return {};
    auto staged = stageMerge(svc.value(), bridge->head().branch.id.str(), from, MergeScope{});
    if (!staged.ok() || !requireOrigin(bridge->head().branch, staged->target.id, staged->target.name).ok()) return {};
    auto c = commitMerge(bridge.value(), staged.value(), "Merge from " + from);
    return c.ok() ? c->revision.str() : std::string();
}

std::string studioPromote(WorkspaceStore& store, const std::string& rev, const std::string& hash, const std::string& into) {
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return {};
    auto bridge = DocumentBridge::attach(svc.value(), into);
    if (!bridge.ok()) return {};
    auto staged = stagePromotion(svc.value(), bridge->head().branch.id.str(), rev, hash);
    if (!staged.ok() || !requireOrigin(bridge->head().branch, staged->merge.target.id, staged->merge.target.name).ok()) return {};
    auto c = commitPromotion(bridge.value(), staged.value(), "promote candidate");
    return c.ok() ? c->revision.str() : std::string();
}

std::string studioRestore(WorkspaceStore& store, const std::string& branch, const std::string& target) {
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return {};
    auto bridge = DocumentBridge::attach(svc.value(), branch);
    if (!bridge.ok()) return {};
    auto c = restoreVersion(bridge.value(), target, "restore " + target);
    return c.ok() ? c->revision.str() : std::string();
}

// ---------------- US1: merge and promote ----------------
void mergeAndPromote() {
    // Fixtures are deterministic: two builds are identical copies.
    EXPECT(stateOf(*build(Fixture::Clean).store) == stateOf(*build(Fixture::Clean).store), "fixture copies are identical");

    project("clean", Fixture::Clean);
    const std::string before = stateOf("clean");
    // Without --base-revision (and no dry run) nothing is merged.
    auto noBase = studio({"branch", "merge"}, "clean", {"--branch", "main", "--from", "idea"});
    EXPECT(noBase.code == 2 && code(noBase) == "studio.usage.base_revision", "merge without base revision" + why(noBase));
    // Without --branch the target is never defaulted.
    auto noBranch = studio({"branch", "merge"}, "clean", {"--from", "idea", "--base-revision", head("clean")});
    EXPECT(noBranch.code == 2 && code(noBranch) == "studio.usage.branch", "merge without --branch" + why(noBranch));
    // Dry run: exit 0, reports the version it would store, the project is unchanged.
    const int dryBefore = g_dryOpens;
    auto dry = studio({"branch", "merge"}, "clean", {"--branch", "main", "--from", "idea", "--dry-run"});
    EXPECT(dry.code == 0 && dry.env["result"]["applied"].asBool() && dry.env["dry_run"].asBool(), "clean merge dry run" + why(dry));
    EXPECT(g_dryOpens == dryBefore + 1, "dry run opened a copy");
    EXPECT(stateOf("clean") == before, "dry run leaves the project unchanged");
    // Stale base: an older version of main.
    std::string older;
    {
        auto svc = WorkspaceService::open(*g_stores["clean"]);
        auto h = svc->history("main", 5);
        if (h.ok() && h->size() > 1) older = h.value()[1].record.id.str();
    }
    auto stale = studio({"branch", "merge"}, "clean", {"--branch", "main", "--from", "idea", "--base-revision", older});
    EXPECT(stale.code == 7 && code(stale) == "ws.service.stale", "stale base" + why(stale));
    EXPECT(stateOf("clean") == before, "refusals write nothing");
    auto unknown = studio({"branch", "merge"}, "clean", {"--branch", "nowhere", "--from", "idea", "--dry-run"});
    EXPECT(unknown.code == 2 && code(unknown) == "ws.merge.unknown", "unknown target" + why(unknown));
    // The merge vs the studio merge path on an identical copy.
    auto merged = studio({"branch", "merge"}, "clean", {"--branch", "main", "--from", "idea", "--base-revision", head("clean")});
    EXPECT(merged.code == 0 && merged.env["result"]["applied"].asBool(), "clean merge" + why(merged));
    const std::string revA = merged.env["result"]["result"]["revision"].asString();
    EXPECT(merged.env["revision"].asString() == revA, "envelope revision is the new head");
    Fx copy = build(Fixture::Clean);
    const std::string revB = studioMerge(*copy.store, "idea", "main");
    const Facts fa = factsOf(*g_stores["clean"], revA), fb = factsOf(*copy.store, revB);
    EXPECT(!fa.envelopeHash.empty() && fa == fb, "merge equals the studio path: " + facts(fa) + " vs " + facts(fb));
    EXPECT(fa.operation == "merge" && fa.parents == 2 && fa.decision == "merge", "merge facts " + facts(fa));
    auto again = studio({"branch", "merge"}, "clean", {"--branch", "main", "--from", "idea", "--base-revision", head("clean")});
    EXPECT(again.code == 7 && code(again) == "ws.merge.nothing", "already merged" + why(again));

    // Conflicts (both changed): exit 7 with the report as result, nothing committed; the dry run gives the same.
    project("conflict", Fixture::Conflict);
    const std::string cBefore = stateOf("conflict");
    for (bool dryRun : {false, true}) {
        std::vector<std::string> o = {"--branch", "main", "--from", "idea"};
        if (dryRun) o.push_back("--dry-run");
        else {
            o.push_back("--base-revision");
            o.push_back(head("conflict"));
        }
        auto r = studio({"branch", "merge"}, "conflict", o);
        const Json& cf = r.env["result"]["conflicts"];
        bool named = cf.isArray() && cf.size() > 0;
        for (std::size_t i = 0; named && i < cf.size(); ++i)
            named = cf.asArray()[i]["kind"].isString() && cf.asArray()[i]["identity"].isString() && cf.asArray()[i]["reason"].isString();
        EXPECT(r.code == 7 && code(r) == "ws.merge.conflicts" && named && !r.env["ok"].asBool(), "conflict report" + why(r));
        EXPECT(named && cf.asArray()[0]["reason"].asString() == "both_changed", "both_changed reason" + why(r));
        EXPECT(stateOf("conflict") == cBefore, "conflicted merge commits nothing");
    }
    // Locked material on main: conflict `locked`; a change inside a locked region: ws.merge.locked.
    project("locked", Fixture::Locked);
    const std::string lBefore = stateOf("locked");
    auto locked = studio({"branch", "merge"}, "locked", {"--branch", "main", "--from", "idea", "--base-revision", head("locked")});
    bool lockedReason = false;
    for (const auto& c : locked.env["result"]["conflicts"].asArray()) lockedReason = lockedReason || c["reason"].asString() == "locked";
    EXPECT(locked.code == 7 && code(locked) == "ws.merge.conflicts" && lockedReason, "locked conflict" + why(locked));
    EXPECT(stateOf("locked") == lBefore, "locked merge commits nothing");
    project("region", Fixture::LockedSection);
    const std::string rBefore = stateOf("region");
    auto region = studio({"branch", "merge"}, "region", {"--branch", "main", "--from", "idea", "--base-revision", head("region")});
    bool regionLocked = code(region) == "ws.merge.locked";  // only the merged result touches the region
    for (const auto& c : region.env["result"]["conflicts"].asArray())
        regionLocked = regionLocked || (code(region) == "ws.merge.conflicts" && c["reason"].asString() == "locked");
    EXPECT(region.code == 7 && regionLocked, "locked region" + why(region));
    EXPECT(stateOf("region") == rBefore, "locked region commits nothing");
    // MG-4155 FR-004: a lock the draft set is named as left out by the dry run and the merge, the rest comes, the track stays
    // unlocked, and the stored version is the studio's.
    project("draft-lock", Fixture::DraftLocked);
    const std::string lockPart = "lock:track:" + std::to_string(song(0, 0, 0, false).tracks[0].id);
    std::string mergedLock;
    for (bool dryRun : {true, false}) {
        std::vector<std::string> o = {"--branch", "main", "--from", "idea"};
        if (dryRun) o.push_back("--dry-run");
        else {
            o.push_back("--base-revision");
            o.push_back(head("draft-lock"));
        }
        auto r = studio({"branch", "merge"}, "draft-lock", o);
        const auto& left = r.env["result"]["left_out"].asArray();
        EXPECT(r.code == 0 && r.env["result"]["applied"].asBool(), "a draft with a lock merges" + why(r));
        EXPECT(left.size() == 1 && left[0]["part"].asString() == lockPart && left[0]["reason"].asString() == "lock_not_merged",
               "the draft's lock is named as left out" + why(r));
        mergedLock = r.env["result"]["result"]["revision"].asString();
    }
    Fx lockCopy = build(Fixture::DraftLocked);
    const Facts la = factsOf(*g_stores["draft-lock"], mergedLock), lb = factsOf(*lockCopy.store, studioMerge(*lockCopy.store, "idea", "main"));
    EXPECT(!la.envelopeHash.empty() && la == lb, "a draft's lock: merge equals the studio path: " + facts(la) + " vs " + facts(lb));
    {
        auto svc = WorkspaceService::open(*g_stores["draft-lock"]);
        auto now = svc->snapshot("main");
        EXPECT(now.ok() && !now->envelope.score.tracks[0].locked && now->envelope.score.tracks[0].notes[5].pitch == 69 &&
                   now->envelope.score.tracks[0].notes[2].pitch == 65,
               "the draft's note and main's note are there, the track isn't locked");
    }

    // Promotion: explicit flag pair, hash and candidate checks, then equality with the studio promotion path.
    Fx cand = project("cand", Fixture::Candidate);
    const std::string pBefore = stateOf("cand");
    auto noFlag = studio({"branch", "promote"}, "cand", {"--branch", "main", "--candidate", cand.candidate, "--hash", cand.candidateHash,
                                                         "--base-revision", head("cand")});
    EXPECT(noFlag.code == 2 && code(noFlag) == "studio.usage.promote", "promote without --promote" + why(noFlag));
    auto noTarget = studio({"branch", "promote"}, "cand", {"--promote", "--candidate", cand.candidate, "--hash", cand.candidateHash,
                                                           "--base-revision", head("cand")});
    EXPECT(noTarget.code == 2 && code(noTarget) == "studio.usage.branch", "promote without --branch" + why(noTarget));
    auto badHash = studio({"branch", "promote"}, "cand", {"--branch", "main", "--promote", "--candidate", cand.candidate, "--hash",
                                                          std::string(64, '0'), "--base-revision", head("cand")});
    EXPECT(badHash.code == 7 && code(badHash) == "ws.promote.hash", "wrong hash" + why(badHash));
    auto personRev = studio({"branch", "promote"}, "cand", {"--branch", "main", "--promote", "--candidate", cand.person, "--hash",
                                                            cand.candidateHash, "--base-revision", head("cand")});
    EXPECT(personRev.code == 7 && code(personRev) == "ws.promote.candidate", "a person's version is no candidate" + why(personRev));
    auto pNoBase = studio({"branch", "promote"}, "cand", {"--branch", "main", "--promote", "--candidate", cand.candidate, "--hash", cand.candidateHash});
    EXPECT(pNoBase.code == 2 && code(pNoBase) == "studio.usage.base_revision", "promote without base" + why(pNoBase));
    EXPECT(stateOf("cand") == pBefore, "refused promotions write nothing");
    auto promoted = studio({"branch", "promote"}, "cand", {"--branch", "main", "--promote", "--candidate", cand.candidate, "--hash",
                                                           cand.candidateHash, "--base-revision", head("cand")});
    EXPECT(promoted.code == 0 && promoted.env["result"]["applied"].asBool(), "promote" + why(promoted));
    const std::string pA = promoted.env["result"]["result"]["revision"].asString();
    Fx candCopy = build(Fixture::Candidate);
    const std::string pB = studioPromote(*candCopy.store, candCopy.candidate, candCopy.candidateHash, "main");
    const Facts pa = factsOf(*g_stores["cand"], pA), pb = factsOf(*candCopy.store, pB);
    EXPECT(!pa.envelopeHash.empty() && pa == pb, "promote equals the studio path: " + facts(pa) + " vs " + facts(pb));
    EXPECT(pa.decision == "promote" && pa.secondParent == cand.candidate, "promote facts " + facts(pa));
    // The candidate named by its branch resolves to the same version.
    Fx byBranch = project("cand-branch", Fixture::Candidate);
    auto pBranch = studio({"branch", "promote"}, "cand-branch", {"--branch", "main", "--promote", "--candidate", byBranch.candidateBranch, "--hash",
                                                                 byBranch.candidateHash, "--base-revision", head("cand-branch")});
    EXPECT(pBranch.code == 0, "promote by candidate branch" + why(pBranch));
    EXPECT(factsOf(*g_stores["cand-branch"], pBranch.env["result"]["result"]["revision"].asString()) == pa, "promote by branch equals");
}

// ---------------- US2: restore and show ----------------
void restoreAndShow() {
    project("restore", Fixture::Clean);
    std::vector<std::pair<std::string, std::string>> history;  // (revision, hash) newest first
    {
        auto svc = WorkspaceService::open(*g_stores["restore"]);
        for (const auto& r : svc->history("main", 50).value()) history.push_back({r.record.id.str(), r.record.envelopeHash});
    }
    EXPECT(history.size() >= 3, "main has at least three versions");
    if (history.size() < 3) return;
    const std::string target = history[1].first, targetHash = history[1].second;
    const std::string before = stateOf("restore");

    auto nothing = studio({"revision", "restore"}, "restore", {"--target", history[0].first});
    EXPECT(nothing.code == 7 && code(nothing) == "ws.restore.nothing", "nothing to restore" + why(nothing));
    auto unknown = studio({"revision", "restore"}, "restore", {"--target", "no-such-version"});
    EXPECT(unknown.code == 2 && code(unknown) == "ws.restore.unknown", "unknown restore target" + why(unknown));
    auto stale = studio({"revision", "restore"}, "restore", {"--target", target, "--base-revision", history[2].first});
    EXPECT(stale.code == 7 && code(stale) == "ws.service.stale", "stale restore" + why(stale));
    auto dry = studio({"revision", "restore"}, "restore", {"--target", target, "--dry-run"});
    EXPECT(dry.code == 0 && dry.env["result"]["content_hash"].asString() == targetHash, "restore dry run" + why(dry));
    EXPECT(stateOf("restore") == before, "refused and dry restores write nothing");

    auto restored = studio({"revision", "restore"}, "restore", {"--target", target, "--base-revision", history[0].first});
    EXPECT(restored.code == 0 && restored.env["result"]["content_hash"].asString() == targetHash, "restore" + why(restored));
    const std::string revA = restored.env["result"]["revision"].asString();
    {
        auto svc = WorkspaceService::open(*g_stores["restore"]);
        auto after = svc->history("main", 50).value();
        EXPECT(after.size() == history.size() + 1, "restore appends exactly one version");
        EXPECT(after.front().record.id.str() == revA, "the restore is the new head");
        for (std::size_t i = 0; i < history.size() && i + 1 < after.size(); ++i)
            EXPECT(after[i + 1].record.id.str() == history[i].first && after[i + 1].record.envelopeHash == history[i].second,
                   "earlier version kept unchanged");
    }
    Fx copy = build(Fixture::Clean);
    const std::string revB = studioRestore(*copy.store, "main", target);
    const Facts fa = factsOf(*g_stores["restore"], revA), fb = factsOf(*copy.store, revB);
    EXPECT(!fa.envelopeHash.empty() && fa == fb, "restore equals the studio path: " + facts(fa) + " vs " + facts(fb));
    EXPECT(fa.operation == "restore" && fa.restoreTarget == target && fa.envelopeHash == targetHash, "restore facts " + facts(fa));

    const std::string afterRestore = stateOf("restore");
    auto show = studio({"revision", "show"}, "restore", {"--revision", revA});
    EXPECT(show.code == 0 && show.env["result"]["revision"].asString() == revA && show.env["result"]["operation"].asString() == "restore" &&
               show.env["result"]["restore_target"].asString() == target && show.env["result"]["content_hash"].asString() == targetHash &&
               show.env["result"]["parents"].size() == 1 && show.env["result"]["author_type"].asString() == "user",
           "revision show" + why(show));
    auto showHead = studio({"revision", "show"}, "restore", {});
    EXPECT(showHead.code == 0 && showHead.env["result"]["revision"].asString() == revA, "show defaults to the head" + why(showHead));
    auto showUnknown = studio({"revision", "show"}, "restore", {"--revision", "rev_00000000000000000000000000"});
    EXPECT(showUnknown.code == 2, "unknown revision" + why(showUnknown));
    EXPECT(stateOf("restore") == afterRestore, "show writes nothing");
}

// ---------------- US3: list, create, switch, diff ----------------
void branches() {
    project("br", Fixture::Clean);
    const std::string before = stateOf("br");
    auto list = studio({"branch", "list"}, "br");
    bool seq = list.code == 0 && list.env["result"]["branches"].size() == 2;
    for (const auto& b : list.env["result"]["branches"].asArray())
        seq = seq && b["head_sequence"].isInt() && b["id"].isString() && b["kind"].isString() && b["archived"].isBool();
    EXPECT(seq, "branch list" + why(list));
    auto sw = studio({"branch", "switch"}, "br", {"--branch", "idea"});
    EXPECT(sw.code == 0 && !sw.env["result"]["written"].asBool() && sw.env["result"]["branch"]["name"].asString() == "idea" &&
               sw.env["result"]["head"]["revision"].asString() == head("br", "idea") && sw.env["result"]["undo"]["can_undo"].isBool() &&
               sw.env["result"]["pending"]["draft_keys"].isArray(),
           "branch switch" + why(sw));
    auto swUnknown = studio({"branch", "switch"}, "br", {"--branch", "nowhere"});
    EXPECT(swUnknown.code == 2 && code(swUnknown) == "ws.switch.unknown", "switch unknown" + why(swUnknown));
    auto diff = studio({"branch", "diff"}, "br", {"--from", "idea", "--to", "main"});
    {
        auto svc = WorkspaceService::open(*g_stores["br"]);
        auto d = diffVersions(svc.value(), "idea", "main");
        EXPECT(d.ok() && diff.code == 0 && diff.env["result"]["summary"].asString() == d->summary() &&
                   static_cast<std::size_t>(diff.env["result"]["counts"]["notes_modified"].asInt()) == d->count(DiffKind::Modified) &&
                   !diff.env["result"]["empty"].asBool(),
               "branch diff equals the version diff" + why(diff));
    }
    auto same = studio({"branch", "diff"}, "br", {"--from", "main", "--to", "main"});
    EXPECT(same.code == 0 && same.env["result"]["empty"].asBool(), "identical versions: empty diff" + why(same));
    EXPECT(stateOf("br") == before, "list, switch and diff write nothing");

    auto dry = studio({"branch", "create"}, "br", {"--name", "dry-idea", "--dry-run"});
    EXPECT(dry.code == 0 && dry.env["result"]["name"].asString() == "dry-idea", "create dry run" + why(dry));
    EXPECT(stateOf("br") == before, "a dry-run create adds no branch");
    const std::string mainHead = head("br"), ideaHead = head("br", "idea");
    auto created = studio({"branch", "create"}, "br", {"--name", "idea2", "--from", "main"});
    EXPECT(created.code == 0 && created.env["result"]["kind"].asString() == "draft" && created.env["result"]["head"].asString() == mainHead,
           "branch create" + why(created));
    EXPECT(head("br") == mainHead && head("br", "idea") == ideaHead && head("br", "idea2") == mainHead, "create changes no other head");
    auto alt = studio({"branch", "create"}, "br", {"--name", "alt", "--from", "idea", "--kind", "alternative"});
    EXPECT(alt.code == 0 && alt.env["result"]["kind"].asString() == "alternative" && alt.env["result"]["head"].asString() == ideaHead,
           "alternative from idea" + why(alt));
    const std::string afterCreate = stateOf("br");
    auto dup = studio({"branch", "create"}, "br", {"--name", "IDEA2"});
    EXPECT(dup.code == 2 && code(dup) == "ws.service.name", "duplicate branch name" + why(dup));
    EXPECT(stateOf("br") == afterCreate, "a refused create writes nothing");
}

// ---------------- US4: history ----------------
void history() {
    Fx cand = project("hist", Fixture::Candidate);
    const std::string before = stateOf("hist");
    auto list = studio({"history", "list"}, "hist", {"--limit", "2"});
    bool newest = list.code == 0 && list.env["result"]["revisions"].size() == 2;
    if (newest)
        newest = list.env["result"]["revisions"].asArray()[0]["sequence"].asInt() > list.env["result"]["revisions"].asArray()[1]["sequence"].asInt() &&
                 list.env["result"]["revisions"].asArray()[0]["id"].asString() == head("hist");
    EXPECT(newest, "history list newest first with limit" + why(list));
    auto agent = studio({"history", "search"}, "hist", {"--author", "agent"});
    EXPECT(agent.code == 0 && agent.env["result"]["entries"].size() == 1 &&
               agent.env["result"]["entries"].asArray()[0]["revision"].asString() == cand.candidate &&
               agent.env["result"]["entries"].asArray()[0]["author_type"].asString() == "agent",
           "search by author agent" + why(agent));
    auto page1 = studio({"history", "search"}, "hist", {"--author", "user", "--limit", "1"});
    EXPECT(page1.code == 0 && page1.env["result"]["entries"].size() == 1 && page1.env["result"]["next"].isInt(), "first page with cursor" + why(page1));
    if (page1.env["result"]["next"].isInt()) {
        auto page2 = studio({"history", "search"}, "hist",
                            {"--author", "user", "--limit", "1", "--before", std::to_string(page1.env["result"]["next"].asInt())});
        EXPECT(page2.code == 0 && page2.env["result"]["entries"].size() == 1 &&
                   page2.env["result"]["entries"].asArray()[0]["sequence"].asInt() < page1.env["result"]["entries"].asArray()[0]["sequence"].asInt(),
               "second page continues" + why(page2));
    }
    auto badAuthor = studio({"history", "search"}, "hist", {"--author", "robot"});
    EXPECT(badAuthor.code == 2, "unknown author kind" + why(badAuthor));
    auto badTime = studio({"history", "search"}, "hist", {"--since", "yesterday"});
    EXPECT(badTime.code == 2 && code(badTime) == "ws.search.query", "bad time" + why(badTime));
    auto badLimit = studio({"history", "list"}, "hist", {"--limit", "0"});
    EXPECT(badLimit.code == 2, "limit 0" + why(badLimit));
    EXPECT(stateOf("hist") == before, "history commands write nothing");

    // MG-1236 (FR-006): history list names the plan model and audit row of a compiled version, and omits them otherwise.
    project("hist-plan", Fixture::Clean);
    {
        auto svc = WorkspaceService::open(*g_stores["hist-plan"]);
        bool stored = false;
        if (auto snap = svc.ok() ? svc->snapshot("main") : mg::Result<Snapshot>(mg::Error{"x", "no project"}); snap.ok()) {
            ChangeRequest r;
            r.branch = "main";
            r.baseToken = snap->token.str();
            r.proposed = envelopeFromScore(song(3, 0, 0, false)).value();
            r.kind = ChangeKind::MglCompile;
            r.reason = "compiled plan";
            r.planOrigin = PlanOrigin{"claude-mock-opus", 7};
            stored = svc->commit(r, Actor::user()).ok();
        }
        EXPECT(stored, "plan-origin compile stored");
    }
    auto planned = studio({"history", "list"}, "hist-plan", {"--limit", "2"});
    bool shown = planned.code == 0 && planned.env["result"]["revisions"].size() == 2;
    if (shown) {
        const Json top = planned.env["result"]["revisions"].asArray()[0];
        const Json prior = planned.env["result"]["revisions"].asArray()[1];
        shown = top["plan_model"].asString() == "claude-mock-opus" && top["plan_audit_id"].asInt() == 7 && !prior.contains("plan_model") &&
                !prior.contains("plan_audit_id");
    }
    EXPECT(shown, "history list shows the plan origin only on the compiled version" + why(planned));
}

// ---------------- exit-code mappings and catalog ----------------
void exitCodesAndCatalog() {
    for (const char* c : {"ws.restore.unknown", "ws.switch.unknown", "ws.search.query", "ws.diff.unknown", "ws.version.unknown"})
        EXPECT(st::exitCodeFor(c) == st::kExitUsage, std::string("exit 2 for ") + c);
    for (const char* c : {"ws.cleanup.empty", "ws.cleanup.too_many"}) EXPECT(st::exitCodeFor(c) == st::kExitUsage, std::string("exit 2 for ") + c);
    for (const char* c : {"ws.restore.nothing", "ws.switch.archived", "ws.merge.conflicts", "ws.service.stale", "ws.cleanup.ineligible", "ws.cleanup.left_over",
                          "ws.cleanup.changed"})
        EXPECT(st::exitCodeFor(c) == st::kExitRefused, std::string("exit 7 for ") + c);
    for (const char* name : {"branch list", "branch create", "branch switch", "branch diff", "branch merge", "branch promote", "revision restore",
                             "revision show", "history list", "history search", "storage cleanup"}) {
        const st::CommandRow* row = st::builtinRegistry().find(name);
        EXPECT(row != nullptr, std::string("registered: ") + name);
    }
    EXPECT(st::builtinRegistry().validate().ok(), "registry valid");
}

// MG-2072: a stored version with a plan and a drum feel is reproduced with the stored percentage, and the answer names it. The same
// version without the stored percentage is not reproduced.
void storedDrumFeel() {
    const auto parsed = mg::mgl::parseText(
        "MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { Am | F | C | G }\n"
        "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\n");
    mg::mgl::CompileOptions options;
    options.seed = 3;
    options.drumFeelPercent = 60;
    const auto felt = mg::mgl::compile(*parsed.document, options);
    EXPECT(felt.ok(), "the plan with a drum feel compiles");
    if (!felt.ok()) return;
    for (const bool stored : {true, false}) {
        Fx fx = project("feel", Fixture::Clean);
        auto svc = WorkspaceService::open(*fx.store);
        const auto before = svc->snapshot("main").value();
        mg::mgl::Project compiled{*parsed.document, *felt.composition};
        if (!stored) compiled.score.metadata.erase("mgl.drum_feel");
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = before.token.str();
        r.proposed = envelopeFromProject(compiled, {}).value();
        r.kind = ChangeKind::MglCompile;
        r.reason = "compile";
        const auto done = svc->commit(r, Actor::user());
        EXPECT(done.ok(), "the compiled song is stored");
        const RunOut run = studio({"reproduce"}, "feel");
        const Json& result = run.env["result"];
        EXPECT(run.code == 0 && result["outcome"].asString() == (stored ? "reproduced" : "not_reproduced"), "reproduce a drum feel:" + why(run));
        EXPECT(result["drum_feel"].asInt(0) == (stored ? 60 : 0), "reproduce names the drum feel:" + why(run));
    }
}

// ---------------- MG-3564: every question of the merge window as an option ----------------
// The Lead's pitch at bar index `bar` on `branch`, or -1.
int pitchAt(const std::string& projectName, int bar, const std::string& branch = "main") {
    auto svc = WorkspaceService::open(*g_stores[projectName]);
    if (!svc.ok()) return -1;
    auto s = svc->snapshot(branch);
    if (!s.ok() || s->envelope.score.tracks.empty()) return -1;
    for (const auto& n : s->envelope.score.tracks[0].notes)
        if (n.start == bar * 1920) return n.pitch;
    return -1;
}
std::string leadId(const std::string& projectName) {
    auto svc = WorkspaceService::open(*g_stores[projectName]);
    if (!svc.ok()) return {};
    auto s = svc->snapshot("main");
    return s.ok() && !s->envelope.score.tracks.empty() ? std::to_string(s->envelope.score.tracks[0].id) : std::string();
}

void windowQuestions() {
    auto merge = [](const std::string& p, std::vector<std::string> extra) {
        std::vector<std::string> o = {"--branch", "main", "--from", "idea", "--base-revision", head(p)};
        for (auto& e : extra) o.push_back(e);
        return studio({"branch", "merge"}, p, o);
    };
    // Scope: active track only (--track).
    project("q-track", Fixture::Clean);
    auto tr = merge("q-track", {"--track", leadId("q-track")});
    EXPECT(tr.code == 0 && tr.env["result"]["applied"].asBool(), "--track merge" + why(tr));
    EXPECT(pitchAt("q-track", 1) == 66 && pitchAt("q-track", 2) == 65, "--track takes the Lead's change");
    // Scope: bar range (--bars FROM-TO, from 1): bar 2 holds idea's change, bar 3 none.
    project("q-bars", Fixture::Clean);
    auto none = studio({"branch", "merge"}, "q-bars", {"--branch", "main", "--from", "idea", "--dry-run", "--bars", "3-3"});
    // MG-4159: a merge that takes nothing says so (exit 7, nothing_taken), never exit 0 with an empty report.
    EXPECT((none.code == 7 && code(none) == "ws.merge.nothing_taken" && none.env["result"]["nothing_taken"].asBool()) || code(none) == "ws.merge.nothing",
           "--bars 3-3 takes nothing" + why(none));
    auto bars = merge("q-bars", {"--bars", "2-2"});
    EXPECT(bars.code == 0 && bars.env["result"]["applied"].asBool(), "--bars merge" + why(bars));
    EXPECT(pitchAt("q-bars", 1) == 66, "--bars 2-2 takes the bar-2 change");
    // One scope at a time; bad texts are usage errors; nothing written.
    project("q-usage", Fixture::Clean);
    const std::string uBefore = stateOf("q-usage");
    for (const auto& extra : std::vector<std::vector<std::string>>{{"--track", leadId("q-usage"), "--bars", "1-2"},
                                                                   {"--bars", "two"},
                                                                   {"--answers", "note:1"},
                                                                   {"--answers", "note:1=maybe"}}) {
        auto u = merge("q-usage", extra);
        EXPECT(u.code == 2 && code(u) == "studio.usage.merge_options", "merge option usage " + extra[0] + why(u));
    }
    EXPECT(stateOf("q-usage") == uBefore, "usage errors write nothing");
    // Choice per conflict (--answers): the key comes from the report.
    project("q-answer", Fixture::Conflict);
    auto dry = studio({"branch", "merge"}, "q-answer", {"--branch", "main", "--from", "idea", "--dry-run"});
    const Json& cf = dry.env["result"]["conflicts"];
    const std::string key = cf.size() ? cf.asArray()[0]["kind"].asString() + ":" + cf.asArray()[0]["identity"].asString() : std::string("?");
    EXPECT(cf.size() == 1, "one conflict" + why(dry));
    const std::string aBefore = stateOf("q-answer");
    auto unknown = merge("q-answer", {"--answers", "note:999999=take_incoming"});
    EXPECT(code(unknown) == "ws.merge.resolution" && stateOf("q-answer") == aBefore, "unknown key refused" + why(unknown));
    auto dryAnswered = studio({"branch", "merge"}, "q-answer", {"--branch", "main", "--from", "idea", "--dry-run", "--answers", key + "=take_incoming"});
    EXPECT(dryAnswered.code == 0 && dryAnswered.env["result"]["conflicts"].size() == 0 && stateOf("q-answer") == aBefore,
           "answered dry run writes nothing" + why(dryAnswered));
    auto taken = merge("q-answer", {"--answers", key + "=take_incoming"});
    EXPECT(taken.code == 0 && taken.env["result"]["applied"].asBool(), "answered merge" + why(taken));
    EXPECT(taken.env["result"]["answered"].size() == 1 && taken.env["result"]["answered"].asArray()[0].asString() == key + "=take_incoming",
           "answered listed" + why(taken));
    EXPECT(pitchAt("q-answer", 1) == 66, "take_incoming stores the branch's note");
    // The rest (*=keep_current), the window's default. MG-4159: answering every conflict "keep current" is a decision, so the
    // merge is written (never refused as taking nothing), as the window does.
    project("q-rest", Fixture::Conflict);
    auto rest = merge("q-rest", {"--answers", "*=keep_current"});
    EXPECT(rest.code == 0 && rest.env["result"]["applied"].asBool() && !rest.env["result"]["nothing_taken"].asBool(),
           "*=keep_current merge" + why(rest));
    EXPECT(pitchAt("q-rest", 1) == 68, "keep_current keeps main's note");
}

// MG-4263 (FR-013) `studio storage cleanup`: the list says why a draft is kept and what only it holds; the preview writes
// nothing and gives the code; a draft that was merged only in part is removed only with the code and --lose-unmerged.
// [planted: a code alone is enough: the draft and its bar 6 are gone]
void storageCleanup() {
    const auto kept = [](const std::string& p, const std::string& revision) {
        auto svc = WorkspaceService::open(*g_stores[p]);
        return svc.ok() && svc->snapshotAt(revision).ok();
    };
    // A draft nothing was taken from: preview, a dry run, the removal.
    const Fx whole = project("s-whole", Fixture::CandidateWorkedOn);
    const std::string before = stateOf("s-whole");
    auto listed = studio({"storage", "cleanup"}, "s-whole");
    EXPECT(listed.code == 0 && listed.env["result"]["drafts"].size() == 1 && listed.env["result"]["drafts"].asArray()[0]["removable"].asBool() &&
               !listed.env["result"]["drafts"].asArray()[0].contains("left_over"),
           "one removable draft listed" + why(listed));
    auto shown = studio({"storage", "cleanup"}, "s-whole", {"--drafts", whole.candidate});
    const std::string plan = shown.env["result"]["plan"]["code"].asString();
    EXPECT(shown.code == 0 && plan.size() == 64 && !shown.env["result"]["removed"].asBool() && !shown.env["result"]["needs_lose_unmerged"].asBool(),
           "preview" + why(shown));
    auto dry = studio({"storage", "cleanup"}, "s-whole", {"--drafts", whole.candidate, "--confirm", plan, "--dry-run"});
    EXPECT(dry.code == 0 && !dry.env["result"]["removed"].asBool(), "dry run" + why(dry));
    EXPECT(stateOf("s-whole") == before && kept("s-whole", whole.candidate), "list, preview and dry run write nothing");
    auto wrong = studio({"storage", "cleanup"}, "s-whole", {"--drafts", whole.candidate, "--confirm", std::string(64, '0')});
    EXPECT(wrong.code == 7 && code(wrong) == "ws.cleanup.changed" && kept("s-whole", whole.candidate), "a wrong code removes nothing" + why(wrong));
    auto unknown = studio({"storage", "cleanup"}, "s-whole", {"--drafts", "idea"});
    EXPECT(unknown.code == 2 && code(unknown) == "studio.usage.cleanup", "a person's branch is no draft to remove" + why(unknown));
    auto alone = studio({"storage", "cleanup"}, "s-whole", {"--lose-unmerged"});
    EXPECT(alone.code == 2 && code(alone) == "studio.usage.cleanup", "--lose-unmerged without --drafts" + why(alone));
    auto gone = studio({"storage", "cleanup"}, "s-whole", {"--drafts", whole.candidate, "--confirm", plan});
    EXPECT(gone.code == 0 && gone.env["result"]["removed"].asBool() && !kept("s-whole", whole.candidate), "removed" + why(gone));

    // Bar 2 of the draft was merged; bar 6 exists only in the draft.
    const Fx part = project("s-part", Fixture::CandidateTwoBars);
    auto merged = studio({"branch", "merge"}, "s-part",
                         {"--branch", "main", "--from", part.candidateBranch, "--base-revision", head("s-part"), "--bars", "2-2"});
    EXPECT(merged.code == 0 && merged.env["result"]["partial"].asBool(), "bar 2 merged" + why(merged));
    const std::string partBefore = stateOf("s-part");
    auto row = studio({"storage", "cleanup"}, "s-part");
    const Json draft = row.env["result"]["drafts"].size() == 1 ? row.env["result"]["drafts"].asArray()[0] : Json();
    EXPECT(row.code == 0 && !draft["removable"].asBool() && draft["reasons"].dump().find("rest_not_merged") != std::string::npos &&
               draft["left_over"]["not_in"].asString() == "main" && draft["left_over"]["text"].asString().find("(Lead) bar 6, 1 change") != std::string::npos,
           "the list names bar 6" + why(row));
    auto partShown = studio({"storage", "cleanup"}, "s-part", {"--drafts", part.candidate});
    const Json shownPlan = partShown.env["result"]["plan"];
    EXPECT(partShown.code == 0 && partShown.env["result"]["needs_lose_unmerged"].asBool() && shownPlan["losses"].size() == 1,
           "the preview names the loss" + why(partShown));
    const std::string partCode = shownPlan["code"].asString();
    auto one = studio({"storage", "cleanup"}, "s-part", {"--drafts", part.candidate, "--confirm", partCode});
    EXPECT(one.code == 7 && code(one) == "ws.cleanup.left_over" && one.env["error"]["message"].asString().find("bar 6") != std::string::npos,
           "the code alone is refused and names bar 6" + why(one));
    EXPECT(stateOf("s-part") == partBefore && kept("s-part", part.candidate), "the refused removal and the preview write nothing");
    auto both = studio({"storage", "cleanup"}, "s-part", {"--drafts", part.candidate, "--confirm", partCode, "--lose-unmerged"});
    EXPECT(both.code == 0 && both.env["result"]["removed"].asBool() && !kept("s-part", part.candidate), "removed with its own yes" + why(both));
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_branch_check, int, char**) {
    storedDrumFeel();
    exitCodesAndCatalog();
    mergeAndPromote();
    restoreAndShow();
    branches();
    history();
    windowQuestions();  // MG-3564
    storageCleanup();   // MG-4263
    if (g_failures) {
        std::printf("r6_studio_branch_check: FAIL %d check(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_branch_check: OK\n");
    return 0;
}
