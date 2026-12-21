// MG-3834: a drum fill in the bar before a section (see section_fill.h).
#include "midigenesis/arrange/section_fill.h"

#include <algorithm>
#include <tuple>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {
namespace {

const std::string kFillEngine = "pc_tom_fill";

bool isDrums(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion; }

const Track* trackOf(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

// The name of a section or notes lock that reaches into [a, b) on the track; "" when none does.
Result<std::string> lockOver(const Composition& c, StableId track, Tick a, Tick b) {
    for (const auto& l : lockedSectionRegions(c))
        if (l.start < b && l.end > a) return "section '" + l.reason + "'";
    auto locks = regionLocksOf(c);
    if (!locks) return locks.error();
    for (const auto& l : locks.value())
        if ((l.kinds & kRegionNotes) && regionLockCovers(l, track) && l.start < b && l.end > a)
            return "lock " + l.id + (l.reason.empty() ? "" : " (" + l.reason + ")");
    return std::string();
}

// The part's notes that start in [a, b), without their ids.
std::vector<Note> notesIn(const Track& t, Tick a, Tick b) {
    std::vector<Note> out;
    for (Note n : t.notes)
        if (n.start >= a && n.start < b) {
            n.id = 0;
            out.push_back(n);
        }
    std::sort(out.begin(), out.end(), [](const Note& x, const Note& y) {
        return std::tie(x.start, x.pitch, x.duration, x.velocity) < std::tie(y.start, y.pitch, y.duration, y.velocity);
    });
    return out;
}

// The tom fill as a one-bar engine. The catalogue engine plans at least two bars, each of them a complete fill, so it is asked
// for the bar and the one after, and only what starts in the bar is used.
gen::GeneratorRegistry oneBarFill() {
    gen::GeneratorRegistry reg;
    const auto& catalogue = gen::GeneratorRegistry::builtin();
    if (auto info = catalogue.info(kFillEngine))
        (void)reg.add(info.value(), [&catalogue](const gen::StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> {
            gen::StrategyInput two = in;
            two.bars = 2;
            auto notes = catalogue.run(kFillEngine, two, rng);
            if (!notes) return notes.error();
            const Tick end = in.ctx.barTick(in.startBar + 1);
            std::erase_if(notes.value(), [end](const Note& n) { return n.start >= end; });
            return notes;
        });
    return reg;
}

}  // namespace

std::string SectionFillPreview::label() const {
    return "Drum fill before " + section + " (bar " + std::to_string(bar) + ")";
}

std::string SectionFillPreview::text() const {
    std::string s = "Drum fill in bar " + std::to_string(bar) + ", before " + section + ".\nPart: " + part + ". Variation: " +
                    std::to_string(request.seed) + ".\nNotes added: " + std::to_string(added) + ". Notes removed: " + std::to_string(removed) + ".";
    if (keptLocked > 0) s += "\nLocked notes kept in the bar: " + std::to_string(keptLocked) + ".";
    return s + "\nEvery other bar and part stays as it is.";
}

std::vector<StableId> drumParts(const Composition& song) {
    std::vector<StableId> out;
    for (const auto& t : song.tracks)
        if (isDrums(t)) out.push_back(t.id);
    return out;
}

StableId defaultDrumPart(const Composition& song) {
    StableId first = 0;
    for (const auto& t : song.tracks) {
        if (!isDrums(t)) continue;
        if (!t.locked) return t.id;
        if (first == 0) first = t.id;
    }
    return first;
}

Result<SectionFillPreview> previewSectionFill(const Composition& song, const SectionFillRequest& request) {
    using R = Result<SectionFillPreview>;
    if (request.section >= song.sections.size()) return R::fail("fill.section", "the song has no such section");
    const Section& sec = song.sections[request.section];
    if (sec.startBar < 1) return R::fail("fill.no_bar_before", "'" + sec.label + "' starts the song; there is no bar before it for a fill");
    if (drumParts(song).empty()) return R::fail("fill.no_drum_part", "the song has no drum part to write a fill in");
    const Track* part = trackOf(song, request.track);
    if (!part || !isDrums(*part)) return R::fail("fill.not_drums", "choose a drum part for the fill");
    if (part->locked) return R::fail("regen.locked", "the part '" + part->name + "' is locked; unlock it to write a fill");
    const Tick a = song.timeMap.barToTick(sec.startBar - 1), b = song.timeMap.barToTick(sec.startBar);
    auto lock = lockOver(song, part->id, a, b);
    if (!lock) return lock.error();
    if (!lock.value().empty())
        return R::fail("regen.locked", "bar " + std::to_string(sec.startBar) + " is locked by " + lock.value() + "; unlock it to write a fill");

    SectionFillPreview p;
    p.request = request;
    p.result = song;
    edit::RegenSpec spec;
    spec.tracks = {part->id};
    spec.startBar = sec.startBar - 1;
    spec.endBar = sec.startBar;
    spec.seed = request.seed;
    spec.strategy = kFillEngine;
    auto report = edit::regenerateRegion(p.result, spec, oneBarFill());
    if (!report) return report.error();
    if (notesIn(*part, a, b) == notesIn(*trackOf(p.result, part->id), a, b))
        return R::fail("fill.unchanged", "bar " + std::to_string(sec.startBar) + " already has these notes; try another variation");
    p.baseFingerprint = tl::songFingerprint(song);
    p.bar = sec.startBar;
    p.section = sec.label;
    p.part = part->name;
    p.added = report.value().notesAdded;
    p.removed = report.value().notesRemoved;
    p.keptLocked = int(std::count_if(part->notes.begin(), part->notes.end(), [&](const Note& n) { return n.locked && n.start >= a && n.start < b; }));
    return p;
}

Status commitSectionFill(Composition& song, const SectionFillPreview& preview) {
    if (tl::songFingerprint(song) != preview.baseFingerprint)
        return Status::fail("fill.stale_preview", "the song changed since this fill was previewed; preview it again");
    song = preview.result;
    return okStatus();
}

}  // namespace mg::arrange
