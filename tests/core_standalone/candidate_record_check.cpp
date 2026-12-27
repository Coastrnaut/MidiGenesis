// MG-3578: candidate records. Keep and read back by hash, equal hashes for equal inputs, edit (child), discard, approve
// once, sibling, stale and altered refusals, exact undo. Written for the pinned gate after MG-3570..3584; not run before
// it (BUILD-1000). MG-4132: the whole-song rule of Undo and the check before Apply (every kind named, the id counter left
// out), and today's record text for notes-only records (AC-4).
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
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

// MG-4132: a song with a section and a chord, so section and chord changes and their locks can be named.
Composition fuller() {
    Composition c = song();
    Section s;
    s.label = "A";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    c.sections = {s};
    ChordEvent ch;
    ch.start = 0;
    ch.duration = kBar;
    ch.symbol = "C";
    ch.roman = "I";
    ch.pitchClasses = {0, 4, 7};
    c.chords = {ch};
    return c;
}

using Change = void (*)(Composition&);
struct Kind {
    const char* name;
    Change change;
    const char* words;  // what songChanges names
};

const Kind kKinds[] = {
    {"notes", [](Composition& c) { c.tracks[0].notes[0].pitch += 1; }, "notes"},
    {"articulation", [](Composition& c) { c.tracks[0].notes[0].articulation = Articulation::Staccato; }, "articulation"},
    {"controller", [](Composition& c) { c.tracks[0].controls.push_back({0, ControlType::ControlChange, 64, 127}); }, "controllers"},
    {"bend", [](Composition& c) { c.tracks[0].controls.push_back({0, ControlType::PitchBend, 0, 2000}); }, "controllers"},
    {"tempo", [](Composition& c) { c.timeMap.setTempo(0, 97); }, "tempo or metre"},
    {"metre", [](Composition& c) { c.timeMap.setMeter(0, 3, 4); }, "tempo or metre"},
    {"key", [](Composition& c) { c.key.tonic = 2; }, "key"},
    {"section", [](Composition& c) { c.sections[0].bars = 8; }, "sections"},
    {"chord", [](Composition& c) { c.chords[0].symbol = "Am"; }, "chords"},
    {"track", [](Composition& c) { c.tracks[0].program = 5; }, "tracks"},
    {"track lock", [](Composition& c) { c.tracks[0].locked = true; }, "locks"},
    {"note lock", [](Composition& c) { c.tracks[0].notes[3].locked = true; }, "locks"},
    {"section lock", [](Composition& c) { c.sections[0].locked = true; }, "locks"},
    {"chord lock", [](Composition& c) { c.chords[0].locked = true; }, "locks"},
    {"region lock", [](Composition& c) { c.metadata[kRegionLocksKey] = "[]"; }, "locks"},
    {"other", [](Composition& c) { c.title = "renamed"; }, "other"},
};

// MG-4132 FR-001/FR-002: each kind alone is named; the id counter is not a change; several kinds keep the fixed order.
int wholeSong() {
    const Composition base = fuller();
    CHECK(edit::songChanges(base, base).empty());
    Composition ids = base;
    ids.nextId += 7;
    CHECK(edit::songChanges(base, ids).empty());
    for (const auto& k : kKinds) {
        Composition c = base;
        k.change(c);
        const std::string got = edit::songChangeText(edit::songChanges(base, c));
        if (got != k.words) std::fprintf(stderr, "kind %s: got '%s'\n", k.name, got.c_str());
        CHECK(got == k.words);
    }
    Composition two = base;
    two.timeMap.setTempo(0, 97);
    two.tracks[0].controls.push_back({0, ControlType::ControlChange, 1, 30});
    CHECK(edit::songChangeText(edit::songChanges(base, two)) == "controllers, tempo or metre");
    CHECK(edit::songContentHash(base) == edit::songContentHash(ids));  // the id counter is left out
    CHECK(edit::songContentHash(base) != edit::songContentHash(two));
    // MG-4133: the chart's stored text follows the musical change; alone it is still a change ("other")
    {
        Composition chartEdit = raised(base, 1);
        chartEdit.metadata["mgchart.source"] = "PAT lead\nM C5 4";
        chartEdit.metadata["mgchart.source_sha256"] = "00";
        CHECK(edit::songChangeText(edit::songChanges(base, chartEdit)) == "notes");
        Composition textOnly = base;
        textOnly.metadata["mgchart.source"] = "# a comment";
        CHECK(edit::songChangeText(edit::songChanges(base, textOnly)) == "other");
    }
    return 0;
}

// MG-4132 US1 (AC-1, AC-2): Undo after a later change of any kind is refused with candidate.stale naming the kind, and
// nothing changes; without a later change (or with only the id counter moved) Undo gives the exact base.
int undoSeesEveryChange() {
    for (const auto& k : kKinds) {
        const Composition base = fuller();
        const std::string token = "rev-1";
        auto p = edit::makeScopedProposal(base, token, raised(base, 2), scopeOf(base));
        CHECK(p.ok());
        edit::CandidateStore store;
        auto id = store.keep(p.value(), details("generator.apply", 3));
        CHECK(id.ok());
        auto applied = approveNow(store, id.value(), base, token, "person", "Use");
        CHECK(applied.ok());
        Composition later = applied.value();
        k.change(later);
        auto refused = store.undo(id.value(), later);
        CHECK(CODE(refused, "candidate.stale"));
        const std::string want = std::string("the song changed after Apply (") + k.words + "); nothing was changed";
        if (refused.error().message != want) std::fprintf(stderr, "undo %s: %s\n", k.name, refused.error().message.c_str());
        CHECK(refused.error().message == want);
        CHECK(store.find(id.value())->approval.approved);  // a refusal changes nothing
        Composition moved = applied.value();
        moved.nextId += 3;
        auto back = store.undo(id.value(), moved);
        CHECK(back.ok());
        CHECK(edit::songChanges(back.value(), base).empty());
    }
    // never applied: today's words
    const Composition base = fuller();
    auto p = edit::makeScopedProposal(base, "rev-1", raised(base, 2), scopeOf(base));
    edit::CandidateStore store;
    auto id = store.keep(p.value(), details("generator.apply", 4));
    auto open = store.undo(id.value(), p.value().result);
    CHECK(CODE(open, "candidate.stale"));
    CHECK(open.error().message == "the song is not at this candidate's result; nothing was changed");
    return 0;
}

// MG-4132 US2 (AC-3): the check before Apply uses the same rule against the base; a token-only change keeps today's words.
int applySameRule() {
    for (const auto& k : kKinds) {
        const Composition base = fuller();
        auto p = edit::makeScopedProposal(base, "rev-1", raised(base, 2), scopeOf(base));
        CHECK(p.ok());
        edit::CandidateStore store;
        auto id = store.keep(p.value(), details("generator.apply", 5));
        CHECK(id.ok());
        Composition moved = base;
        k.change(moved);
        const auto st = store.check(id.value(), moved, "rev-1");
        CHECK(!st.ok() && st.error().code == "candidate.stale");
        CHECK(st.error().message == std::string("the song changed after this candidate was made (") + k.words + "); nothing was changed");
        CHECK(CODE(store.reserve(id.value(), moved, "rev-1", "person", "x"), "candidate.stale"));
        CHECK(!store.isReserved(id.value()));
        Composition ids = base;
        ids.nextId += 2;
        CHECK(store.check(id.value(), ids, "rev-1").ok());
        const auto tok = store.check(id.value(), base, "rev-2");
        CHECK(!tok.ok() && tok.error().message == "the song changed after this candidate was made; nothing was changed");
    }
    return 0;
}

// MG-4132 US3 (AC-4): a notes-only record keeps today's record text (no result-content line) and its id is the hash of it.
int recordsKeptBefore() {
    const Composition base = song();
    auto p = edit::makeScopedProposal(base, "rev-7", raised(base, 2), scopeOf(base));
    CHECK(p.ok());
    edit::CandidateStore store;
    auto id = store.keep(p.value(), details("generator.apply", 41));
    CHECK(id.ok());
    const edit::CandidateRecord& r = *store.find(id.value());
    CHECK(r.resultContent.empty());
    std::string added, removed;
    for (auto x : r.added) added += (added.empty() ? "" : ",") + std::to_string(x);
    for (auto x : r.removed) removed += (removed.empty() ? "" : ",") + std::to_string(x);
    const std::string today = "candidate-record 1\nparents 0\ntool generator.apply\ntool-version 2\n"
                              "param 4:bars=1:2\nparam 8:strength=3:0.5\nseed 41\nbase-token rev-7\nbase-hash " +
                              r.baseHash + "\nresult-hash " + r.resultHash + "\nscope " + edit::regenScopeText(r.scope) +
                              "\nadded " + added + "\nremoved " + removed + "\n";
    if (edit::recordText(r) != today) std::fprintf(stderr, "record text:\n%s", edit::recordText(r).c_str());
    CHECK(edit::recordText(r) == today);
    CHECK(id.value() == sha256Hex(today));
    // a record brought back without the new field restores as before
    edit::CandidateRecord old = r;
    edit::CandidateStore reopened;
    CHECK(reopened.restore(old, base, p.value().result).ok());
    CHECK(reopened.find(old.id)->id == id.value() && reopened.find(old.id)->baseHash == r.baseHash &&
          reopened.find(old.id)->resultHash == r.resultHash);
    return 0;
}

}  // namespace

// MG-4133 US1/US2: a candidate that changes only a controller curve or only a bend is kept, with a whole-result hash and
// its own id; one that changes nothing but the id counter is refused as unchanged; a notes-only one keeps today's text.
edit::ScopedProposal proposalOf(const Composition& base, Composition result) {
    edit::ScopedProposal p;  // as the AI verb path builds it (VerbCheck::proposal)
    p.baseToken = "rev-1";
    p.base = base;
    p.result = std::move(result);
    p.scope = scopeOf(base);
    p.report.scope = p.scope;
    p.report.eventHash = edit::canonicalEventHash(p.result, p.scope.tracks);
    return p;
}

int keepsEveryChange() {
    const Composition base = song();
    Composition curve = base;
    curve.tracks[0].controls.push_back({kBar, ControlType::ControlChange, 11, 40});
    curve.tracks[0].controls.push_back({kBar + 480, ControlType::ControlChange, 11, 100});
    Composition bend = base;
    bend.tracks[0].controls.push_back({kBar, ControlType::PitchBend, 0, 2000});
    edit::CandidateStore store;
    auto c = store.keep(proposalOf(base, curve), details("ai.verb.section_edit", 1));
    if (!c.ok()) std::fprintf(stderr, "controller keep: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
    CHECK(c.ok());
    auto b = store.keep(proposalOf(base, bend), details("ai.verb.section_edit", 1));
    CHECK(b.ok());
    CHECK(c.value() != b.value());  // the notes are equal, the ids are not
    CHECK(!store.find(c.value())->resultContent.empty() && !store.find(b.value())->resultContent.empty());
    CHECK(edit::songChangeText(edit::songChanges(base, curve)) == "controllers");
    CHECK(edit::songChangeText(edit::songChanges(base, bend)) == "controllers");  // bends count as controllers
    Composition moved = base;
    moved.nextId += 5;
    auto none = store.keep(proposalOf(base, moved), details("ai.verb.section_edit", 1));
    CHECK(CODE(none, "candidate.unchanged"));
    CHECK(none.error().message == "this candidate changes nothing in the song; nothing was changed");
    auto notes = edit::makeScopedProposal(base, "rev-1", raised(base, 1), scopeOf(base));
    CHECK(notes.ok());
    auto n = store.keep(notes.value(), details("generator.apply", 2));
    CHECK(n.ok() && store.find(n.value())->resultContent.empty());
    // MG-4133 T017: two chart edits with equal notes and different chart text are two candidates with whole-result hashes
    {
        Composition chartA = raised(base, 3), chartB = raised(base, 3);
        chartA.metadata["mgchart.source"] = "PAT lead\nM A4 4";
        chartB.metadata["mgchart.source"] = "PAT lead # the same notes\nM A4 4";
        auto ka = store.keep(proposalOf(base, chartA), details("ai.verb.section_edit", 7));
        auto kb = store.keep(proposalOf(base, chartB), details("ai.verb.section_edit", 7));
        CHECK(ka.ok() && kb.ok() && ka.value() != kb.value());
        CHECK(!store.find(ka.value())->resultContent.empty() && !store.find(kb.value())->resultContent.empty());
        CHECK(edit::songChangeText(edit::songChanges(base, chartA)) == "notes");  // the wording stays musical
    }
    // MG-4145: a child of a candidate that changes controllers or its chart text keeps them; a child that changes them
    // again, or drops them, is refused like any change besides the notes in the scope.
    {
        Composition withText = curve;
        withText.metadata["mgchart.source"] = "PAT lead";
        edit::CandidateStore family;
        auto parent = family.keep(proposalOf(base, withText), details("ai.verb.section_edit", 1));
        CHECK(parent.ok());
        auto child = family.edit(parent.value(), raised(withText, 1), details("person.edit", 0));
        if (!child.ok()) std::fprintf(stderr, "child: %s %s\n", child.error().code.c_str(), child.error().message.c_str());
        CHECK(child.ok());
        CHECK(family.resultOf(child.value())->tracks[0].controls == curve.tracks[0].controls);
        CHECK(CODE(family.edit(parent.value(), raised(base, 1), details("person.edit", 0)), "regen.outside_scope"));
    }
    // applied and undone like any candidate
    auto applied = approveNow(store, c.value(), base, "rev-1", "person", "Use");
    CHECK(applied.ok() && edit::songChanges(applied.value(), curve).empty());
    auto back = store.undo(c.value(), applied.value());
    CHECK(back.ok() && edit::songChanges(back.value(), base).empty());
    return 0;
}

MG_TEST_MAIN(candidate_record_core_check) {
    if (int r = run()) return r;
    if (int r = twoStep()) return r;
    if (int r = scopeChecked()) return r;
    if (int r = wholeSong()) return r;
    if (int r = undoSeesEveryChange()) return r;
    if (int r = applySameRule()) return r;
    if (int r = recordsKeptBefore()) return r;
    if (int r = keepsEveryChange()) return r;
    std::printf("candidate_record_check: OK\n");
    return 0;
}
