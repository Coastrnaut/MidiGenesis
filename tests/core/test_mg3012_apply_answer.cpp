// MG-3012 acceptance (backlog.mg3012.ac01_reason_shown_nothing_applied): the proposal screen asks whether a kept candidate
// can be applied before the person presses Apply. When it cannot, the answer carries the code Apply refuses with and a
// plain reason, and asking stores and holds nothing (same head, same events, candidate still open). Memory store only;
// no files, no provider.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/generators/candidate_record.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::printf("mg3012_apply_answer: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "apply answer";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    for (int beat = 0; beat < 16; ++beat) {
        Note n;
        n.id = c.allocateId();
        n.start = beat * 480;
        n.duration = 400;
        n.pitch = 64 + beat % 5;
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks = {lead};
    return c;
}

Composition raised(const Composition& base, int semitones) {
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= kBar && n.start < 2 * kBar) n.pitch += semitones;
    return r;
}

edit::RegenScope scopeOf(const Composition& c) {
    edit::RegenScope s;
    s.tracks = {c.tracks[0].id};
    s.begin = kBar;
    s.end = 2 * kBar;
    return s;
}

edit::CandidateDetails details(std::uint64_t seed) {
    edit::CandidateDetails d;
    d.tool = "generator.apply";
    d.parameters = {{"bars", "2"}};
    d.seed = seed;
    return d;
}

edit::ScopedProposal proposal(ws::WorkspaceService& svc, int semitones) {
    auto head = svc.snapshot("main").value();
    const Composition& base = head.envelope.score;
    return edit::makeScopedProposal(base, head.token.str(), raised(base, semitones), scopeOf(base)).value();
}

struct World {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
};

// What asking must leave alone: the head token, the number of stored events and the candidate's state.
struct Seen {
    std::string token;
    std::size_t events = 0;
};
Seen seen(World& w) {
    return {w.svc->snapshot("main").value().token.str(), w.store.read().value()->events(10000).value().size()};
}

bool same(World& w, const Seen& before) {
    const Seen now = seen(w);
    return now.token == before.token && now.events == before.events;
}

// The answer is "cannot apply" with `code` and a reason, nothing changed, Apply refuses with the same code.
bool refused(World& w, orch::CandidateFlow& fl, const std::string& id, const ws::Actor& actor, const char* code) {
    const Seen before = seen(w);
    auto a = fl.applyCheck(id, actor);
    if (!a.ok() || a->applicable || a->code != code || a->reason.empty()) {
        std::printf("answer for %s: %s %s\n", code, a.ok() ? a->code.c_str() : a.error().code.c_str(), a.ok() ? a->reason.c_str() : "");
        return false;
    }
    auto again = fl.applyCheck(id, actor);  // asking twice gives the same answer
    if (!again.ok() || again->code != a->code) return false;
    if (!same(w, before)) return false;
    if (const auto* c = fl.find(id); c && c->state == orch::CandidateState::Reserved) return false;
    auto applied = fl.apply(id, actor, "try");
    return !applied.ok() && applied.error().code == code && same(w, before);
}

int run() {
    World w;
    w.svc.emplace(ws::WorkspaceService::create(w.store, "answer").value());
    {
        auto head = w.svc->snapshot("main").value();
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song()).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
        CHECK(w.svc->commit(req, ws::Actor::user()).ok());
    }
    auto flow = orch::CandidateFlow::open(*w.svc, "main");
    CHECK(flow.ok());
    auto& fl = flow.value();
    auto a = fl.keep(proposal(*w.svc, 2), details(7), orch::CandidateSource::Tool);
    auto b = fl.keep(proposal(*w.svc, 3), details(8), orch::CandidateSource::Tool);
    CHECK(a.ok() && b.ok());

    // SC-003: an applicable candidate answers yes, holds nothing, then applies once.
    {
        const Seen before = seen(w);
        auto yes = fl.applyCheck(a.value(), ws::Actor::user());
        CHECK(yes.ok() && yes->applicable && yes->code.empty() && yes->reason.empty());
        CHECK(same(w, before));
        CHECK(fl.find(a.value())->state == orch::CandidateState::Open);
    }
    // US2: only the person applies.
    CHECK(refused(w, fl, b.value(), ws::Actor::agent("harmony"), "candidate.person_only"));
    CHECK(refused(w, fl, b.value(), ws::Actor::system(), "candidate.person_only"));
    // Unknown id.
    CHECK(refused(w, fl, "cand-none", ws::Actor::user(), "candidate.unknown"));
    CHECK(fl.apply(a.value(), ws::Actor::user(), "a").ok());
    // Already applied.
    CHECK(refused(w, fl, a.value(), ws::Actor::user(), "candidate.applied"));
    // The song changed since b was made.
    CHECK(refused(w, fl, b.value(), ws::Actor::user(), "candidate.stale"));
    // A sibling already approved (two edits of one parent made on the current version).
    auto root = fl.keep(proposal(*w.svc, 5), details(11), orch::CandidateSource::Tool);
    CHECK(root.ok());
    const Composition rootBase = *fl.baseOf(root.value());
    auto c1 = fl.keepEdit(root.value(), raised(rootBase, 6), details(12), orch::CandidateSource::Tool);
    auto c2 = fl.keepEdit(root.value(), raised(rootBase, 7), details(13), orch::CandidateSource::Tool);
    CHECK(c1.ok() && c2.ok());
    CHECK(fl.apply(c1.value(), ws::Actor::user(), "c1").ok());
    CHECK(refused(w, fl, c2.value(), ws::Actor::user(), "candidate.sibling_approved"));
    // The store's check holds nothing either.
    auto head = w.svc->snapshot("main").value();
    CHECK(!fl.store().check(b.value(), head.envelope.score, head.token.str()).ok());
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg3012_apply_answer) {
    if (run()) return 1;
    std::printf("mg3012_apply_answer ac01: OK\n");
    return 0;
}
