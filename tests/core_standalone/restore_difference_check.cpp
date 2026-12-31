// MG-3494 backlog.mg3494.ac01 / ac02: the note difference after an undo, a redo and a reject (orch::undoDifference,
// orch::rejectDifference). ac01: a person's edit that changes two notes (pitch; start), moves one note to another track,
// removes one, adds one and changes only the articulation of another is undone: the difference lists exactly the ids
// added back, removed and changed (articulation-only not listed), each sorted; the undo of a lock or of a release velocity
// alone lists nothing; redo swaps added and removed; a rejected
// proposal gives its base-to-result lists marked not applied, the song unchanged; a proposal equal to its base gives
// empty lists; a first version, a pending proposal and an unknown proposal are refused; reading writes nothing.
// ac02: every case of ac01 plus an accepted regeneration and its undo is compared with the whole-version comparison
// (ws::diffEnvelopes, separate code), filtered to the five fields a person sees; the self-check rejects a list with one
// changed note left out and a non-empty list for the empty proposal. Qt-free, in-memory store, no provider.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/restore_difference.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/scoped_accept.h"
#include "midigenesis/workspace/version_diff.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "restore difference";
    for (int b = 0; b < 8; ++b) {
        ChordEvent ch;
        ch.start = b * kBar; ch.duration = kBar; ch.symbol = "C"; ch.roman = "I"; ch.root = 0; ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0;
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.engine = "bass_root_fifth";
    for (int b = 0; b < 8; ++b) {
        Note n; n.id = c.allocateId(); n.start = b * kBar; n.duration = 960; n.pitch = 64 + b % 3; n.velocity = 90;
        lead.notes.push_back(n);
        Note m; m.id = c.allocateId(); m.start = b * kBar; m.duration = 960; m.pitch = 36; m.velocity = 100;
        bass.notes.push_back(m);
    }
    c.tracks = {lead, bass};
    return c;
}

struct Edited {
    Composition score;
    std::vector<StableId> added, removed, changed;  // from A to B
};

// B from A: pitch of lead 1, start of lead 2, bass 3 moved to the lead track, lead 4 removed, one new lead note, lead 5
// articulation only.
Edited edited(const Composition& a) {
    Edited e;
    e.score = a;
    auto& lead = e.score.tracks[0].notes;
    auto& bass = e.score.tracks[1].notes;
    lead[1].pitch += 2;
    lead[2].start += 240;
    lead[5].articulation = Articulation::Staccato;
    Note moved = bass[3];
    bass.erase(bass.begin() + 3);
    e.changed = {lead[1].id, lead[2].id, moved.id};
    e.removed = {lead[4].id};
    lead.erase(lead.begin() + 4);
    lead.push_back(moved);
    Note fresh; fresh.id = e.score.allocateId(); fresh.start = 7 * kBar + 960; fresh.duration = 480; fresh.pitch = 72; fresh.velocity = 80;
    lead.push_back(fresh);
    e.added = {fresh.id};
    std::sort(lead.begin(), lead.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.id < y.id; });
    for (auto* v : {&e.added, &e.removed, &e.changed}) std::sort(v->begin(), v->end());
    return e;
}

struct Lists {
    std::vector<StableId> added, removed, changed;
    bool operator==(const Lists&) const = default;
};
Lists listsOf(const orch::RestoreDifference& d) { return {d.added, d.removed, d.changed}; }

// The separate comparison: the whole-version diff of MG-383, filtered to track, start, pitch, duration and velocity.
Lists oracle(const ws::RevisionEnvelope& from, const ws::RevisionEnvelope& to) {
    static const std::set<std::string> seen = {"duration", "pitch", "start", "track", "velocity"};
    Lists l;
    const ws::VersionDiff d = ws::diffEnvelopes(from, to);
    for (const auto& n : d.notes) {
        if (n.kind == ws::DiffKind::Added) l.added.push_back(n.note);
        else if (n.kind == ws::DiffKind::Removed) l.removed.push_back(n.note);
        else if (std::any_of(n.fields.begin(), n.fields.end(), [](const std::string& f) { return seen.count(f) > 0; })) l.changed.push_back(n.note);
    }
    for (const auto& [oldId, newId] : d.renumbered) {  // equal content under a new number: by id, one removed and one added
        l.removed.push_back(oldId);
        l.added.push_back(newId);
    }
    for (auto* v : {&l.added, &l.removed, &l.changed}) std::sort(v->begin(), v->end());
    return l;
}

ws::RevisionEnvelope env(const Composition& c) { return ws::envelopeFromScore(c).take(); }

struct Facts {
    std::string head;
    std::size_t versions = 0;
    bool operator==(const Facts&) const = default;
};
Facts facts(ws::WorkspaceService& s) { return {s.snapshot("main").take().revision.id.str(), s.history("main", ws::kMaxHistoryLimit).take().size()}; }

struct Case {
    std::string name;
    Lists product, separate;
};

int run(bool ac02) {
    std::vector<Case> cases;
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Restore difference");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    const Composition a = song();
    CHECK(person.edit(a, "seed").ok());
    const auto aSnap = s.snapshot("main").take();
    const Edited b = edited(aSnap.envelope.score);
    CHECK(person.edit(b.score, "person's edit").ok());
    const auto bSnap = s.snapshot("main").take();

    // Undo: from B back to A.
    auto u = person.undo();
    CHECK(u.ok());
    const Facts afterUndo = facts(s);
    auto du = orch::undoDifference(s, u->revision.str(), orch::RestoreAction::Undo);
    CHECK(du.ok());
    CHECK(facts(s) == afterUndo);  // reading writes nothing
    CHECK(du->applied && du->action == orch::RestoreAction::Undo && du->before == bSnap.revision.id.str() && du->after == u->revision.str());
    CHECK(du->added == b.removed && du->removed == b.added && du->changed == b.changed);
    cases.push_back({"undo", listsOf(du.value()), oracle(bSnap.envelope, s.snapshotAt(u->revision.str()).take().envelope)});

    // Redo: added and removed swapped, the same changed ids.
    auto r = person.redo();
    CHECK(r.ok());
    auto dr = orch::undoDifference(s, r->revision.str(), orch::RestoreAction::Redo);
    CHECK(dr.ok());
    CHECK(dr->added == du->removed && dr->removed == du->added && dr->changed == du->changed);
    cases.push_back({"redo", listsOf(dr.value()), oracle(s.snapshotAt(u->revision.str()).take().envelope, s.snapshotAt(r->revision.str()).take().envelope)});

    // The undo of a version that only locked a note, or only changed how fast it ends, lists no note.
    for (const bool lockOnly : {true, false}) {
        Composition only = s.snapshot("main").take().envelope.score;
        if (lockOnly) only.tracks[0].notes[0].locked = true;
        else only.tracks[0].notes[0].releaseVelocity = 20;
        CHECK(person.edit(only, lockOnly ? "lock a note" : "release velocity").ok());
        auto back = person.undo();
        CHECK(back.ok());
        auto none = orch::undoDifference(s, back->revision.str(), orch::RestoreAction::Undo);
        CHECK(none.ok() && none->applied && none->empty());
    }

    // A first version has nothing before it.
    const auto hist = s.history("main", ws::kMaxHistoryLimit).take();
    CHECK(CODE(orch::undoDifference(s, hist.back().record.id.str(), orch::RestoreAction::Undo), "orch.restore_diff.parent"));

    // Reject: the proposal's base to its result, not applied; the song is unchanged.
    const Facts beforeReject = facts(s);
    edit::ProposalSet set;
    edit::ScopedProposal changing;
    changing.baseToken = aSnap.token.str();
    changing.base = aSnap.envelope.score;
    changing.result = b.score;
    const edit::ProposalId p1 = set.add(changing, 1);
    edit::ScopedProposal same = changing;
    same.result = same.base;
    const edit::ProposalId p2 = set.add(same, 2);
    CHECK(CODE(orch::rejectDifference(set, p1), "orch.restore_diff.state"));  // still pending
    CHECK(CODE(orch::rejectDifference(set, 99), "orch.restore_diff.unknown"));
    CHECK(set.reject(p1).ok() && set.reject(p2).ok());
    auto dj = orch::rejectDifference(set, p1);
    CHECK(dj.ok());
    CHECK(!dj->applied && dj->action == orch::RestoreAction::Reject);
    CHECK(dj->added == b.added && dj->removed == b.removed && dj->changed == b.changed);
    cases.push_back({"reject", listsOf(dj.value()), oracle(env(changing.base), env(changing.result))});
    auto de = orch::rejectDifference(set, p2);
    CHECK(de.ok() && de->empty() && !de->applied);
    cases.push_back({"reject empty", listsOf(de.value()), oracle(env(same.base), env(same.result))});
    CHECK(facts(s) == beforeReject);

    if (ac02) {
        // An accepted regeneration and its undo (ids chosen by the generator): only the separate comparison knows them.
        auto head = s.snapshot("main").take();
        edit::RegenSpec spec;
        spec.tracks = {head.envelope.score.tracks[1].id};
        spec.startBar = 2;
        spec.endBar = 6;
        spec.seed = 7;
        edit::ProposalSet regen;
        auto prop = edit::proposeRegeneration(head.envelope.score, head.token.str(), spec);
        CHECK(prop.ok());
        regen.add(std::move(prop).take(), 7);
        CHECK(ws::acceptFromSet(s, regen, 1, "main", ws::Actor::user()).ok());
        const auto accepted = s.snapshot("main").take();
        CHECK(person.refresh().ok());
        auto u2 = person.undo();
        CHECK(u2.ok());
        auto d2 = orch::undoDifference(s, u2->revision.str(), orch::RestoreAction::Undo);
        CHECK(d2.ok() && !d2->empty());
        cases.push_back({"undo of a regeneration", listsOf(d2.value()), oracle(accepted.envelope, s.snapshotAt(u2->revision.str()).take().envelope)});

        for (const auto& c : cases) {
            if (!(c.product == c.separate)) std::fprintf(stderr, "restore_difference_check: case '%s' differs from the separate comparison\n", c.name.c_str());
            CHECK(c.product == c.separate);
        }
        // Self-check of the comparison: a list with one changed note left out, and a non-empty list for the empty
        // proposal, are both reported unequal.
        Lists missing = cases[0].product;
        CHECK(!missing.changed.empty());
        missing.changed.pop_back();
        CHECK(!(missing == cases[0].separate));
        Lists nonEmpty = cases[3].product;
        nonEmpty.changed.push_back(b.changed.front());
        CHECK(!(nonEmpty == cases[3].separate));
        std::printf("restore_difference_check: %zu cases equal the separate comparison\n", cases.size());
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(restore_difference_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode != "ac01" && mode != "ac02") {
        std::fprintf(stderr, "usage: restore_difference_check ac01|ac02\n");
        return 2;
    }
    if (int r = run(mode == "ac02")) return r;
    std::printf("restore_difference_check: OK (%s)\n", mode.c_str());
    return 0;
}
