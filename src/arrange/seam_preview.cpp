// MG-3021: seam edit preview (see seam_preview.h).
#include "midigenesis/arrange/seam_preview.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>

#include "midigenesis/core/region_locks.h"

namespace mg::arrange {
namespace {

using R = Result<SeamPreview>;

bool isDrumTrack(const Track& t) {
    return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel;
}

// What the rules may touch: the window [a, b) and the tracks that no lock holds there.
struct Scope {
    Tick a = 0, b = 0;
    std::set<StableId> lockedTracks;
    bool editable(const Track& t) const { return !lockedTracks.count(t.id); }
    bool inWindow(const Note& n) const { return n.start >= a && n.start < b; }
};

int arrivalRootAt(const Composition& c, Tick seam) {
    for (const auto& ch : c.chords)
        if (ch.start <= seam && seam < ch.start + std::max<Tick>(ch.duration, 1)) return ((ch.root % 12) + 12) % 12;
    return ((c.key.tonic % 12) + 12) % 12;
}

// The nearest pitch (ties the lower) within 6 semitones of `from` whose pitch class is a semitone below or a whole tone
// above the arrival root.
int approachPitch(int from, int root) {
    int best = from, bestDist = 99;
    for (int d = -6; d <= 6; ++d) {
        const int p = from + d;
        if (p < 0 || p > 127) continue;
        const int pc = p % 12;
        if (pc != (root + 11) % 12 && pc != (root + 2) % 12) continue;
        if (std::abs(d) < bestDist) {
            best = p;
            bestDist = std::abs(d);
        }
    }
    return best;
}

// FR-003. Returns the moved note's new pitch per track (only tracks where a note was moved).
std::map<StableId, int> applyTension(Composition& c, const Scope& s, int root) {
    std::map<StableId, int> moved;
    for (Track& t : c.tracks) {
        if (isDrumTrack(t) || !s.editable(t)) continue;
        Note* last = nullptr;
        for (Note& n : t.notes)
            if (s.inWindow(n) && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
        if (!last || last->locked) continue;
        last->pitch = approachPitch(last->pitch, root);
        last->duration = s.b - last->start;
        moved[t.id] = last->pitch;
    }
    return moved;
}

// FR-004.
void applyTexture(Composition& c, const Scope& s) {
    const BarPosition at = c.timeMap.tickToBar(s.b - 1);
    const Tick beat = c.timeMap.ticksPerBeat(at.bar);
    const Tick eighth = std::max<Tick>(1, beat / 2);
    const double len = static_cast<double>(s.b - s.a);
    for (Track& t : c.tracks) {
        if (!s.editable(t)) continue;
        for (Note& n : t.notes) {
            if (!s.inWindow(n) || n.locked) continue;
            const double f = 1.0 + kSeamVelocityRise * static_cast<double>(n.start - s.a) / len;
            const int v = static_cast<int>(std::lround(n.velocity * f));
            n.velocity = std::min(127, std::max(n.velocity, v));
        }
        if (!isDrumTrack(t)) continue;
        std::vector<Note> fill;
        for (Tick p = std::max(s.a, s.b - beat); p < s.b; p += eighth) {
            const bool taken = std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start == p; });
            if (taken) continue;
            Note n;
            n.id = c.allocateId();
            n.start = p;
            n.duration = std::min(eighth, s.b - p);
            n.pitch = kSeamFillPitch;
            n.velocity = kSeamFillVelocity;
            fill.push_back(n);
        }
        for (auto& n : fill) t.notes.push_back(n);
        t.sortEvents();
    }
}

const Note* noteById(const Track& t, StableId id) {
    for (const auto& n : t.notes)
        if (n.id == id) return &n;
    return nullptr;
}

const Track* trackById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

TrackChange changesOf(const Track& before, const Track& after) {
    TrackChange ch;
    ch.track = after.id;
    ch.name = after.name;
    for (const auto& n : after.notes) {
        const Note* o = noteById(before, n.id);
        if (!o) {
            ++ch.added;
            continue;
        }
        ch.pitch += o->pitch != n.pitch;
        ch.length += o->duration != n.duration;
        ch.velocity += o->velocity != n.velocity;
        ch.onset += o->start != n.start;
    }
    for (const auto& n : before.notes) ch.removed += noteById(after, n.id) == nullptr;
    return ch;
}

void countTake(const Composition& song, Take& take, const Scope& s, const std::map<StableId, int>& moved) {
    take.tracks.clear();
    take.totals = TrackChange{};
    for (const auto& t : take.song.tracks) {
        const Track* o = trackById(song, t.id);
        TrackChange ch = o ? changesOf(*o, t) : TrackChange{};
        ch.track = t.id;
        ch.name = t.name;
        ch.locked = !s.editable(t);
        if (auto it = moved.find(t.id); it != moved.end()) ch.approachPitch = it->second;
        for (int TrackChange::*f : {&TrackChange::pitch, &TrackChange::length, &TrackChange::velocity, &TrackChange::onset,
                                    &TrackChange::added, &TrackChange::removed})
            take.totals.*f += ch.*f;
        take.tracks.push_back(ch);
    }
}

Json changeJson(const TrackChange& c) {
    Json j = Json::object();
    j["pitch"] = c.pitch;
    j["length"] = c.length;
    j["velocity"] = c.velocity;
    j["onset"] = c.onset;
    j["added"] = c.added;
    j["removed"] = c.removed;
    return j;
}

// The song without its notes: everything a take must keep.
std::string settingsOf(Composition c) {
    for (auto& t : c.tracks) t.notes.clear();
    c.nextId = 0;
    return toJson(c).dump();
}

std::string take(TakeKind k, const std::string& rule) { return std::string("take ") + takeKindName(k) + ": " + rule; }

Result<Scope> scopeOf(const Composition& song, const SeamPreviewOptions& o, SeamPreview& p) {
    using S = Result<Scope>;
    if (song.sections.size() < 2) return S::fail("seam.no_seam", "the song needs at least two sections to have a seam");
    if (o.seam < 1 || static_cast<std::size_t>(o.seam) >= song.sections.size())
        return S::fail("seam.range", "seam " + std::to_string(o.seam) + " is not between two sections (1.." +
                                         std::to_string(song.sections.size() - 1) + ")");
    const Section& to = song.sections[static_cast<std::size_t>(o.seam)];
    if (o.windowBars < 1 || o.windowBars > 4 || to.startBar - o.windowBars < 0)
        return S::fail("seam.window", "the edit window must be 1 to 4 bars inside the song before the seam");
    Scope s;
    s.a = song.timeMap.barToTick(to.startBar - o.windowBars);
    s.b = song.timeMap.barToTick(to.startBar);
    for (const auto& l : lockedSectionRegions(song))
        if (l.start < s.b && l.end > s.a) return S::fail("seam.locked", "section '" + l.reason + "' is locked; unlock it to preview this seam");
    auto locks = regionLocksOf(song);
    if (!locks) return S::fail(locks.error().code, locks.error().message);
    for (const auto& t : song.tracks) {
        bool held = t.locked;
        for (const auto& l : locks.value())
            if ((l.kinds & kRegionNotes) && regionLockCovers(l, t.id) && l.start < s.b && l.end > s.a) held = true;
        if (held) s.lockedTracks.insert(t.id);
    }
    p.seam = o.seam;
    p.fromSection = song.sections[static_cast<std::size_t>(o.seam - 1)].label;
    p.toSection = to.label;
    p.seamTick = s.b;
    p.windowStart = s.a;
    const int firstBar = to.startBar - o.windowBars;
    p.auditionStart = firstBar > 0 ? song.timeMap.barToTick(firstBar - 1) : 0;
    p.auditionEnd = std::max(s.b, std::min(song.endTick(), song.timeMap.barToTick(to.startBar + 1)));
    p.arrivalRoot = arrivalRootAt(song, s.b);
    return s;
}

}  // namespace

const char* takeKindName(TakeKind k) {
    switch (k) {
        case TakeKind::Untouched: return "untouched";
        case TakeKind::Tension: return "tension";
        case TakeKind::Texture: return "texture";
        case TakeKind::Combined: return "combined";
    }
    return "untouched";
}

Result<SeamPreview> seamEditPreview(const Composition& song, const SeamPreviewOptions& options) {
    SeamPreview p;
    auto scope = scopeOf(song, options, p);
    if (!scope) return R::fail(scope.error().code, scope.error().message);
    const Scope& s = scope.value();
    std::map<StableId, int> none;
    for (TakeKind k : {TakeKind::Untouched, TakeKind::Tension, TakeKind::Texture, TakeKind::Combined}) {
        Take t;
        t.kind = k;
        t.song = song;
        std::map<StableId, int> moved;
        if (k == TakeKind::Tension || k == TakeKind::Combined) moved = applyTension(t.song, s, p.arrivalRoot);
        if (k == TakeKind::Texture || k == TakeKind::Combined) applyTexture(t.song, s);
        t.auditionStart = p.auditionStart;
        t.auditionEnd = p.auditionEnd;
        countTake(song, t, s, moved);
        p.takes.push_back(std::move(t));
    }
    return p;
}

Composition auditionCopy(const Composition& take, Tick start, Tick end) {
    Composition c = take;
    for (auto& t : c.tracks) {
        std::vector<Note> kept;
        for (Note n : t.notes) {
            const Tick a = std::max(start, n.start), b = std::min(end, n.start + std::max<Tick>(n.duration, 1));
            if (a >= b) continue;
            n.start = a;
            n.duration = b - a;
            kept.push_back(n);
        }
        t.notes = std::move(kept);
    }
    return c;
}

std::string checkSeamPreview(const Composition& song, const SeamPreview& p) {
    const TakeKind order[] = {TakeKind::Untouched, TakeKind::Tension, TakeKind::Texture, TakeKind::Combined};
    if (p.takes.size() != 4) return "take untouched: order";
    for (std::size_t i = 0; i < 4; ++i)
        if (p.takes[i].kind != order[i]) return take(order[i], "order");
    SeamPreview fresh;
    SeamPreviewOptions o;
    o.seam = p.seam;
    for (int bars = 1; bars <= 4; ++bars) {  // the window the preview was made with
        o.windowBars = bars;
        auto s = scopeOf(song, o, fresh);
        if (s && fresh.windowStart == p.windowStart) break;
    }
    auto sc = scopeOf(song, o, fresh);
    if (!sc || fresh.windowStart != p.windowStart || fresh.seamTick != p.seamTick) return "take untouched: audition_window";
    const Scope& s = sc.value();
    const std::string settings = settingsOf(song);
    for (const Take& t : p.takes) {
        if (t.auditionStart != fresh.auditionStart || t.auditionEnd != fresh.auditionEnd) return take(t.kind, "audition_window");
        if (t.kind == TakeKind::Untouched) {
            if (toJson(t.song).dump() != toJson(song).dump()) return take(t.kind, "untouched");
            continue;
        }
        if (settingsOf(t.song) != settings) return take(t.kind, "settings");
        if (!regionLockViolations(song, t.song).empty()) return take(t.kind, "locks");
        for (const auto& after : t.song.tracks) {
            const Track* before = trackById(song, after.id);
            if (!before) return take(t.kind, "settings");
            for (const auto& n : before->notes) {
                const Note* m = noteById(after, n.id);
                const bool frozen = !s.inWindow(n) || n.locked || !s.editable(*before);
                if (frozen && (!m || !(*m == n))) return take(t.kind, s.inWindow(n) ? "locks" : "outside_window");
                if (!m) return take(t.kind, t.kind == TakeKind::Tension ? "tension_dimension" : "texture_dimension");
                if (t.kind == TakeKind::Tension && (m->velocity != n.velocity || m->start != n.start || m->articulation != n.articulation))
                    return take(t.kind, "tension_dimension");
                if (t.kind != TakeKind::Tension && m->velocity < n.velocity) return take(t.kind, "velocity_lowered");
                if (t.kind == TakeKind::Texture && (m->pitch != n.pitch || m->start != n.start || m->duration != n.duration))
                    return take(t.kind, "texture_dimension");
            }
            for (const auto& m : after.notes) {
                if (noteById(*before, m.id)) continue;
                if (t.kind == TakeKind::Tension) return take(t.kind, "tension_dimension");
                if (!isDrumTrack(after) || !s.inWindow(m) || m.pitch != kSeamFillPitch) return take(t.kind, "texture_dimension");
            }
        }
    }
    // The combined take is the texture rule over the tension take, and the tension and texture takes are the rules.
    Composition tension = song;
    (void)applyTension(tension, s, fresh.arrivalRoot);
    Composition texture = song;
    applyTexture(texture, s);
    Composition combined = tension;
    applyTexture(combined, s);
    if (toJson(p.takes[1].song).dump() != toJson(tension).dump()) return take(TakeKind::Tension, "tension_dimension");
    if (toJson(p.takes[2].song).dump() != toJson(texture).dump()) return take(TakeKind::Texture, "texture_dimension");
    if (toJson(p.takes[3].song).dump() != toJson(combined).dump()) return take(TakeKind::Combined, "combined");
    return {};
}

Json seamPreviewToJson(const SeamPreview& p) {
    Json j = Json::object();
    j["schema"] = kSeamPreviewSchema;
    j["seam"] = p.seam;
    j["from_section"] = p.fromSection;
    j["to_section"] = p.toSection;
    j["seam_tick"] = static_cast<std::int64_t>(p.seamTick);
    j["window_start"] = static_cast<std::int64_t>(p.windowStart);
    Json a = Json::object();
    a["start_tick"] = static_cast<std::int64_t>(p.auditionStart);
    a["end_tick"] = static_cast<std::int64_t>(p.auditionEnd);
    j["audition"] = a;
    j["arrival_root"] = p.arrivalRoot;
    Json takes = Json::array();
    for (const Take& t : p.takes) {
        Json tj = Json::object();
        tj["take"] = takeKindName(t.kind);
        tj["totals"] = changeJson(t.totals);
        const TrackChange& z = t.totals;
        tj["change"] = (z.pitch + z.length + z.velocity + z.onset + z.added + z.removed) == 0 ? "no change" : "changed";
        Json tracks = Json::array();
        for (const auto& c : t.tracks) {
            Json cj = changeJson(c);
            cj["track"] = c.name;
            cj["locked"] = c.locked;
            cj["approach_pitch"] = c.approachPitch >= 0 ? Json(c.approachPitch) : Json();
            tracks.push(cj);
        }
        tj["tracks"] = tracks;
        takes.push(tj);
    }
    j["takes"] = takes;
    j["note"] = "Each take plays over the same audition window with the song's instruments and levels; no listening result is claimed.";
    return j;
}

}  // namespace mg::arrange
