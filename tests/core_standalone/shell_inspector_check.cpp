// Qt-free context inspector check (MG-398): links only mg_core; runs in every preset.
// Acceptance: selection shared between views; edits routed through the workspace service (the studio half is
// test_context_inspector). Here:
// - contract table: kinds and precedence (notes > range > track > nothing), titles, rows, lock lines;
// - 300 random selections over random songs: every value equals an independent oracle (counts, pitch and velocity
//   ranges, positions, locked and missing counts, edit availability);
// - every edit kind applies exactly its change; refusals (empty, missing, range, note/track/region locks, no change)
//   leave the song byte-identical; labels.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/shell/inspector.h"
#include "midigenesis/timeline/hierarchy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

namespace {
struct Lcg {
    std::uint64_t s;
    std::uint32_t next() {
        s = s * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<std::uint32_t>(s >> 33);
    }
    std::uint32_t below(std::uint32_t n) { return next() % n; }
};

Composition song(Lcg& rng, int tracks, int notesPerTrack) {
    Composition c;
    c.title = "Inspect";
    c.timeMap.setMeter(0, 4, 4);
    if (rng.below(2)) c.timeMap.setMeter(4, 3, 4);
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "T" + std::to_string(t);
        tr.role = static_cast<TrackRole>(rng.below(13));
        tr.channel = static_cast<int>(rng.below(16));
        tr.program = static_cast<int>(rng.below(128));
        tr.locked = rng.below(6) == 0;
        tr.muted = rng.below(4) == 0;
        tr.solo = rng.below(5) == 0;
        for (int i = 0; i < notesPerTrack; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = static_cast<Tick>(rng.below(16 * 1920));
            n.duration = 1 + static_cast<Tick>(rng.below(960));
            n.pitch = 30 + static_cast<int>(rng.below(60));
            n.velocity = 1 + static_cast<int>(rng.below(127));
            n.locked = rng.below(8) == 0;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    Section s;
    s.label = "verse";
    s.startBar = 0;
    s.bars = 4;
    s.locked = rng.below(2) == 0;
    c.sections.push_back(s);
    return c;
}

const Note* findNote(const Composition& c, StableId id, const Track** owner = nullptr) {
    for (const Track& t : c.tracks)
        for (const Note& n : t.notes)
            if (n.id == id) {
                if (owner) *owner = &t;
                return &n;
            }
    return nullptr;
}

// Independent: a note is locked when its flag, its track or a region lock covering notes on its track overlaps it.
bool oracleLocked(const Composition& c, const Track& t, const Note& n) {
    if (n.locked || t.locked) return true;
    auto locks = regionLocksOf(c);
    if (!locks.ok()) return true;
    for (const RegionLock& l : locks.value()) {
        if (!(l.kinds & kRegionNotes)) continue;
        if (!l.tracks.empty() && std::find(l.tracks.begin(), l.tracks.end(), t.id) == l.tracks.end()) continue;
        const Tick end = n.start + std::max<Tick>(n.duration, 1);
        if (n.start < l.end && end > l.start) return true;
    }
    return false;
}

const InspectorRow* row(const Inspection& in, const char* id) {
    for (const auto& r : in.rows)
        if (r.id == id) return &r;
    return nullptr;
}

std::string canon(const Composition& c) { return toJson(c).dump(); }

int randomSelections() {
    Lcg rng{398};
    int notesKinds = 0, trackKinds = 0, nothingKinds = 0;
    for (int it = 0; it < 300; ++it) {
        Composition c = song(rng, 1 + static_cast<int>(rng.below(4)), 1 + static_cast<int>(rng.below(12)));
        if (rng.below(3) == 0) {
            arrange::RegionLockRequest r;
            r.scope = arrange::RegionScope::Range;
            r.startBar = static_cast<int>(rng.below(8));
            r.endBar = r.startBar + 1 + static_cast<int>(rng.below(4));
            r.reason = "keep this";
            CHECK(arrange::addRegionLock(c, r).ok());
        }
        InspectorSelection sel;
        // random existing and missing note ids
        std::set<StableId> ids;
        const int pick = static_cast<int>(rng.below(5));
        for (int k = 0; k < pick; ++k) {
            const Track& t = c.tracks[rng.below(static_cast<std::uint32_t>(c.tracks.size()))];
            ids.insert(t.notes[rng.below(static_cast<std::uint32_t>(t.notes.size()))].id);
        }
        if (rng.below(4) == 0) ids.insert(100000 + rng.below(50));  // missing
        sel.notes.assign(ids.begin(), ids.end());
        if (rng.below(2)) {
            sel.activeTrack = c.tracks[rng.below(static_cast<std::uint32_t>(c.tracks.size()))].id;
            sel.tracks = {sel.activeTrack};
        }
        const Inspection in = inspect(c, sel);

        // oracle
        std::size_t existing = 0, missing = 0, locked = 0;
        int lo = 128, hi = -1, vlo = 128, vhi = 0;
        Tick first = -1, last = 0;
        std::set<StableId> tracks;
        for (StableId id : sel.notes) {
            const Track* t = nullptr;
            const Note* n = findNote(c, id, &t);
            if (!n) {
                ++missing;
                continue;
            }
            ++existing;
            tracks.insert(t->id);
            if (oracleLocked(c, *t, *n)) ++locked;
            lo = std::min(lo, n->pitch);
            hi = std::max(hi, n->pitch);
            vlo = std::min(vlo, n->velocity);
            vhi = std::max(vhi, n->velocity);
            first = first < 0 ? n->start : std::min(first, n->start);
            last = std::max(last, n->end());
        }
        CHECK(in.missingNotes == missing);
        if (existing > 0) {
            ++notesKinds;
            CHECK(in.kind == InspectKind::Notes);
            CHECK(in.notes.size() == existing);
            CHECK(in.lockedNotes == locked);
            CHECK(in.canEditNotes == (locked == 0));
            CHECK(row(in, "count")->value == std::to_string(existing));
            CHECK(row(in, "tracks")->value == std::to_string(tracks.size()));
            const std::string pitch = lo == hi ? roll::pitchName(lo) : roll::pitchName(lo) + " - " + roll::pitchName(hi);
            CHECK(row(in, "pitch")->value == pitch);
            const std::string vel = vlo == vhi ? std::to_string(vlo) : std::to_string(vlo) + " - " + std::to_string(vhi);
            CHECK(row(in, "velocity")->value == vel);
            CHECK(row(in, "start")->value == formatPosition(c.timeMap.positionAt(first)));
            CHECK(row(in, "end")->value == formatPosition(c.timeMap.positionAt(last)));
            CHECK(row(in, "locked")->value == std::to_string(locked) + " of " + std::to_string(existing));
            CHECK(row(in, "locked")->locked == (locked > 0));
            const std::string title = std::to_string(existing) + (existing == 1 ? " note in " : " notes in ") +
                                      std::to_string(tracks.size()) + (tracks.size() == 1 ? " track" : " tracks");
            CHECK(in.title == title);
        } else if (sel.activeTrack) {
            ++trackKinds;
            CHECK(in.kind == InspectKind::Track);
            const Track* t = c.findTrack(sel.activeTrack);
            CHECK(in.trackId == t->id && in.trackLocked == t->locked);
            CHECK(row(in, "name")->value == t->name);
            CHECK(row(in, "role")->value == roleName(t->role));
            CHECK(row(in, "channel")->value == std::to_string(t->channel + 1));
            CHECK(row(in, "instrument")->value == std::to_string(t->program) + " " + exporter::gmProgramName(t->program));
            CHECK(row(in, "notes")->value == std::to_string(t->notes.size()));
            CHECK(row(in, "mute")->value == (t->muted ? "On" : "Off"));
            CHECK(row(in, "solo")->value == (t->solo ? "On" : "Off"));
            CHECK(row(in, "lock")->value == (t->locked ? "Locked" : "Unlocked"));
            CHECK(row(in, "lock")->locked == t->locked);
            CHECK(in.canEditTrack);
            CHECK(in.title == "Track " + t->name);
        } else {
            ++nothingKinds;
            CHECK(in.kind == InspectKind::Nothing && in.title == "Nothing selected");
            CHECK(!in.canEditNotes && !in.canEditTrack);
        }
    }
    CHECK(notesKinds > 50 && trackKinds > 10 && nothingKinds > 5);
    std::printf("random selections: 300 (notes %d, track %d, nothing %d)\n", notesKinds, trackKinds, nothingKinds);
    return 0;
}

Composition fixed() {
    Composition c;
    c.title = "Fixed";
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "Bass" : "Keys";
        tr.role = t == 0 ? TrackRole::Bass : TrackRole::Piano;
        tr.program = t == 0 ? 33 : 0;
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 1920;
            n.duration = 480;
            n.pitch = 40 + t * 20 + i;
            n.velocity = 80 + i;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    Section s;
    s.label = "intro";
    s.startBar = 0;
    s.bars = 2;
    s.locked = true;
    c.sections.push_back(s);
    ChordEvent ch;
    ch.start = 0;
    ch.duration = 1920;
    ch.symbol = "C";
    ch.locked = true;
    c.chords.push_back(ch);
    return c;
}

int contractTable() {
    Composition c = fixed();
    const Track& bass = c.tracks[0];
    const Track& keys = c.tracks[1];
    // Nothing
    CHECK(inspect(c, {}).kind == InspectKind::Nothing);
    CHECK(inspectKindId(InspectKind::Range) == "range");
    // Track
    InspectorSelection st;
    st.activeTrack = bass.id;
    st.tracks = {bass.id};
    Inspection t = inspect(c, st);
    CHECK(t.kind == InspectKind::Track && t.title == "Track Bass");
    CHECK(row(t, "instrument")->value == "33 " + exporter::gmProgramName(33));
    // Range (no notes): bars 1-2
    auto tlm = tl::Timeline::build(c);
    CHECK(tlm.ok());
    auto scope = tl::selectBars(tlm.value(), c, 0, 2);
    CHECK(scope.ok());
    InspectorSelection sr = st;
    sr.range = scope.value();
    Inspection r = inspect(c, sr);
    CHECK(r.kind == InspectKind::Range);
    CHECK(r.title == "Bars 1-2");
    CHECK(row(r, "bars")->value == "1-2");
    CHECK(row(r, "notes")->value == std::to_string(scope.value().notes.size()));
    bool sectionLine = false, chordLine = false;
    for (const auto& l : r.lockLines) {
        sectionLine |= l == "Section intro is locked";
        chordLine |= l == "1 chord locked";
    }
    CHECK(sectionLine && chordLine);
    // Notes win over a range; the range is summarised
    InspectorSelection sn = sr;
    sn.notes = {bass.notes[0].id, keys.notes[1].id};
    std::sort(sn.notes.begin(), sn.notes.end());
    Inspection n = inspect(c, sn);
    CHECK(n.kind == InspectKind::Notes && n.title == "2 notes in 2 tracks");
    CHECK(n.rangeLine == "Range: bars 1-2");
    CHECK(n.canEditNotes);
    // locked note and locked track lines
    c.tracks[0].notes[0].locked = true;
    n = inspect(c, sn);
    CHECK(!n.canEditNotes && n.lockedNotes == 1);
    CHECK(std::find(n.lockLines.begin(), n.lockLines.end(), "1 of 2 notes are locked") != n.lockLines.end());
    c.tracks[0].notes[0].locked = false;
    c.tracks[1].locked = true;
    n = inspect(c, sn);
    CHECK(std::find(n.lockLines.begin(), n.lockLines.end(), "Track Keys is locked") != n.lockLines.end());
    CHECK(!n.canEditNotes);
    c.tracks[1].locked = false;
    // region lock line
    arrange::RegionLockRequest req;
    req.scope = arrange::RegionScope::Range;
    req.startBar = 1;
    req.endBar = 2;
    req.reason = "approved bridge";
    CHECK(arrange::addRegionLock(c, req).ok());
    n = inspect(c, sn);
    CHECK(std::find(n.lockLines.begin(), n.lockLines.end(), "Region lock rl1: approved bridge") != n.lockLines.end());
    CHECK(!n.canEditNotes && n.lockedNotes == 1);  // keys.notes[1] starts in bar 2
    // only missing notes, no track
    InspectorSelection sm;
    sm.notes = {999999};
    Inspection m = inspect(c, sm);
    CHECK(m.kind == InspectKind::Nothing && m.missingNotes == 1);
    return 0;
}

int edits() {
    const Composition base = fixed();
    const Track& bass = base.tracks[0];
    const std::vector<StableId> two{bass.notes[0].id, bass.notes[1].id};
    auto refused = [&](const InspectorEdit& e, const char* code) {
        Composition c = base;
        const std::string before = canon(c);
        const Status s = applyInspectorEdit(c, e);
        if (s.ok() || s.error().code != code || canon(c) != before) {
            std::fprintf(stderr, "expected %s, got %s\n", code, s.ok() ? "ok" : s.error().code.c_str());
            return false;
        }
        return true;
    };
    // velocity
    {
        Composition c = base;
        InspectorEdit e{InspectorEditKind::SetVelocity, two, 0, 96, {}};
        CHECK(applyInspectorEdit(c, e).ok());
        CHECK(c.tracks[0].notes[0].velocity == 96 && c.tracks[0].notes[1].velocity == 96);
        CHECK(c.tracks[0].notes[2].velocity == base.tracks[0].notes[2].velocity);
        CHECK(inspectorEditLabel(e) == "Set velocity of 2 notes to 96");
        CHECK(applyInspectorEdit(c, e).error().code == "inspector.no_change");
        CHECK(refused({InspectorEditKind::SetVelocity, two, 0, 0, {}}, "inspector.range"));
        CHECK(refused({InspectorEditKind::SetVelocity, two, 0, 128, {}}, "inspector.range"));
    }
    // transpose
    {
        Composition c = base;
        InspectorEdit e{InspectorEditKind::Transpose, two, 0, 2, {}};
        CHECK(applyInspectorEdit(c, e).ok());
        CHECK(c.tracks[0].notes[0].pitch == base.tracks[0].notes[0].pitch + 2);
        CHECK(inspectorEditLabel(e) == "Transpose 2 notes by +2");
        CHECK(inspectorEditLabel({InspectorEditKind::Transpose, {1}, 0, -3, {}}) == "Transpose 1 note by -3");
        CHECK(refused({InspectorEditKind::Transpose, two, 0, 0, {}}, "inspector.range"));
        CHECK(refused({InspectorEditKind::Transpose, two, 0, 25, {}}, "inspector.range"));
        CHECK(refused({InspectorEditKind::Transpose, two, 0, -24 - 1, {}}, "inspector.range"));
        Composition high = base;
        high.tracks[0].notes[0].pitch = 120;
        const std::string before = canon(high);
        CHECK(applyInspectorEdit(high, {InspectorEditKind::Transpose, two, 0, 10, {}}).error().code == "inspector.range");
        CHECK(canon(high) == before);
    }
    // lock / unlock notes
    {
        Composition c = base;
        CHECK(applyInspectorEdit(c, {InspectorEditKind::LockNotes, two, 0, 0, {}}).ok());
        CHECK(c.tracks[0].notes[0].locked && c.tracks[0].notes[1].locked);
        CHECK(applyInspectorEdit(c, {InspectorEditKind::LockNotes, two, 0, 0, {}}).error().code == "inspector.no_change");
        // locked notes refuse value edits, all or nothing
        const std::string before = canon(c);
        CHECK(applyInspectorEdit(c, {InspectorEditKind::SetVelocity, two, 0, 50, {}}).error().code == "inspector.note_locked");
        CHECK(canon(c) == before);
        CHECK(applyInspectorEdit(c, {InspectorEditKind::UnlockNotes, two, 0, 0, {}}).ok());
        CHECK(!c.tracks[0].notes[0].locked);
        CHECK(inspectorEditLabel({InspectorEditKind::UnlockNotes, {1}, 0, 0, {}}) == "Unlock 1 note");
    }
    // empty, missing
    CHECK(refused({InspectorEditKind::SetVelocity, {}, 0, 90, {}}, "inspector.empty"));
    CHECK(refused({InspectorEditKind::SetVelocity, {two[0], 999999}, 0, 90, {}}, "inspector.missing"));
    // locked track refuses note edits and rename/instrument
    {
        Composition c = base;
        c.tracks[0].locked = true;
        const std::string before = canon(c);
        CHECK(applyInspectorEdit(c, {InspectorEditKind::Transpose, two, 0, 1, {}}).error().code == "inspector.track_locked");
        CHECK(applyInspectorEdit(c, {InspectorEditKind::LockNotes, two, 0, 0, {}}).error().code == "inspector.track_locked");
        CHECK(applyInspectorEdit(c, {InspectorEditKind::RenameTrack, {}, bass.id, 0, "Low"}).error().code == "track.locked");
        CHECK(applyInspectorEdit(c, {InspectorEditKind::SetInstrument, {}, bass.id, 34, {}}).error().code == "track.locked");
        CHECK(canon(c) == before);
        CHECK(applyInspectorEdit(c, {InspectorEditKind::UnlockTrack, {}, bass.id, 0, {}}).ok());
        CHECK(!c.tracks[0].locked);
        CHECK(applyInspectorEdit(c, {InspectorEditKind::UnlockTrack, {}, bass.id, 0, {}}).error().code == "inspector.no_change");
    }
    // region lock refuses note edits with the reason
    {
        Composition c = base;
        arrange::RegionLockRequest req;
        req.scope = arrange::RegionScope::Range;
        req.startBar = 0;
        req.endBar = 1;
        req.reason = "approved intro";
        CHECK(arrange::addRegionLock(c, req).ok());
        const std::string before = canon(c);
        const Status s = applyInspectorEdit(c, {InspectorEditKind::SetVelocity, two, 0, 50, {}});
        CHECK(!s.ok() && s.error().code == "inspector.region_locked");
        CHECK(s.error().message.find("approved intro") != std::string::npos);
        CHECK(canon(c) == before);
    }
    // track edits
    {
        Composition c = base;
        InspectorEdit rn{InspectorEditKind::RenameTrack, {}, bass.id, 0, "Bass 2"};
        CHECK(applyInspectorEdit(c, rn).ok() && c.tracks[0].name == "Bass 2");
        CHECK(inspectorEditLabel(rn) == "Rename track to 'Bass 2'");
        InspectorEdit in{InspectorEditKind::SetInstrument, {}, bass.id, 34, {}};
        CHECK(applyInspectorEdit(c, in).ok() && c.tracks[0].program == 34);
        CHECK(inspectorEditLabel(in) == "Set instrument to 34");
        CHECK(applyInspectorEdit(c, {InspectorEditKind::LockTrack, {}, bass.id, 0, {}}).ok() && c.tracks[0].locked);
        CHECK(inspectorEditLabel({InspectorEditKind::LockTrack, {}, 1, 0, {}}) == "Lock track");
        CHECK(refused({InspectorEditKind::SetInstrument, {}, bass.id, 128, {}}, "inspector.range"));
        CHECK(refused({InspectorEditKind::LockTrack, {}, 999999, 0, {}}, "inspector.missing"));
    }
    static_assert(kInspectorMaxTranspose == 24);
    return 0;
}
}  // namespace

MG_TEST_MAIN(shell_inspector_check) {
    if (contractTable() || randomSelections() || edits()) return 1;
    std::printf("shell_inspector_check: OK\n");
    return 0;
}
