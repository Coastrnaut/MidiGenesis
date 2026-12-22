#include "midigenesis/pianoroll/sound_cues.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/pianoroll/keyboard.h"

namespace mg::roll {
namespace {

bool lockedByRegion(const Composition& c, StableId trackId, Tick start, Tick end) {
    const auto stored = regionLocksOf(c);
    if (!stored) return true;
    const auto covers = [&](const RegionLock& l) {
        return (l.kinds & kRegionNotes) && regionLockCovers(l, trackId) && l.start < end && start < l.end;
    };
    const std::vector<RegionLock> sections = lockedSectionRegions(c);
    return std::any_of(stored.value().begin(), stored.value().end(), covers) || std::any_of(sections.begin(), sections.end(), covers);
}

GridDivision stepDivision(const SnapSettings& snap) { return snap.enabled ? snap.division : beatDivision(); }

struct Tone {
    double hertz = 0, seconds = 0, gapAfter = 0, level = 0;
};

std::vector<Tone> tonesOf(PlaceKind kind) {
    switch (kind) {
        case PlaceKind::Locked: return {{440, 0.045, 0.045, 0.25}, {440, 0.045, 0, 0.25}};
        case PlaceKind::Note: return {{880, 0.07, 0, 0.25}};
        case PlaceKind::Rest: break;
    }
    return {{220, 0.12, 0, 0.15}};
}

}  // namespace

std::optional<Place> placeAt(const Composition& c, StableId trackId, Tick start, Tick end) {
    const auto track = std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == trackId; });
    if (track == c.tracks.end()) return std::nullopt;
    Place p{PlaceKind::Rest, start, end, trackId, 0, 0};
    bool lockedNote = false;
    const Note* first = nullptr;
    for (const Note& n : track->notes) {
        if (n.start >= end || n.start + std::max<Tick>(n.duration, 1) <= start) continue;
        lockedNote = lockedNote || n.locked;
        // The note that starts first; of a chord the highest, as the note cursor of the roll reads it.
        if (!first || n.start < first->start || (n.start == first->start && n.pitch > first->pitch)) first = &n;
    }
    if (first) {
        p.kind = PlaceKind::Note;
        p.noteId = first->id;
        p.pitch = first->pitch;
    }
    if (track->locked || lockedNote || lockedByRegion(c, trackId, start, end)) p.kind = PlaceKind::Locked;
    return p;
}

Tick songEndTick(const Composition& c) {
    Tick end = 0;
    for (const Track& t : c.tracks)
        for (const Note& n : t.notes) end = std::max(end, n.start + std::max<Tick>(n.duration, 1));
    for (const auto& s : c.sections) end = std::max(end, c.timeMap.barToTick(s.startBar + s.bars));
    for (const auto& ch : c.chords) end = std::max(end, ch.start + ch.duration);
    return end;
}

TickRange stepAround(const Composition& c, const SnapSettings& snap, Tick at) {
    const GridDivision d = stepDivision(snap);
    at = std::max<Tick>(0, at);
    return {gridFloor(at, d, c.timeMap), gridNext(at, d, c.timeMap)};
}

std::optional<Tick> listenStep(const Composition& c, const SnapSettings& snap, Tick at, int direction) {
    const TickRange here = stepAround(c, snap, at);
    if (direction > 0) return here.end < songEndTick(c) ? std::optional<Tick>(here.end) : std::nullopt;
    return here.begin > 0 ? std::optional<Tick>(stepAround(c, snap, here.begin - 1).begin) : std::nullopt;
}

std::string placeText(const Composition& c, const Place& p) {
    const BarPosition bar = c.timeMap.tickToBar(p.start);
    const Tick beat = c.timeMap.ticksPerBeat(bar.bar);
    std::string text = "Bar " + std::to_string(bar.bar + 1) + " beat " + std::to_string(bar.tickInBar / beat + 1);
    const std::string note = p.noteId ? "note " + keyLabel(p.pitch) + " (" + std::to_string(p.pitch) + ")" : std::string();
    if (p.kind == PlaceKind::Locked) return text + ": locked" + (note.empty() ? "" : ", " + note) + ".";
    return text + ": " + (p.kind == PlaceKind::Note ? note : "rest") + ".";
}

audio::Buffer cueSound(PlaceKind kind) {
    audio::Buffer b;
    const double rate = b.sampleRate;
    for (const Tone& tone : tonesOf(kind)) {
        const auto frames = static_cast<std::size_t>(tone.seconds * rate);
        const double fade = 0.005 * rate;  // 5 ms in and out: no click
        for (std::size_t i = 0; i < frames; ++i) {
            const double edge = std::min({1.0, double(i) / fade, double(frames - 1 - i) / fade});
            const auto s = static_cast<float>(tone.level * edge * std::sin(2 * std::numbers::pi * tone.hertz * double(i) / rate));
            b.samples.insert(b.samples.end(), 2, s);
        }
        b.samples.insert(b.samples.end(), 2 * static_cast<std::size_t>(tone.gapAfter * rate), 0.0f);
    }
    return b;
}

}  // namespace mg::roll
