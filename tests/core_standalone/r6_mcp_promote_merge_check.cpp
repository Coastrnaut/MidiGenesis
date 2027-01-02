// MG-654: Qt-free check of the MCP song tools song.merge and song.promote (links mg_mcp and through it only
// mg_core). Fixtures live in MemoryWorkspaceStore. Without the person's merge grant the tools are not part of the default
// song-tool registration and, when registered, are denied by the permission policy (project.mutate) with nothing
// written. With the grant (ServerOptions::songMergeTarget = "main", project.mutate granted by the host) a preview writes
// nothing; another target branch, a missing base_revision, a stale token, conflicts (both-changed and locked) and a wrong
// candidate hash are refused with nothing written; unknown input fields are refused by the closed schema; a clean merge
// and a promotion store a version equal to the studio path (stageMerge/commitMerge, stagePromotion/commitPromotion on a
// DocumentBridge) on an identically built fixture: envelope hash, score hash, operation, parent count, second parent's
// content and decision kind. No provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <set>
#include <string>

#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;

Composition song(int bar1, int bar2, int bar5, bool lockChorus, bool lockTrack = false) {
    Composition c;
    for (int i = 0; i < 2; ++i) {
        Section s;
        s.label = i == 0 ? "verse" : "chorus";
        s.type = s.label;
        s.startBar = i * 4;
        s.bars = 4;
        s.locked = lockChorus && i == 1;
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.locked = lockTrack;
    for (int bar = 0; bar < 8; ++bar) {
        Note n;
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

bool commitScore(ws::WorkspaceService& svc, const std::string& branch, const Composition& score, ws::ChangeKind kind = ws::ChangeKind::ManualEdit) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ws::ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = ws::envelopeFromScore(score).value();
    r.kind = kind;
    r.reason = "fixture edit";
    return svc.commit(r, ws::Actor::user()).ok();
}

enum class Fixture { Clean, Conflict, Locked, LockedSection, Candidate, Empty };

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<mcp::McpServer> server;
    std::string candidateRev, candidateHash;
    int id = 1;
    bool built = false;

    // grant: register the merge tools and grant project.mutate with the target "main"; registerOnly: register them
    // without the grant (permission denial path).
    Harness(Fixture f, bool grant, bool registerOnly = false) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        built = build(f);
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        if (grant || registerOnly) mcp::registerSongMergeTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        if (grant) {
            (void)o.permissions.grant("project.mutate");
            o.songMergeTarget = std::string("main");
        }
        server.emplace(std::move(r), std::move(o));
    }
    bool build(Fixture f) {
        if (f == Fixture::Empty) return true;
        if (!commitScore(*svc, "main", song(0, 0, 0, false))) return false;
        if (!svc->createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) return false;
        switch (f) {
            case Fixture::Clean: return commitScore(*svc, "idea", song(5, 0, 0, false)) && commitScore(*svc, "main", song(0, 3, 0, false));
            case Fixture::Conflict: return commitScore(*svc, "idea", song(5, 0, 0, false)) && commitScore(*svc, "main", song(7, 0, 0, false));
            case Fixture::Locked:
                return commitScore(*svc, "idea", song(0, 0, 4, false)) && commitScore(*svc, "main", song(0, 0, 0, false, true), ws::ChangeKind::LockChange);
            case Fixture::LockedSection:
                return commitScore(*svc, "idea", song(0, 0, 4, false)) && commitScore(*svc, "main", song(0, 0, 0, true), ws::ChangeKind::LockChange);
            case Fixture::Empty: return true;
            case Fixture::Candidate: {
                auto head = svc->snapshot("main");
                if (!head.ok()) return false;
                auto saved = ws::saveCandidate(*svc, head.value(), "assistant/c", ws::envelopeFromScore(song(5, 0, 0, false)).value(), "assistant",
                                               "assistant candidate");
                if (!saved.ok()) return false;
                candidateRev = saved->revision.str();
                candidateHash = saved->hash;
                return true;
            }
        }
        return false;
    }
    Json call(const char* tool, Json arguments) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = std::move(arguments);
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json("tools/call");
        msg["params"] = std::move(params);
        return *server->handle(msg);
    }
    std::set<std::string> toolNames() {
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json("tools/list");
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["_meta"] = meta;
        msg["params"] = params;
        std::set<std::string> n;
        auto r = server->handle(msg);
        if (r)
            for (const auto& t : (*r)["result"]["tools"].asArray()) n.insert(t["name"].asString());
        return n;
    }
    std::string mainHead() { return svc->snapshot("main").take().revision.id.str(); }
    std::string mainToken() { return svc->snapshot("main").take().token.str(); }
    std::size_t revisionCount() { return svc->history("main", ws::kMaxHistoryLimit).take().size(); }
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    return r["result"]["content"].asArray()[0]["text"].asString();
}
bool refusedWith(const Json& r, const char* code) { return isError(r) && text(r).find(code) != std::string::npos; }

struct Facts {
    std::string envelopeHash, scoreHash, operation, decision, secondParentHash;
    std::size_t parents = 0;
    bool operator==(const Facts&) const = default;
};
Facts factsOf(ws::WorkspaceService& svc, ws::WorkspaceStore& store, const std::string& rev) {
    Facts f;
    auto snap = svc.snapshotAt(rev);
    auto meta = svc.revisionMetadata(rev);
    if (!snap.ok() || !meta.ok()) return f;
    f.envelopeHash = snap->revision.envelopeHash;
    f.scoreHash = snap->revision.scoreHash;
    f.operation = meta->operation;
    f.parents = snap->revision.parents.size();
    if (f.parents > 1)
        if (auto p = svc.snapshotAt(snap->revision.parents[1].str()); p.ok()) f.secondParentHash = p->revision.envelopeHash;
    if (auto rd = store.read(); rd.ok())
        if (auto d = rd.value()->decisions(1); d.ok() && !d->empty()) f.decision = std::string(ws::decisionKindName(d->front().kind));
    return f;
}

Json mergeArgs(const std::string& into, std::optional<std::string> base = std::nullopt, bool apply = false) {
    Json a = Json::object();
    a["from"] = Json("idea");
    a["into"] = Json(into);
    if (base) a["base_revision"] = Json(*base);
    if (apply) a["apply"] = Json(true);
    return a;
}

int checkNoGrant() {
    std::fprintf(stderr, "r6_mcp_promote_merge_check: checkNoGrant\n");
    std::fflush(stderr);
    Harness plain(Fixture::Clean, false);
    CHECK(plain.built);
    const auto names = plain.toolNames();
    CHECK(names.count("song.info") && !names.count("song.merge") && !names.count("song.promote"));
    const std::string head = plain.mainHead();
    CHECK(isError(plain.call("song.merge", mergeArgs("main", plain.mainToken(), true))));
    CHECK(plain.mainHead() == head);

    Harness denied(Fixture::Clean, false, true);
    CHECK(denied.built);
    const std::string h2 = denied.mainHead();
    auto r = denied.call("song.merge", mergeArgs("main", denied.mainToken(), true));
    CHECK(refusedWith(r, "mcp.permission.denied"));
    Json p = Json::object();
    p["candidate_revision"] = Json("rev_00000000-0000-0000-0000-000000000000");
    p["candidate_hash"] = Json(std::string(64, 'a'));
    p["into"] = Json("main");
    CHECK(refusedWith(denied.call("song.promote", p), "mcp.permission.denied"));
    CHECK(denied.mainHead() == h2);
    return 0;
}

int checkMergeGranted() {
    std::fprintf(stderr, "r6_mcp_promote_merge_check: checkMergeGranted\n");
    std::fflush(stderr);
    Harness h(Fixture::Clean, true);
    CHECK(h.built);
    const auto names = h.toolNames();
    CHECK(names.count("song.merge") && names.count("song.promote"));
    const std::string head = h.mainHead();
    const std::size_t count = h.revisionCount();

    // Preview: nothing written.
    auto pv = h.call("song.merge", mergeArgs("main"));
    CHECK(!isError(pv));
    const Json& sc = pv["result"]["structuredContent"];
    CHECK(sc["applied"].asBool(true) == false && sc["conflicts"].asArray().empty() && !sc["taken"].asArray().empty());
    const std::string token = sc["target"]["token"].asString();
    CHECK(token == h.mainToken());
    CHECK(h.mainHead() == head && h.revisionCount() == count);

    // Refusals with nothing written.
    CHECK(refusedWith(h.call("song.merge", mergeArgs("idea", token, true)), "mcp.song.merge_target"));
    CHECK(refusedWith(h.call("song.merge", mergeArgs("main", std::nullopt, true)), "mcp.song.base_required"));
    const std::string ideaToken = h.svc->snapshot("idea").take().token.str();
    CHECK(refusedWith(h.call("song.merge", mergeArgs("main", ideaToken, true)), "ws.service.stale"));
    for (const char* extra : {"actor", "path", "scope"}) {
        Json a = mergeArgs("main", token, true);
        a[extra] = Json(std::string("x"));
        CHECK(isError(h.call("song.merge", a)));
    }
    CHECK(h.mainHead() == head && h.revisionCount() == count);

    // Apply equals the studio path on an identically built fixture.
    auto ap = h.call("song.merge", mergeArgs("main", token, true));
    CHECK(!isError(ap));
    const Json& out = ap["result"]["structuredContent"];
    CHECK(out["applied"].asBool(false));
    const std::string rev = out["result"]["revision"].asString();
    CHECK(h.mainHead() == rev);

    Harness ref(Fixture::Clean, false);
    CHECK(ref.built);
    auto bridge = ws::DocumentBridge::attach(*ref.svc, "main").take();
    auto staged = ws::stageMerge(*ref.svc, bridge.head().branch.id.str(), "idea", ws::MergeScope{});
    CHECK(staged.ok() && staged->clean());
    CHECK(ws::requireOrigin(bridge.head().branch, staged->target.id, staged->target.name).ok());
    auto c = ws::commitMerge(bridge, staged.value(), "Merge from idea");
    CHECK(c.ok());
    const Facts fm = factsOf(*h.svc, h.store, rev), fr = factsOf(*ref.svc, ref.store, c->revision.str());
    CHECK(!fm.envelopeHash.empty() && fm == fr);
    CHECK(fm.operation == "merge" && fm.parents == 2 && fm.decision == "merge");
    CHECK(out["result"]["envelope_hash"].asString() == fm.envelopeHash);
    return 0;
}

int checkConflicts() {
    std::fprintf(stderr, "r6_mcp_promote_merge_check: checkConflicts\n");
    std::fflush(stderr);
    for (Fixture f : {Fixture::Conflict, Fixture::Locked}) {
        Harness h(f, true);
        CHECK(h.built);
        const std::string head = h.mainHead();
        auto pv = h.call("song.merge", mergeArgs("main"));
        CHECK(!isError(pv));
        const auto& conflicts = pv["result"]["structuredContent"]["conflicts"].asArray();
        CHECK(!conflicts.empty());
        bool expected = false;
        for (const auto& c : conflicts)
            expected = expected || c["reason"].asString() == (f == Fixture::Locked ? "locked" : "both_changed");
        CHECK(expected);
        auto ap = h.call("song.merge", mergeArgs("main", h.mainToken(), true));
        CHECK(refusedWith(ap, "ws.merge.conflicts"));
        // MG-4112 FR-011: the refusal itself names the cause, once
        const std::string cause = f == Fixture::Locked ? "Locked on the target branch; unlock it there first to take the incoming change."
                                                       : "Changed differently on both branches since they split.";
        const auto at = text(ap).find("nothing was written. " + cause);
        CHECK(at != std::string::npos && text(ap).find(cause, at + 30) == std::string::npos);
        CHECK(h.mainHead() == head);
    }
    {  // a locked region (the chorus section) changed by the incoming side: since MG-655 the notes sounding in the
       // locked section are reported as `locked` conflicts in the preview and the apply is refused while they remain
        Harness h(Fixture::LockedSection, true);
        CHECK(h.built);
        const std::string head = h.mainHead();
        auto pv = h.call("song.merge", mergeArgs("main"));
        CHECK(!isError(pv));
        bool locked = false;
        for (const auto& c : pv["result"]["structuredContent"]["conflicts"].asArray())
            locked = locked || c["reason"].asString() == "locked";
        CHECK(locked);
        CHECK(refusedWith(h.call("song.merge", mergeArgs("main", h.mainToken(), true)), "ws.merge.conflicts"));
        CHECK(h.mainHead() == head);
    }
    return 0;
}

int checkPromote() {
    std::fprintf(stderr, "r6_mcp_promote_merge_check: checkPromote\n");
    std::fflush(stderr);
    Harness h(Fixture::Candidate, true);
    CHECK(h.built && !h.candidateRev.empty());
    const std::string head = h.mainHead();
    auto args = [&](const std::string& hash, std::optional<std::string> base, bool apply) {
        Json a = Json::object();
        a["candidate_revision"] = Json(h.candidateRev);
        a["candidate_hash"] = Json(hash);
        a["into"] = Json("main");
        if (base) a["base_revision"] = Json(*base);
        if (apply) a["apply"] = Json(true);
        return a;
    };
    auto pv = h.call("song.promote", args(h.candidateHash, std::nullopt, false));
    CHECK(!isError(pv));
    CHECK(pv["result"]["structuredContent"]["candidate"]["revision"].asString() == h.candidateRev);
    CHECK(h.mainHead() == head);
    std::string wrong = h.candidateHash;
    wrong[0] = wrong[0] == '0' ? '1' : '0';
    CHECK(refusedWith(h.call("song.promote", args(wrong, h.mainToken(), true)), "ws.promote.hash"));
    CHECK(h.mainHead() == head);

    auto ap = h.call("song.promote", args(h.candidateHash, h.mainToken(), true));
    CHECK(!isError(ap));
    const std::string rev = ap["result"]["structuredContent"]["result"]["revision"].asString();
    CHECK(h.mainHead() == rev);

    Harness ref(Fixture::Candidate, false);
    CHECK(ref.built);
    auto bridge = ws::DocumentBridge::attach(*ref.svc, "main").take();
    auto staged = ws::stagePromotion(*ref.svc, bridge.head().branch.id.str(), ref.candidateRev, ref.candidateHash);
    CHECK(staged.ok());
    auto c = ws::commitPromotion(bridge, staged.value(), "promote candidate");
    CHECK(c.ok());
    const Facts fm = factsOf(*h.svc, h.store, rev), fr = factsOf(*ref.svc, ref.store, c->revision.str());
    CHECK(!fm.envelopeHash.empty() && fm == fr);
    CHECK(fm.operation == "merge" && fm.parents == 2 && fm.decision == "promote" && fm.secondParentHash == h.candidateHash);
    return 0;
}

// MG-4112 FR-011: main has a plan and the candidate another one; the refused song.promote says that plans are never merged.
int checkPromoteConflict() {
    std::fprintf(stderr, "r6_mcp_promote_merge_check: checkPromoteConflict\n");
    std::fflush(stderr);
    Harness h(Fixture::Empty, true);
    CHECK(h.built);
    const auto plan = [](int tempo) {
        return "MGL 1\nCOMPOSITION \"Plan\"\nPPQ 96\nTEMPO " + std::to_string(tempo) +
               "\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
               "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";
    };
    auto person = ws::DocumentBridge::attach(*h.svc, "main").take();
    CHECK(ws::compilePlan(person, {plan(100), 3, person.token(), "plan A"}).ok());
    CHECK(h.svc->createBranch("other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    auto other = ws::DocumentBridge::attach(*h.svc, "other").take();
    CHECK(ws::compilePlan(other, {plan(120), 3, other.token(), "plan B"}).ok());
    auto base = h.svc->snapshot("main");
    CHECK(base.ok());
    auto saved = ws::saveCandidate(*h.svc, base.value(), "assistant/plan", other.head().envelope, "assistant", "another plan");
    CHECK(saved.ok());
    const std::string head = h.mainHead();
    Json a = Json::object();
    a["candidate_revision"] = Json(saved->revision.str());
    a["candidate_hash"] = Json(saved->hash);
    a["into"] = Json("main");
    a["base_revision"] = Json(h.mainToken());
    a["apply"] = Json(true);
    const Json refused = h.call("song.promote", a);
    CHECK(refusedWith(refused, "ws.merge.conflicts"));
    CHECK(refusedWith(refused, "Plans are never merged; the target keeps its plan."));
    CHECK(h.mainHead() == head);
    return 0;
}

// MG-1634 backlog.cap_0254.ac01_promote_refuses_stale_revision: a promote previewed before the person edited main is
// refused as stale through the assistant's tool, as is a base of another branch and a missing base; nothing is written;
// the promote with main's new base then works.
int checkStalePromote() {
    std::fprintf(stderr, "r6_mcp_promote_merge_check: checkStalePromote\n");
    std::fflush(stderr);
    Harness h(Fixture::Candidate, true);
    CHECK(h.built && !h.candidateRev.empty());
    auto args = [&](std::optional<std::string> base, bool apply) {
        Json a = Json::object();
        a["candidate_revision"] = Json(h.candidateRev);
        a["candidate_hash"] = Json(h.candidateHash);
        a["into"] = Json("main");
        if (base) a["base_revision"] = Json(*base);
        if (apply) a["apply"] = Json(true);
        return a;
    };
    CHECK(!isError(h.call("song.promote", args(std::nullopt, false))));
    const std::string t0 = h.mainToken();
    CHECK(commitScore(*h.svc, "main", song(0, 3, 0, false)));  // the person's edit after the preview
    const std::string head = h.mainHead();
    const std::size_t count = h.revisionCount();
    CHECK(refusedWith(h.call("song.promote", args(t0, true)), "ws.service.stale"));
    CHECK(h.mainHead() == head && h.revisionCount() == count);
    const std::string ideaToken = h.svc->snapshot("idea").take().token.str();
    CHECK(refusedWith(h.call("song.promote", args(ideaToken, true)), "ws.service.stale"));
    CHECK(h.mainHead() == head && h.revisionCount() == count);
    CHECK(refusedWith(h.call("song.promote", args(std::nullopt, true)), "mcp.song.base_required"));
    CHECK(h.mainHead() == head && h.revisionCount() == count);
    auto ap = h.call("song.promote", args(h.mainToken(), true));
    CHECK(!isError(ap));
    CHECK(h.mainHead() != head && h.revisionCount() == count + 1);
    CHECK(ap["result"]["structuredContent"]["result"]["revision"].asString() == h.mainHead());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_mcp_promote_merge_check, int argc, char** argv) {
    if (argc > 1) {
        if (std::string(argv[1]) != "stale_promote") {
            std::fprintf(stderr, "usage: r6_mcp_promote_merge_check [stale_promote]\n");
            return 2;
        }
        if (int r = checkStalePromote()) return r;
        std::printf("r6_mcp_promote_merge_check: OK (stale_promote)\n");
        return 0;
    }
    if (int r = checkNoGrant()) return r;
    if (int r = checkMergeGranted()) return r;
    if (int r = checkConflicts()) return r;
    if (int r = checkPromote()) return r;
    if (int r = checkPromoteConflict()) return r;
    if (int r = checkStalePromote()) return r;
    std::printf("r6_mcp_promote_merge_check: OK\n");
    return 0;
}
