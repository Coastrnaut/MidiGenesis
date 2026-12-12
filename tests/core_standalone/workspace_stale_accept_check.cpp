// MG-1239 Qt-free check core.workspace_stale_accept: with the "accept if disjoint" option a scoped proposal whose head
// moved is placed onto the head and committed when only unrelated music moved (with a semantic_check record); it is
// refused naming the changed bars when its read context or its own scope moved, and refused with the MG-745 finding
// when the placed version adds a register collision on the head. The default acceptance keeps its whole-head refusal.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/scoped_accept.h"
#include "midigenesis/workspace/stale_proposal.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::Tick;
using mg::Result;
using mg::StableId;

constexpr int kBars = 16;
const int kRoots[] = {0, 9, 5, 7};

mg::ChordEvent chord(const Composition& c, int bar, const std::string& sym, int root) {
    mg::ChordEvent e;
    e.start = c.timeMap.barToTick(bar);
    e.duration = c.timeMap.ticksPerBar(bar);
    e.symbol = sym;
    e.root = root;
    e.pitchClasses = {root % 12, (root + 4) % 12, (root + 7) % 12};
    return e;
}

// bass (track 0), drums (track 1), lead (track 2, one held note per bar at pitch 72).
Composition song() {
    Composition c;
    c.title = "Stale";
    c.timeMap = mg::TimeMap(480);
    c.sections = {mg::Section{"A", "verse", 0, 8, 0.5, 0.5, false}, mg::Section{"B", "chorus", 8, 8, 0.5, 0.5, false}};
    const char* syms[] = {"C", "Am", "F", "G"};
    for (int b = 0; b < kBars; ++b) c.chords.push_back(chord(c, b, syms[b % 4], kRoots[b % 4]));
    mg::Track bass, drums, lead;
    bass.id = c.allocateId();
    bass.name = "bass";
    bass.role = mg::TrackRole::Bass;
    drums.id = c.allocateId();
    drums.name = "drums";
    drums.role = mg::TrackRole::Drums;
    drums.channel = 9;
    lead.id = c.allocateId();
    lead.name = "lead";
    lead.role = mg::TrackRole::Lead;
    lead.channel = 1;
    for (int b = 0; b < kBars; ++b) {
        const Tick t = c.timeMap.barToTick(b);
        bass.notes.push_back(mg::Note{c.allocateId(), t, 960, 36 + kRoots[b % 4], 90});
        drums.notes.push_back(mg::Note{c.allocateId(), t, 120, 36, 100});
        lead.notes.push_back(mg::Note{c.allocateId(), t, 1920, 72, 80});
    }
    c.tracks = {bass, drums, lead};
    return c;
}

Result<CommitResult> put(WorkspaceService& svc, const Composition& score, const char* why) {
    auto head = svc.snapshot("main");
    if (!head) return head.error();
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head->token.str();
    r.proposed = head->envelope;
    r.proposed.score = score;
    r.proposed.locks = mg::orch::lockSummaryOf(score);
    r.kind = ChangeKind::ManualEdit;
    r.reason = why;
    return svc.commit(r, Actor::user());
}

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    mg::edit::ScopedProposal proposal;
    ProposalContext ctx;
    bool ok = false;
    Fixture() {
        svc.emplace(WorkspaceService::create(store, "stale").take());
        if (!put(*svc, song(), "song").ok()) return;
        auto snap = svc->snapshot("main");
        const Composition& base = snap->envelope.score;
        Composition result = base;
        const Tick begin = base.timeMap.barToTick(8), end = base.timeMap.barToTick(kBars);
        for (auto& n : result.tracks[0].notes)
            if (n.start >= begin && n.start < end) n.pitch += 12;  // the bass an octave up in bars 9-16
        auto p = mg::edit::makeScopedProposal(base, snap->token.str(), result,
                                              mg::edit::RegenScope{{base.tracks[0].id}, begin, end});
        if (!p) {
            std::fprintf(stderr, "proposal refused: %s\n", p.error().message.c_str());
            return;
        }
        proposal = p.value();
        ctx = contextOf(snap.value(), proposal);
        ok = true;
    }
    Composition head() { return svc->snapshot("main")->envelope.score; }
    std::size_t versions() { return svc->history("main", 100).value().size(); }
};

int checkDisjointAccepted() {  // AC-1
    Fixture f;
    CHECK(f.ok);
    Composition next = f.head();
    for (int b = 0; b < 8; ++b) next.tracks[1].notes[b].velocity = 70;  // drums bars 1-8 only
    CHECK(put(*f.svc, next, "drums bars 1-8").ok());
    const std::string headRev = f.svc->snapshot("main")->revision.id.str();
    CHECK(CODE(acceptScopedProposal(*f.svc, f.proposal, "main", Actor::user()), "ws.service.stale"));  // default kept
    const std::size_t before = f.versions();
    auto res = acceptIfDisjoint(*f.svc, f.proposal, f.ctx, "main", Actor::user());
    if (!res) std::fprintf(stderr, "refused: %s %s\n", res.error().code.c_str(), res.error().message.c_str());
    CHECK(res.ok() && res->placed);
    CHECK(f.versions() == before + 1);
    CHECK(res->check.status == "passed" && res->check.findings == 0 && res->check.headRevision == headRev &&
          res->check.baseRevision == f.ctx.baseRevision.str());
    const mg::Json j = semanticCheckJson(res->check);
    CHECK(j.contains("status") && j["status"].asString() == "passed" && j["head_revision"].asString() == headRev);
    const Composition now = f.head();
    for (int b = 0; b < kBars; ++b) {
        const auto& bn = now.tracks[0].notes[static_cast<std::size_t>(b)];
        CHECK(bn.pitch == 36 + kRoots[b % 4] + (b >= 8 ? 12 : 0));                       // proposal's bass in 9-16
        CHECK(now.tracks[1].notes[static_cast<std::size_t>(b)].velocity == (b < 8 ? 70 : 100));  // head's drums
    }

    // Unmoved head: plain acceptance, nothing placed.
    Fixture g;
    CHECK(g.ok);
    auto plain = acceptIfDisjoint(*g.svc, g.proposal, g.ctx, "main", Actor::user());
    CHECK(plain.ok() && !plain->placed && plain->check.status == "not_needed");
    return 0;
}

int checkContextRefused() {  // AC-2
    Fixture f;
    CHECK(f.ok);
    Composition next = f.head();
    for (int b = 8; b < 12; ++b) next.chords[static_cast<std::size_t>(b)] = chord(next, b, "Bb", 10);
    CHECK(put(*f.svc, next, "chords bars 9-12").ok());
    const std::size_t before = f.versions();
    auto res = acceptIfDisjoint(*f.svc, f.proposal, f.ctx, "main", Actor::user());
    CHECK(CODE(res, "ws.proposal.context_stale"));
    CHECK(res.error().message.find("chords bars 9-12") != std::string::npos);
    CHECK(f.versions() == before);

    Fixture g;  // the bass itself changed inside the scope
    CHECK(g.ok);
    Composition own = g.head();
    own.tracks[0].notes[13].velocity = 50;
    CHECK(put(*g.svc, own, "bass bar 14").ok());
    auto scoped = acceptIfDisjoint(*g.svc, g.proposal, g.ctx, "main", Actor::user());
    CHECK(CODE(scoped, "ws.proposal.context_stale"));
    CHECK(scoped.error().message.find("scope T" + std::to_string(own.tracks[0].id) + " bars 14") != std::string::npos);
    return 0;
}

int checkSemanticRefused() {  // AC-3
    Fixture f;
    CHECK(f.ok);
    Composition next = f.head();
    for (int b = 8; b < kBars; ++b) next.tracks[2].notes[static_cast<std::size_t>(b)].pitch = 50;  // lead down
    CHECK(put(*f.svc, next, "lead lower in bars 9-16").ok());
    const std::size_t before = f.versions();
    auto res = acceptIfDisjoint(*f.svc, f.proposal, f.ctx, "main", Actor::user());
    CHECK(CODE(res, "ws.proposal.semantic"));
    CHECK(res.error().message.find("register_collision") != std::string::npos);
    CHECK(res.error().message.find("bass") != std::string::npos && res.error().message.find("lead") != std::string::npos);
    CHECK(f.versions() == before);
    return 0;
}

int checkBase() {
    Fixture f;
    CHECK(f.ok);
    ProposalContext other = f.ctx;
    other.baseToken = "w1-1-0000";
    CHECK(CODE(acceptIfDisjoint(*f.svc, f.proposal, other, "main", Actor::user()), "ws.proposal.base"));
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_stale_accept_check) {
    if (checkDisjointAccepted() || checkContextRefused() || checkSemanticRefused() || checkBase()) return 1;
    std::puts("workspace_stale_accept_check: OK");
    return 0;
}
