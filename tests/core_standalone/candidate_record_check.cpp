// MG-3578: candidate records. Keep and read back by hash, equal hashes for equal inputs, edit (child), discard, approve
// once, sibling, stale and altered refusals, exact undo. Written for the pinned gate after MG-3570..3584; not run before
// it (BUILD-1000).
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/candidate_record.h"
#include "midigenesis/generators/edit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
constexpr Tick kBar = 1920;

// MG-3579 F2: reserve, then confirm as after a successful commit.
Result<Composition> approveNow(edit::CandidateStore& s, const std::string& id, const Composition& cur, const std::string& tok,
                               const std::string& who, const std::string& label) {
    auto r = s.reserve(id, cur, tok, who, label);
    if (r) (void)s.confirm(id);
    return r;
}

Composition song() {
    Composition c;
    c.title = "candidate records";
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0;
    for (int beat = 0; beat < 16; ++beat) {
        Note n; n.id = c.allocateId(); n.start = beat * 480; n.duration = 400; n.pitch = 64 + beat % 5; n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks = {lead};
    return c;
}

// The lead's notes in bar 2 moved up `semitones` (a scoped change).
Composition raised(const Composition& base, int semitones) {
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= kBar && n.start < 2 * kBar) n.pitch += semitones;
    return r;
}

edit::CandidateDetails details(std::string tool, std::uint64_t seed) {
    edit::CandidateDetails d;
    d.tool = std::move(tool);
    d.toolVersion = 2;
    d.parameters = {{"strength", "0.5"}, {"bars", "2"}};
    d.seed = seed;
    return d;
}

edit::RegenScope scopeOf(const Composition& c) {
    edit::RegenScope s;
    s.tracks = {c.tracks[0].id};
    s.begin = kBar;
    s.end = 2 * kBar;
    return s;
}

int run() {
    const Composition base = song();
    const std::string token = "rev-7";
    auto p = edit::makeScopedProposal(base, token, raised(base, 2), scopeOf(base));
    CHECK(p.ok());

    // US1: kept, read back by hash, equal inputs give equal hashes.
    edit::CandidateStore store;
    auto id = store.keep(p.value(), details("generator.apply", 41));
    CHECK(id.ok());
    const edit::CandidateRecord* r = store.find(id.value());
    CHECK(r != nullptr);
    CHECK(r->id == id.value() && r->id == edit::recordHash(*r));
    CHECK(r->details.tool == "generator.apply" && r->details.toolVersion == 2 && r->details.seed == 41);
    CHECK(r->details.parameters.at("bars") == "2" && r->details.parentIds.empty());
    CHECK(r->baseToken == token && r->baseHash == edit::canonicalEventHash(base));
    CHECK(r->resultHash == edit::canonicalEventHash(p.value().result));
    CHECK(r->scope == scopeOf(base));
    CHECK(r->added.size() == 4 && r->removed.size() == 4);  // four notes of bar 2 changed pitch
    CHECK(!r->approval.approved);
    CHECK(edit::recordText(*r).find("tool generator.apply") != std::string::npos);
    edit::CandidateStore other;
    auto same = other.keep(p.value(), details("generator.apply", 41));
    CHECK(same.ok() && same.value() == id.value());
    CHECK(CODE(store.keep(p.value(), details("generator.apply", 41)), "candidate.duplicate"));
    CHECK(other.keep(p.value(), details("generator.apply", 42)).value() != id.value());  // the seed enters the hash
    edit::ScopedProposal none = p.value();
    none.result = base;
    CHECK(CODE(store.keep(none, details("generator.apply", 1)), "candidate.unchanged"));

    // US2: edit makes children; discard rules.
    auto childA = store.edit(id.value(), raised(base, 3), details("edit.apply", 0));
    auto childB = store.edit(id.value(), raised(base, 5), details("edit.apply", 0));
    CHECK(childA.ok() && childB.ok());
    CHECK(store.find(childA.value())->details.parentIds == std::vector<std::string>{id.value()});
    CHECK(store.find(childA.value())->baseToken == token);
    CHECK(store.find(id.value())->resultHash == edit::canonicalEventHash(p.value().result));  // parent unchanged
    CHECK(CODE(store.edit("nope", base, details("edit.apply", 0)), "candidate.unknown"));
    auto childC = store.edit(id.value(), raised(base, 7), details("edit.apply", 0));
    CHECK(childC.ok());
    CHECK(store.discard(childC.value()).ok());
    CHECK(store.find(childC.value()) == nullptr);
    CHECK(CODE(store.discard(childC.value()), "candidate.unknown"));

    // US3: stale first (the song moved on), then approve once.
    Composition edited = base;
    edited.tracks[0].notes[0].velocity = 33;
    CHECK(CODE(approveNow(store, childA.value(), edited, token, "person", "Use edit"), "candidate.stale"));
    CHECK(CODE(approveNow(store, childA.value(), base, "rev-8", "person", "Use edit"), "candidate.stale"));
    CHECK(!store.find(childA.value())->approval.approved);  // a refusal changes nothing
    auto applied = approveNow(store, childA.value(), base, token, "person", "Use edit");
    CHECK(applied.ok());
    CHECK(edit::canonicalEventHash(applied.value()) == edit::canonicalEventHash(raised(base, 3)));
    CHECK(store.find(childA.value())->approval.approved && store.find(childA.value())->approval.approver == "person");
    CHECK(store.find(childA.value())->id == childA.value());  // approval does not change the id
    CHECK(CODE(approveNow(store, childA.value(), base, token, "person", "again"), "candidate.applied"));
    CHECK(CODE(approveNow(store, childB.value(), base, token, "person", "Use other"), "candidate.sibling_approved"));
    CHECK(CODE(store.discard(childA.value()), "candidate.approved"));

    // Exact undo, refused once the song moved on or after it was undone.
    Composition later = applied.value();
    later.tracks[0].notes[0].velocity = 12;
    CHECK(CODE(store.undo(childA.value(), later), "candidate.stale"));
    auto back = store.undo(childA.value(), applied.value());
    CHECK(back.ok());
    CHECK(edit::canonicalEventHash(back.value()) == edit::canonicalEventHash(base));
    CHECK(CODE(store.undo(childA.value(), back.value()), "candidate.stale"));
    CHECK(CODE(store.undo(childB.value(), applied.value()), "candidate.stale"));  // never approved
    CHECK(CODE(store.undo("nope", base), "candidate.unknown"));

    // Altered: a candidate brought back with a result that no longer matches its record.
    edit::CandidateRecord copy = *store.find(id.value());
    edit::CandidateStore loaded;
    CHECK(loaded.adopt(copy, base, raised(base, 9)).ok());
    CHECK(CODE(approveNow(loaded, copy.id, base, token, "person", "load"), "candidate.altered"));
    CHECK(CODE(loaded.adopt(copy, base, raised(base, 2)), "candidate.duplicate"));
    edit::CandidateRecord forged = copy;
    forged.details.seed = 999;  // the id no longer matches the record
    edit::CandidateStore loaded2;
    CHECK(loaded2.adopt(forged, base, raised(base, 2)).ok());
    CHECK(CODE(approveNow(loaded2, forged.id, base, token, "person", "load"), "candidate.altered"));
    edit::CandidateStore loaded3;
    CHECK(loaded3.adopt(copy, base, raised(base, 2)).ok());
    CHECK(approveNow(loaded3, copy.id, base, token, "person", "load").ok());  // an unaltered copy applies
    CHECK(CODE(approveNow(store, "nope", base, token, "person", "x"), "candidate.unknown"));
    return 0;
}

// MG-3579 F2: approval is reserved, then confirmed after the commit; a failed commit releases it; undo clears it.
int twoStep() {
    const Composition base = song();
    const std::string token = "rev-1";
    auto p = edit::makeScopedProposal(base, token, raised(base, 2), scopeOf(base));
    CHECK(p.ok());
    edit::CandidateStore store;
    auto root = store.keep(p.value(), details("generator.apply", 1));
    CHECK(root.ok());
    auto a = store.edit(root.value(), raised(base, 3), details("edit.apply", 0));
    auto b = store.edit(root.value(), raised(base, 4), details("edit.apply", 0));
    CHECK(a.ok() && b.ok());

    // Reserved: not yet approved; the same candidate and its siblings wait; a failed commit releases it.
    auto got = store.reserve(a.value(), base, token, "person", "Use A");
    CHECK(got.ok());
    CHECK(edit::canonicalEventHash(got.value()) == edit::canonicalEventHash(raised(base, 3)));
    CHECK(!store.find(a.value())->approval.approved);
    CHECK(CODE(store.reserve(a.value(), base, token, "person", "again"), "candidate.reserved"));
    CHECK(CODE(store.reserve(b.value(), base, token, "person", "Use B"), "candidate.sibling_approved"));
    CHECK(CODE(store.discard(a.value()), "candidate.approved"));
    CHECK(store.release(a.value()).ok());  // the commit failed
    CHECK(!store.find(a.value())->approval.approved);
    CHECK(CODE(store.release(a.value()), "candidate.not_reserved"));
    CHECK(CODE(store.confirm(a.value()), "candidate.not_reserved"));
    CHECK(CODE(store.confirm("nope"), "candidate.unknown"));

    // Reserved again, committed, confirmed.
    CHECK(store.reserve(a.value(), base, token, "person", "Use A").ok());
    CHECK(store.confirm(a.value()).ok());
    CHECK(store.find(a.value())->approval.approved && store.find(a.value())->approval.label == "Use A");
    CHECK(CODE(store.reserve(b.value(), base, token, "person", "Use B"), "candidate.sibling_approved"));

    // Undo clears the approval: the candidate and its sibling can be used again on the restored song.
    auto back = store.undo(a.value(), raised(base, 3));
    CHECK(back.ok());
    CHECK(!store.find(a.value())->approval.approved);
    CHECK(store.reserve(b.value(), back.value(), token, "person", "Use B").ok());
    CHECK(store.confirm(b.value()).ok());
    return 0;
}

// MG-3579 F3b: edit and adopt apply the scope and lock check of makeScopedProposal against the parent's or record's scope.
int scopeChecked() {
    Composition base = song();
    base.tracks[0].notes[5].locked = true;  // starts at 2400, inside bar 2
    const std::string token = "rev-1";
    Composition ok = raised(base, 2);
    ok.tracks[0].notes[5] = base.tracks[0].notes[5];  // the locked note stays
    auto p = edit::makeScopedProposal(base, token, ok, scopeOf(base));
    CHECK(p.ok());
    edit::CandidateStore store;
    auto root = store.keep(p.value(), details("generator.apply", 2));
    CHECK(root.ok());

    Composition outside = ok;
    outside.tracks[0].notes[0].pitch += 1;  // bar 1: outside the parent's scope
    CHECK(CODE(store.edit(root.value(), outside, details("edit.apply", 0)), "regen.outside_scope"));
    Composition unlocked = ok;
    unlocked.tracks[0].notes[5].pitch += 1;  // the locked note changed
    CHECK(CODE(store.edit(root.value(), unlocked, details("edit.apply", 0)), "regen.lock_violation"));
    CHECK(store.size() == 1);

    edit::CandidateRecord rec = *store.find(root.value());
    edit::CandidateStore other;
    CHECK(CODE(other.adopt(rec, base, outside), "regen.outside_scope"));
    CHECK(CODE(other.adopt(rec, base, unlocked), "regen.lock_violation"));
    CHECK(other.size() == 0);
    CHECK(other.adopt(rec, base, ok).ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN(candidate_record_core_check) {
    if (int r = run()) return r;
    if (int r = twoStep()) return r;
    if (int r = scopeChecked()) return r;
    std::printf("candidate_record_check: OK\n");
    return 0;
}
