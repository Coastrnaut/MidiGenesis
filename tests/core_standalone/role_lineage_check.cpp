// MG-2464 (backlog.r8_191.ac01, backlog.r8_191.ac02): role tool lineage, missing operations and the song binding.
// ac01: each staged song.propose names exactly the tracks its candidate edits (changed, added), in track order, by its
// proposal id; a record without lineage reads as not recorded; a locked track is refused with nothing staged. The refused
// tool names of a role are reported with their reason (not_in_role_set, inadmissible, unknown) and counts, and the role's
// offered set is unchanged. ac02: a run is bound to one song: another song's version is refused with
// mcp.roletools.song_mismatch and nothing staged, and three runs on song A leave song B's head, token and branches
// byte-identical. Planted faults F1-F3. Planted workspaces only: no provider is called.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kRole = "harmony_specialist";

Composition song(const std::string& title) {
    Composition c;
    c.title = title;
    for (const char* name : {"Bass", "Lead", "Keys"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = std::string(name) == "Bass" ? TrackRole::Bass : std::string(name) == "Lead" ? TrackRole::Lead : TrackRole::Pad;
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = 48 + i + static_cast<int>(c.tracks.size()) * 12;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    explicit Song(const std::string& title) {
        svc.emplace(ws::WorkspaceService::create(store, title).take());
        auto head = svc->snapshot("main").take();
        ws::ChangeRequest q{"main", head.token.str(), ws::envelopeFromScore(song(title)).value(), ws::ChangeKind::ManualEdit, "seed", "song", {}};
        check(svc->commit(q, ws::Actor::user()).ok(), "seed " + title);
    }
    ws::Snapshot head() { return svc->snapshot("main").take(); }
    std::string state() {
        std::string s = head().token.str();
        for (const auto& b : svc->branches().value()) s += "|" + b.name + ":" + (b.head ? b.head->str() : std::string());
        return s;
    }
};

const ai::ClientTool* find(const std::vector<ai::ClientTool>& tools, const std::string& name) {
    for (const auto& t : tools)
        if (t.definition.name == name) return &t;
    return nullptr;
}

Json proposeInput(const std::string& token, const Composition& c) {
    Json j = Json::object();
    j["base_revision"] = token;
    j["score"] = toJson(c).dump();
    j["reason"] = "test change";
    return j;
}

// Runs one propose through the role's tools on `a`; returns the run.
mcp::RoleToolRun proposeOn(const mcp::ToolRegistry& registry, ws::WorkspaceService& a, const Json& input, ai::ToolOutcome* outcome = nullptr) {
    mcp::RoleToolRun run;
    auto tools = mcp::buildRoleClientTools(registry, kRole, a, run);
    check(tools.ok(), "tools built");
    if (!tools.ok()) return run;
    const ai::ClientTool* propose = find(tools.value(), "song_propose");
    check(propose != nullptr, "song_propose offered");
    if (!propose) return run;
    auto out = propose->handler(input);
    if (outcome) *outcome = out;
    return run;
}

std::string names(const mcp::ProposalLineage& l) {
    std::string s;
    for (const auto& t : l.tracks) s += (s.empty() ? "" : ",") + t.name + ":" + t.change;
    return s;
}

// Oracle for F1: a lineage names exactly the tracks the candidate changes.
bool lineageHolds(const mcp::ProposalLineage& l, const std::string& want) { return l.recorded && names(l) == want; }

void ac01() {
    const auto registry = mcp::inAppRegistry();
    // One track.
    {
        Song a("A");
        Composition c = a.head().envelope.score;
        c.tracks[0].notes[0].pitch += 2;
        ai::ToolOutcome out;
        auto run = proposeOn(registry, *a.svc, proposeInput(a.head().token.str(), c), &out);
        check(out.ok, "one-track proposal staged: " + out.content.substr(0, 200));
        check(run.proposals.size() == 1, "one proposal");
        if (run.proposals.size() == 1) {
            const auto& l = run.proposals[0].lineage;
            check(lineageHolds(l, "Bass:changed"), "one-track lineage: " + names(l));
            check(l.proposal == run.proposals[0].candidateRevision && l.tool == "song.propose" && l.callIndex == 0 && !l.noop,
                  "lineage is named by the proposal id and call");
            // F1: lineage removed is caught.
            mcp::ProposalLineage removed;
            check(!lineageHolds(removed, "Bass:changed"), "F1 caught: lineage removed");
            const Json j = mcp::roleToolRunJson(run);
            const bool hasTrack = j["proposals"].asArray().size() == 1 && j["proposals"].asArray()[0]["lineage"]["tracks"].asArray().size() == 1;
            check(hasTrack && j["proposals"].asArray()[0]["lineage"]["tracks"].asArray()[0]["name"].asString() == "Bass" && j["missing_operations"].asArray().empty(),
                  "run JSON carries the lineage and an empty missing list");
            check(names(mcp::lineageFromJson(j["proposals"].asArray()[0]["lineage"])) == "Bass:changed", "lineage reads back");
        }
    }
    // Two tracks, in track order; an added track.
    {
        Song a("A");
        Composition c = a.head().envelope.score;
        c.tracks[1].notes[1].pitch += 1;
        c.tracks[0].notes[2].velocity = 70;
        Track extra;
        extra.id = c.allocateId();
        extra.name = "Strings";
        extra.role = TrackRole::Pad;
        c.tracks.push_back(extra);
        auto run = proposeOn(registry, *a.svc, proposeInput(a.head().token.str(), c));
        check(run.proposals.size() == 1 && lineageHolds(run.proposals[0].lineage, "Bass:changed,Lead:changed,Strings:added"),
              "two tracks in track order and an added track: " + (run.proposals.empty() ? std::string() : names(run.proposals[0].lineage)));
    }
    // No change: either refused or a no-op lineage.
    {
        Song a("A");
        ai::ToolOutcome out;
        auto run = proposeOn(registry, *a.svc, proposeInput(a.head().token.str(), a.head().envelope.score), &out);
        if (out.ok && run.proposals.size() == 1)
            check(run.proposals[0].lineage.noop && run.proposals[0].lineage.tracks.empty(), "a no-op proposal is marked noop");
        else
            check(run.proposals.empty(), "an unchanged score stages nothing");
    }
    // A record written before MG-2464.
    {
        const auto old = mcp::lineageFromJson(Json());
        check(!old.recorded && old.tracks.empty() && mcp::missingOperationsFromJson(Json()).empty(), "an old record reads as not recorded, []");
    }
    // A locked track: refused, nothing staged.
    {
        Song a("A");
        auto head = a.head();
        ws::ChangeRequest q;
        q.branch = "main";
        q.baseToken = head.token.str();
        q.proposed = head.envelope;
        q.proposed.score.tracks[0].locked = true;
        q.proposed.locks = orch::lockSummaryOf(q.proposed.score);
        q.kind = ws::ChangeKind::LockChange;
        q.reason = "keep the bass";
        check(a.svc->commit(q, ws::Actor::user()).ok(), "lock Bass");
        Composition c = a.head().envelope.score;
        c.tracks[0].notes[0].pitch += 2;
        ai::ToolOutcome out;
        auto run = proposeOn(registry, *a.svc, proposeInput(a.head().token.str(), c), &out);
        check(!out.ok && run.proposals.empty(), "a locked track is refused, nothing staged");
    }
    // Missing operations of a scripted loop log.
    {
        std::string inadmissible;
        for (const mcp::ToolSpec* spec : registry.tools())
            if (mcp::classifyTool(*spec) == mcp::ToolAdmission::Inadmissible) {
                inadmissible = mcp::providerToolName(spec->name);
                break;
            }
        const auto before = orch::roleToolNames("rhythm_specialist");
        ai::ToolLoopResult loop;
        auto refusedCall = [&](const std::string& name) {
            ai::ToolLoopEvent e;
            e.tool = name;
            e.executed = false;
            e.isError = true;
            e.note = "unknown tool refused";
            loop.log.push_back(e);
        };
        refusedCall("harmony_progression");
        if (!inadmissible.empty()) refusedCall(inadmissible);
        for (int i = 0; i < 3; ++i) refusedCall("make_it_better");
        ai::ToolLoopEvent ok;
        ok.tool = "song_summary";
        ok.executed = true;
        ok.note = "ok";
        loop.log.push_back(ok);
        const auto missing = mcp::missingOperations(registry, "rhythm_specialist", loop);
        auto reasonOf = [&](const std::string& n) {
            for (const auto& m : missing)
                if (m.tool == n) return m.reason + "/" + std::to_string(m.calls);
            return std::string("absent");
        };
        check(reasonOf("harmony_progression") == "not_in_role_set/1", "harmony_progression: not_in_role_set (" + reasonOf("harmony_progression") + ")");
        if (!inadmissible.empty()) check(reasonOf(inadmissible) == "inadmissible/1", inadmissible + ": inadmissible (" + reasonOf(inadmissible) + ")");
        else std::printf("note: the registry lists no inadmissible tool\n");
        check(reasonOf("make_it_better") == "unknown/3", "a nonexistent name three times: one entry, calls 3");
        check(reasonOf("song_summary") == "absent", "an executed call is not missing");
        check(orch::roleToolNames("rhythm_specialist") == before, "the role's offered set is unchanged");
        // F2: refused names dropped are caught.
        check(missing.size() == (inadmissible.empty() ? 2u : 3u), "F2: every refused name is reported");
        ai::ToolLoopResult clean;
        clean.log.push_back(ok);
        check(mcp::missingOperations(registry, "rhythm_specialist", clean).empty(), "a run without refusals reports none");
        ai::ToolLoopResult odd;
        ai::ToolLoopEvent e;
        e.tool = "bad name!";
        e.note = "unknown tool refused";
        odd.log.push_back(e);
        const auto esc = mcp::missingOperations(registry, "rhythm_specialist", odd);
        check(esc.size() == 1 && esc[0].tool == "bad\\x20name\\x21", "names outside the alphabet are escaped: " + (esc.empty() ? std::string() : esc[0].tool));
    }
}

void ac02() {
    const auto registry = mcp::inAppRegistry();
    Song a("A"), b("B");
    const std::string bBefore = b.state();
    for (int i = 0; i < 3; ++i) {
        Composition c = a.head().envelope.score;
        c.tracks[2].notes[0].pitch += 1 + i;
        auto run = proposeOn(registry, *a.svc, proposeInput(a.head().token.str(), c));
        check(run.proposals.size() == 1 && run.boundWorkspace == a.svc->info().id.str(), "run " + std::to_string(i) + " on A staged, bound to A");
        for (const auto& p : run.proposals) check(a.svc->snapshotAt(p.candidateRevision).ok() && !b.svc->snapshotAt(p.candidateRevision).ok(),
                                                  "the proposal names A's version only");
    }
    check(b.state() == bBefore, "song B's head, token and branches unchanged after 3 runs on A");
    // B's token in an A run: refused before anything is staged.
    {
        Composition c = a.head().envelope.score;
        c.tracks[0].notes[0].pitch += 5;
        const std::string aBefore = a.state();
        ai::ToolOutcome out;
        auto run = proposeOn(registry, *a.svc, proposeInput(b.head().token.str(), c), &out);
        check(!out.ok && out.content.find("mcp.roletools.song_mismatch") != std::string::npos && run.proposals.empty(),
              "another song's version is refused: " + out.content.substr(0, 160));
        check(a.state() == aBefore && b.state() == bBefore, "nothing staged in either song");
        // F3: a binding that ignored the song would have accepted it (the planted fault reaches the registry, which
        // refuses with another code or stages): the code above must be song_mismatch, not the registry's own refusal.
        check(out.content.rfind("mcp.roletools.song_mismatch", 0) == 0, "F3: the refusal is the binding's own");
    }
    // Two runs of the same profile on two songs keep separate proposal lists.
    {
        Composition ca = a.head().envelope.score;
        ca.tracks[1].notes[0].pitch += 1;
        Composition cb = b.head().envelope.score;
        cb.tracks[1].notes[0].pitch += 1;
        auto ra = proposeOn(registry, *a.svc, proposeInput(a.head().token.str(), ca));
        auto rb = proposeOn(registry, *b.svc, proposeInput(b.head().token.str(), cb));
        check(ra.proposals.size() == 1 && rb.proposals.size() == 1 && ra.proposals[0].candidateRevision != rb.proposals[0].candidateRevision,
              "separate proposal lists per song");
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(role_lineage_check, int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // a crash keeps the lines before it
    const std::string mode = argc > 1 ? argv[argc - 1] : "ac01";
    if (mode == "ac01") ac01();
    if (mode == "ac02") ac02();
    if (failures) {
        std::printf("role_lineage_check %s: %d failure(s)\n", mode.c_str(), failures);
        return 1;
    }
    std::printf("role_lineage_check %s: OK\n", mode.c_str());
    return 0;
}
