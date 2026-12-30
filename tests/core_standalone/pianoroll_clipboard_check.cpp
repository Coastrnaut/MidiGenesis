// Qt-free layered piano roll copy / paste / duplicate check (MG-422): links only mg_core; runs in every preset.
// Acceptance: preserve relative timing, generate unique IDs, undo exact.
// - copy snapshot (offsets from the earliest start, in-bar offset, bar span, source tracks, articulation), errors;
// - duplicate into the bar after the group's last bar; paste at any bar keeping the in-bar offset, also across a
//   4/4 -> 3/4 -> 7/8 meter change; out-of-range bars refused;
// - explicit mappings (same tracks, active track, explicit pairs) and refusals for unmapped / out-of-scope targets;
//   a lock applied before apply is refused by the edit path;
// - randomized >= 2,000 paste/duplicate operations applied through the core UndoHistory: every pairwise start
//   difference and attribute preserved, every new ID new and distinct, notes only in mapped tracks, undo byte-exact.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/clipboard.h"
#include "midigenesis/pianoroll/edit.h"
#include "pianoroll_multitrack_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using namespace mg::roll::mtfx;

static_assert(int(MappingMode::SameTracks) == 0 && int(MappingMode::Explicit) == 2);

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

const Note* noteById(const Composition& c, StableId id, StableId* track = nullptr) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) {
                if (track) *track = t.id;
                return &n;
            }
    return nullptr;
}

EditScope allTracks(const Composition& c) {
    const Scene sc = Scene::build(c).value();
    std::vector<StableId> ids;
    for (const auto& t : c.tracks) ids.push_back(t.id);
    return multiTrackScope(c, LayerOrder::fromScene(sc), ids);
}

int basics() {
    Composition c;
    fxTrack(c, "A");
    fxTrack(c, "B");
    const StableId A = c.tracks[0].id, B = c.tracks[1].id;
    c.tracks[0].notes = {fxNote(c, 480, 240, 60), fxNote(c, 720, 240, 62)};
    c.tracks[0].notes[0].velocity = 70;
    c.tracks[0].notes[0].articulation = Articulation::Staccato;
    c.tracks[1].notes = {fxNote(c, 600, 480, 55)};
    const StableId n0 = c.tracks[0].notes[0].id, n1 = c.tracks[0].notes[1].id, nb = c.tracks[1].notes[0].id;
    const EditScope scope = allTracks(c);
    CHECK(copyNotes(c, {}).error().code == "pianoroll.empty_selection");
    CHECK(copyNotes(c, {{999999, A}}).error().code == "pianoroll.note_missing");
    auto clip = copyNotes(c, {{n0, A}, {n1, A}, {nb, B}});
    CHECK(clip.ok());
    const NoteClipboard& k = clip.value();
    CHECK(k.notes.size() == 3 && k.inBarOffset == 480 && k.firstBar == 0 && k.lastBar == 0);
    CHECK((k.sourceTracks == std::vector<StableId>{A, B}));
    CHECK(k.notes[0].offset == 0 && k.notes[1].offset == 120 && k.notes[1].sourceTrack == B && k.notes[2].offset == 240);
    CHECK(k.notes[0].articulation == Articulation::Staccato && k.notes[0].velocity == 70);
    CHECK(k.describe() == "3 notes from 2 tracks, bar 1");
    // Duplicate: bar 2 (tick 1920), same offsets, same tracks, one Create edit.
    auto dup = duplicateEdit(c, {{n0, A}, {n1, A}, {nb, B}}, scope);
    CHECK(dup.ok() && dup.value().kind == EditKind::Create && dup.value().creations.size() == 3);
    const auto& cr = dup.value().creations;
    CHECK((cr[0] == NewNote{A, 2400, 240, 60, 70, Articulation::Staccato}));
    CHECK(cr[1].trackId == B && cr[1].start == 2520 && cr[1].duration == 480 && cr[1].pitch == 55);
    CHECK(cr[2].trackId == A && cr[2].start == 2640);
    const std::string before = toJson(c).dump();
    UndoHistory h;
    Composition w = c;
    h.push(w, "start");
    CHECK(applyEdit(w, dup.value(), scope).ok());
    h.push(w, dup.value().label());
    const std::vector<StableId> fresh = newNotesAfter(c, w);
    CHECK(fresh.size() == 3);
    for (StableId id : fresh) CHECK(!noteById(c, id) && noteById(w, id));
    StableId tr = 0;
    const Note* copy0 = nullptr;
    for (StableId id : fresh)
        if (noteById(w, id, &tr)->start == 2400) copy0 = noteById(w, id);
    CHECK(copy0 && copy0->articulation == Articulation::Staccato && copy0->velocity == 70);
    const Composition* undone = h.undo();
    CHECK(undone && toJson(*undone).dump() == before);
    // A group ending exactly on a bar line duplicates into the next bar.
    Composition e = c;
    e.tracks[0].notes = {fxNote(e, 0, 1920, 60)};
    auto d2 = duplicateEdit(e, {{e.tracks[0].notes[0].id, A}}, allTracks(e));
    CHECK(d2.ok() && d2.value().creations[0].start == 1920);
    std::puts("basics: OK");
    return 0;
}

int meters() {
    Composition c;
    c.timeMap.setMeter(1, 3, 4);  // bar 1: 1440 ticks
    c.timeMap.setMeter(2, 7, 8);  // bar 2: 1680 ticks
    fxTrack(c, "A");
    const StableId A = c.tracks[0].id;
    c.tracks[0].notes = {fxNote(c, 480, 120, 60), fxNote(c, 600, 120, 64)};
    const EditScope scope = allTracks(c);
    auto clip = copyNotes(c, {{c.tracks[0].notes[0].id, A}, {c.tracks[0].notes[1].id, A}});
    CHECK(clip.ok());
    for (int bar = 0; bar < 6; ++bar) {
        auto p = pasteEdit(c, clip.value(), bar, {}, scope);
        CHECK(p.ok());
        CHECK(p.value().creations[0].start == c.timeMap.barToTick(bar) + 480);
        CHECK(p.value().creations[1].start - p.value().creations[0].start == 120);
    }
    CHECK(c.timeMap.barToTick(1) == 1920 && c.timeMap.barToTick(2) == 3360 && c.timeMap.barToTick(3) == 5040);
    CHECK(pasteEdit(c, clip.value(), -1, {}, scope).error().code == "pianoroll.paste_out_of_range");
    const int far = c.timeMap.tickToBar(kMaxTick).bar + 1;
    CHECK(pasteEdit(c, clip.value(), far, {}, scope).error().code == "pianoroll.paste_out_of_range");
    CHECK(pasteEdit(c, NoteClipboard{}, 1, {}, scope).error().code == "pianoroll.clipboard_empty");
    std::puts("meters: OK");
    return 0;
}

int mappings() {
    Composition c;
    fxTrack(c, "A");
    fxTrack(c, "B");
    fxTrack(c, "C");
    const StableId A = c.tracks[0].id, B = c.tracks[1].id, C = c.tracks[2].id;
    c.tracks[0].notes = {fxNote(c, 0, 240, 60)};
    c.tracks[1].notes = {fxNote(c, 240, 240, 62)};
    const EditScope all = allTracks(c);
    auto clip = copyNotes(c, {{c.tracks[0].notes[0].id, A}, {c.tracks[1].notes[0].id, B}}).value();
    TrackMapping active;
    active.mode = MappingMode::ActiveTrack;
    active.activeTrack = C;
    auto p = pasteEdit(c, clip, 2, active, all);
    CHECK(p.ok() && p.value().creations[0].trackId == C && p.value().creations[1].trackId == C);
    CHECK(active.describe() == "into track " + std::to_string(C));
    TrackMapping ex;
    ex.mode = MappingMode::Explicit;
    ex.pairs = {{A, B}, {B, C}};
    p = pasteEdit(c, clip, 2, ex, all);
    CHECK(p.ok() && p.value().creations[0].trackId == B && p.value().creations[1].trackId == C);
    ex.pairs.erase(B);
    auto bad = pasteEdit(c, clip, 2, ex, all);
    CHECK(!bad.ok() && bad.error().code == "pianoroll.paste_unmapped_track");
    CHECK(bad.error().message.find("track " + std::to_string(B)) != std::string::npos);
    // Focus scope on A: same-tracks paste of a B note is refused (B not in the scope), never re-targeted.
    const Scene sc = Scene::build(c).value();
    const EditScope focusA = focusScope(c, LayerOrder::fromScene(sc));
    bad = pasteEdit(c, clip, 2, {}, focusA);
    CHECK(!bad.ok() && bad.error().code == "pianoroll.paste_unmapped_track");
    TrackMapping toA;
    toA.mode = MappingMode::ActiveTrack;
    toA.activeTrack = A;
    CHECK(pasteEdit(c, clip, 2, toA, focusA).ok());
    // As clicks and keys do (MG-5334): a chosen track that is locked is the reason, not the scope; one that was not chosen keeps the scope's words.
    Composition shut = c;
    shut.tracks[1].locked = true;
    const LayerOrder layers = LayerOrder::fromScene(Scene::build(shut).value());
    for (const PasteMode mode : {PasteMode::Merge, PasteMode::Replace, PasteMode::Insert}) {
        bad = pasteEdit(shut, clip, 2, {}, multiTrackScope(shut, layers, {A, B, C}), mode);
        CHECK(!bad.ok() && bad.error().code == "pianoroll.track_locked" && bad.error().message == "Track " + std::to_string(B) + " is locked.");
        bad = pasteEdit(shut, clip, 2, {}, multiTrackScope(shut, layers, {A, C}), mode);
        CHECK(!bad.ok() && bad.error().code == "pianoroll.paste_unmapped_track");
    }
    TrackMapping toB;
    toB.mode = MappingMode::ActiveTrack;
    toB.activeTrack = B;
    LayerOrder front = layers;
    front.active = B;
    bad = pasteEdit(shut, clip, 2, toB, focusScope(shut, front));
    CHECK(!bad.ok() && bad.error().code == "pianoroll.track_locked");
    // Missing source track for same-tracks mapping.
    Composition gone = c;
    gone.tracks.erase(gone.tracks.begin() + 1);
    bad = pasteEdit(gone, clip, 2, {}, allTracks(gone));
    CHECK(!bad.ok() && bad.error().code == "pianoroll.paste_unmapped_track");
    // A lock applied before apply: refused by the edit path, nothing added.
    auto ok = pasteEdit(c, clip, 2, {}, all);
    CHECK(ok.ok());
    Composition locked = c;
    locked.tracks[1].locked = true;
    const std::string b = toJson(locked).dump();
    const Status s = applyEdit(locked, ok.value(), all);
    CHECK(!s.ok() && s.error().code == "pianoroll.track_locked" && toJson(locked).dump() == b);
    std::puts("mappings: OK");
    return 0;
}

using Key = std::tuple<StableId, Tick, Tick, int, int, int>;

int randomized() {
    Lcg rng{0x422};
    int ops = 0, duplicates = 0, pastes = 0, refusals = 0;
    while (ops < 2400) {
        Composition c;
        if (rng.range(0, 1)) c.timeMap.setMeter(int(rng.range(1, 3)), int(rng.range(2, 7)), rng.range(0, 1) ? 4 : 8);
        for (const char* n : {"A", "B", "C"}) fxTrack(c, n);
        for (auto& t : c.tracks)
            for (int i = 0, k = int(rng.range(1, 6)); i < k; ++i) {
                Note n = fxNote(c, Tick(rng.range(0, 64)) * 60, Tick(rng.range(1, 16)) * 30, int(rng.range(36, 90)));
                n.velocity = int(rng.range(1, 127));
                n.articulation = Articulation(rng.range(0, 5));
                t.notes.push_back(n);
            }
        for (auto& t : c.tracks) t.sortEvents();
        const EditScope scope = allTracks(c);
        std::vector<NoteTarget> sel;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (rng.range(0, 2) == 0) sel.push_back({n.id, t.id});
        if (sel.empty()) continue;
        std::sort(sel.begin(), sel.end(), [](const NoteTarget& a, const NoteTarget& b) { return a.noteId < b.noteId; });
        TrackMapping map;
        const int mode = int(rng.range(0, 2));
        map.mode = MappingMode(mode);
        map.activeTrack = c.tracks[std::size_t(rng.range(0, 2))].id;
        for (const auto& t : c.tracks) map.pairs[t.id] = c.tracks[std::size_t(rng.range(0, 2))].id;
        const bool dup = rng.range(0, 2) == 0;
        const NoteClipboard clip = copyNotes(c, sel).value();
        Result<NoteEdit> e = dup ? duplicateEdit(c, sel, scope) : pasteEdit(c, clip, int(rng.range(0, 12)), map, scope);
        if (!e.ok()) {
            CHECK(e.error().code == "pianoroll.paste_out_of_range");
            ++refusals;
            continue;
        }
        if (dup) {
            map = TrackMapping{};
            ++duplicates;
        } else {
            ++pastes;
        }
        const auto& cr = e.value().creations;
        CHECK(cr.size() == sel.size());
        // Relative timing and attributes: creation i corresponds to clip note i.
        for (std::size_t i = 0; i < cr.size(); ++i) {
            CHECK(cr[i].start - cr[0].start == clip.notes[i].offset - clip.notes[0].offset);
            CHECK(cr[i].duration == clip.notes[i].duration && cr[i].pitch == clip.notes[i].pitch);
            CHECK(cr[i].velocity == clip.notes[i].velocity && cr[i].articulation == clip.notes[i].articulation);
            CHECK(cr[i].trackId == *map.target(clip.notes[i].sourceTrack));
        }
        // The clipboard itself matches the originals: offsets are original start differences.
        Tick earliest = kMaxTick;
        for (const auto& s : sel) earliest = std::min(earliest, noteById(c, s.noteId)->start);
        std::multiset<std::tuple<Tick, Tick, int, int>> orig, snap;
        for (const auto& s : sel) {
            const Note* n = noteById(c, s.noteId);
            orig.insert({n->start - earliest, n->duration, n->pitch, n->velocity});
        }
        for (const auto& n : clip.notes) snap.insert({n.offset, n.duration, n.pitch, n.velocity});
        CHECK(orig == snap);
        // Apply through the undo history.
        const std::string before = toJson(c).dump();
        UndoHistory h;
        Composition w = c;
        h.push(w, "start");
        CHECK(applyEdit(w, e.value(), scope).ok());
        h.push(w, e.value().label());
        const std::vector<StableId> fresh = newNotesAfter(c, w);
        CHECK(fresh.size() == cr.size());
        CHECK(std::set<StableId>(fresh.begin(), fresh.end()).size() == fresh.size());
        std::multiset<Key> want, got;
        for (const auto& n : cr) want.insert({n.trackId, n.start, n.duration, n.pitch, n.velocity, int(n.articulation)});
        for (StableId id : fresh) {
            CHECK(!noteById(c, id));  // new ID
            StableId tr = 0;
            const Note* n = noteById(w, id, &tr);
            got.insert({tr, n->start, n->duration, n->pitch, n->velocity, int(n->articulation)});
        }
        CHECK(want == got);  // only mapped tracks received notes, with the planned values
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
            for (const auto& o : c.tracks[ti].notes) CHECK(noteById(w, o.id) && *noteById(w, o.id) == o);  // originals untouched
        const Composition* undone = h.undo();
        CHECK(undone && toJson(*undone).dump() == before);
        ++ops;
    }
    std::printf("randomized: %d operations (%d duplicates, %d pastes), %d out-of-range refusals; timing, attributes, IDs and undo exact\n",
                ops, duplicates, pastes, refusals);
    CHECK(duplicates > 500 && pastes > 1000);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_clipboard_check) {
    if (basics() != 0) return 1;
    if (meters() != 0) return 1;
    if (mappings() != 0) return 1;
    if (randomized() != 0) return 1;
    std::printf("pianoroll_clipboard_check: OK\n");
    return 0;
}
