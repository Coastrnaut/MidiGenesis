// Qt-free check of the selection proposals (MG-3575): links only mg_core. Written for the final test run (BUILD-1000).
// US1: Ctrl+R on half a bar changes only onsets inside the selection, ends new notes by its end, keeps locked and crossing
// notes, never changes the base; a bar-aligned selection gives the same notes as whole-bar regeneration; a planted spill
// is refused. US2: an extension keeps every note of the song, drops notes outside the selection, leaves notes out of a
// locked section (extension.empty when nothing remains). Refusals: empty selection, unknown and locked track.
// MG-3576: Use variant adopts only the notes of the changed parts (fresh ids, lineage and engine name not adopted, the
// candidate unchanged); variant.unchanged, variant.other_song and a locked note are refused.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/scoped_write.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "selection scope";
    for (int b = 0; b < 8; ++b) {
        ChordEvent ch;
        ch.start = b * kBar; ch.duration = kBar; ch.symbol = "C"; ch.roman = "I"; ch.root = 0; ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0;
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1;
    for (int beat = 0; beat < 32; ++beat) {  // a note on every beat
        Note n; n.id = c.allocateId(); n.start = beat * 480; n.duration = 400; n.pitch = 64 + beat % 5; n.velocity = 90;
        lead.notes.push_back(n);
    }
    for (int b = 0; b < 8; ++b) {
        Note m; m.id = c.allocateId(); m.start = b * kBar; m.duration = 960; m.pitch = 36; m.velocity = 100;
        bass.notes.push_back(m);
    }
    c.tracks = {lead, bass};
    return c;
}

bool has(const std::vector<Note>& v, const Note& n) {
    for (const auto& m : v)
        if (m == n) return true;
    return false;
}

// Every base note of the track outside [a, b) is in the result, every changed note starts in [a, b) and ends by b.
bool onlyInside(const Track& before, const Track& after, Tick a, Tick b) {
    for (const auto& n : before.notes)
        if ((n.start < a || n.start >= b) && !has(after.notes, n)) return false;
    for (const auto& n : after.notes) {
        if (has(before.notes, n)) continue;
        if (n.start < a || n.start >= b || n.end() > b) return false;
    }
    return true;
}

int regeneration() {
    Composition base = song();
    // A note crossing into the selection and a locked note inside it.
    base.tracks[0].notes[9].duration = 900;   // starts at 4320 (bar 3 beat 2), sounds into the selection
    base.tracks[0].notes[11].locked = true;   // starts at 5280, inside the selection
    const std::string before = edit::canonicalEventHash(base);
    const Tick a = 2 * kBar + 960, b = 3 * kBar;  // the second half of bar 3
    const StableId lead = base.tracks[0].id;
    std::optional<edit::SelectionProposal> got;
    for (std::uint64_t seed = 1; seed <= 32 && !got; ++seed) {
        auto p = edit::proposeSelectionRegeneration(base, "legacy-1", lead, a, b, seed);
        if (p) got = p.value();
        else CHECK(p.error().code == "regen.unchanged");
    }
    CHECK(got.has_value());
    CHECK(edit::canonicalEventHash(base) == before);  // FR-001: the song is never changed
    const auto& r = got->proposal;
    CHECK(r.baseToken == "legacy-1");
    CHECK(r.scope.begin == a && r.scope.end == b && r.scope.tracks == std::vector<StableId>{lead});
    CHECK(got->readStartBar == 2 && got->readEndBar == 3);  // FR-003: the bars the engine read
    CHECK(onlyInside(base.tracks[0], r.result.tracks[0], a, b));  // FR-002
    CHECK(has(r.result.tracks[0].notes, base.tracks[0].notes[9]));   // the crossing note stays
    CHECK(has(r.result.tracks[0].notes, base.tracks[0].notes[11]));  // the locked note stays
    CHECK(r.result.tracks[1].notes == base.tracks[1].notes);         // other tracks untouched
    CHECK(got->added + got->removed > 0);
    const std::string text = edit::selectionProposalText(base, *got);
    CHECK(text.find("'Lead'") != std::string::npos && text.find("bars 3-3") != std::string::npos &&
          text.find("Nothing is changed until you accept it.") != std::string::npos);

    // A bar-aligned selection gives the notes of whole-bar regeneration.
    auto aligned = edit::proposeSelectionRegeneration(base, "legacy-1", lead, 2 * kBar, 4 * kBar, 5);
    edit::RegenSpec spec;
    spec.tracks = {lead}; spec.startBar = 2; spec.endBar = 4; spec.seed = 5;
    auto whole = edit::proposeRegeneration(base, "legacy-1", spec);
    CHECK(whole.ok());
    if (aligned) CHECK(edit::canonicalEventHash(aligned.value().proposal.result, {lead}) == edit::canonicalEventHash(whole.value().result, {lead}));
    else CHECK(aligned.error().code == "regen.unchanged");

    // FR-005: a planted change outside the selection is refused.
    Composition spill = r.result;
    spill.tracks[0].notes.front().pitch += 1;  // bar 1, outside
    CHECK(CODE(edit::makeScopedProposal(base, "legacy-1", spill, r.scope), "regen.outside_scope"));
    return 0;
}

int extension() {
    Composition base = song();
    const StableId lead = base.tracks[0].id;
    const Tick a = 4 * kBar, b = 5 * kBar;
    std::vector<Note> fresh;
    Note in; in.start = 4 * kBar + 240; in.duration = 200; in.pitch = 80; in.velocity = 70; fresh.push_back(in);
    Note out; out.start = 6 * kBar; out.duration = 200; out.pitch = 81; out.velocity = 70; fresh.push_back(out);
    Note tail; tail.start = 5 * kBar - 120; tail.duration = 960; tail.pitch = 82; tail.velocity = 70; fresh.push_back(tail);
    auto p = edit::proposeExtensionInsert(base, "legacy-2", lead, a, b, fresh);
    CHECK(p.ok());
    const Track& t = p.value().proposal.result.tracks[0];
    for (const auto& n : base.tracks[0].notes) CHECK(has(t.notes, n));  // FR-004: nothing erased
    CHECK(p.value().removed == 0);
    CHECK(p.value().added == 2);  // `in` and `tail`; `out` starts outside the selection
    for (const auto& n : t.notes) {
        CHECK(n.pitch != 81);
        if (n.pitch == 82) CHECK(n.end() == b);  // clipped to the selection end
    }
    CHECK(onlyInside(base.tracks[0], t, a, b));

    // A locked section over the selection: every note is left out, so nothing is proposed.
    Composition locked = base;
    Section s; s.label = "chorus"; s.type = "chorus"; s.startBar = 4; s.bars = 2; s.locked = true;
    locked.sections.push_back(s);
    CHECK(CODE(edit::proposeExtensionInsert(locked, "legacy-2", lead, a, b, {in}), "extension.empty"));
    CHECK(CODE(edit::proposeExtensionInsert(base, "legacy-2", lead, a, b, {out}), "extension.empty"));
    return 0;
}

// MG-3576: Use variant adopts only the notes of the changed parts; other songs, no change and locks are refused.
int variants() {
    Composition base = song();
    Composition v = base;
    v.metadata["lineage"] = "variation bass";        // not adopted
    v.tracks[1].engine = "bass_walking";             // not adopted
    for (auto& n : v.tracks[1].notes) n.pitch = 38;  // the change
    Note extra; extra.id = 1; extra.start = 7 * kBar + 960; extra.duration = 480; extra.pitch = 43; extra.velocity = 90;
    v.tracks[1].notes.push_back(extra);               // an id the song already uses elsewhere
    const Composition vCopy = v;
    auto p = edit::adoptVariant(base, "legacy-3", v);
    CHECK(p.ok());
    CHECK(p.value().scope.tracks == std::vector<StableId>{base.tracks[1].id});
    const Composition& r = p.value().result;
    CHECK(r.tracks[0].notes == base.tracks[0].notes);  // the lead is untouched
    CHECK(r.tracks[1].engine == base.tracks[1].engine);
    CHECK(r.metadata.count("lineage") == 0);
    CHECK(r.tracks[1].notes.size() == v.tracks[1].notes.size());
    for (const auto& n : r.tracks[1].notes) CHECK(n.id >= base.nextId);  // fresh ids, never a lead note's id
    CHECK(edit::canonicalEventHash(r, {base.tracks[1].id}) == edit::canonicalEventHash(v, {base.tracks[1].id}));
    CHECK(edit::canonicalEventHash(v) == edit::canonicalEventHash(vCopy));  // the candidate is unchanged

    CHECK(CODE(edit::adoptVariant(base, "legacy-3", base), "variant.unchanged"));
    Composition other = v;
    other.tracks.pop_back();
    CHECK(CODE(edit::adoptVariant(base, "legacy-3", other), "variant.other_song"));
    Composition locked = base;
    locked.tracks[1].notes[0].locked = true;
    Composition lv = locked;
    for (auto& n : lv.tracks[1].notes) n.pitch = 38;
    // MG-3579 FR-009 (second read F4) replaces the refusal of MG-3576's clarification: the locked note stays as it is (its
    // own id and pitch) and the rest of the part is adopted.
    auto lp = edit::adoptVariant(locked, "legacy-3", lv);
    CHECK(lp.ok());
    const auto& lnotes = lp.value().result.tracks[1].notes;
    CHECK(has(lnotes, locked.tracks[1].notes[0]));
    CHECK(lp.value().result.tracks[0].notes == locked.tracks[0].notes);
    int changed = 0;
    for (const auto& n : lnotes) {
        if (n == locked.tracks[1].notes[0]) continue;
        CHECK(n.pitch == 38 && n.id >= locked.nextId);  // the variant's notes, with fresh ids
        ++changed;
    }
    CHECK(changed == static_cast<int>(lv.tracks[1].notes.size()));
    return 0;
}

int refusals() {
    Composition base = song();
    const StableId lead = base.tracks[0].id;
    CHECK(CODE(edit::proposeSelectionRegeneration(base, "t", lead, kBar, kBar, 1), "regen.no_selection"));
    CHECK(CODE(edit::proposeSelectionRegeneration(base, "t", 999, 0, kBar, 1), "regen.no_track"));
    base.tracks[0].locked = true;
    CHECK(CODE(edit::proposeSelectionRegeneration(base, "t", lead, 0, kBar, 1), "regen.locked"));
    CHECK(CODE(edit::proposeExtensionInsert(base, "t", lead, 0, kBar, {}), "regen.locked"));
    return 0;
}

}  // namespace

MG_TEST_MAIN(selection_scope_core_check) {
    if (int r = regeneration()) return r;
    if (int r = extension()) return r;
    if (int r = variants()) return r;
    if (int r = refusals()) return r;
    std::printf("selection_scope_check: OK\n");
    return 0;
}
