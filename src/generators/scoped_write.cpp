// MG-3575: proposals for the studio's selection writes (see scoped_write.h).
#include "midigenesis/generators/scoped_write.h"

#include <algorithm>
#include <set>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/time.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::edit {

namespace {

const Track* findTrack(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

Track* findTrack(Composition& c, StableId id) {
    for (auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

bool hasNote(const std::vector<Note>& notes, const Note& n) { return std::find(notes.begin(), notes.end(), n) != notes.end(); }

Status checkSelection(const Composition& base, StableId track, Tick a, Tick b) {
    if (a < 0 || b <= a) return Status::fail("regen.no_selection", "select a range of the song first; nothing was proposed");
    const Track* t = findTrack(base, track);
    if (!t) return Status::fail("regen.no_track", "the selected track is not in the song; nothing was proposed");
    if (t->locked) return Status::fail("regen.locked", "track '" + t->name + "' is locked; nothing was proposed");
    return okStatus();
}

// Locked sections and the notes-kind region locks: where a new note may not sound.
struct LockedSpans {
    std::vector<RegionLock> regions, sections;
    bool protects(StableId track, const Note& n) const {
        for (const auto& l : regions)
            if ((l.kinds & kRegionNotes) && regionLockCovers(l, track) && noteSoundsIn(n, l)) return true;
        for (const auto& l : sections)
            if (noteSoundsIn(n, l)) return true;
        return false;
    }
};

Result<LockedSpans> lockedSpansOf(const Composition& c) {
    auto rl = regionLocksOf(c);
    if (!rl) return Result<LockedSpans>::fail("regen.locked", "the song's region locks cannot be read (" + rl.error().message + "); nothing was proposed");
    LockedSpans s;
    s.regions = rl.value();
    s.sections = lockedSectionRegions(c);
    return s;
}

void sortByOnset(std::vector<Note>& notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
}

// Checks the result with the MG-1059 scope check and fills the counts.
Result<SelectionProposal> finish(const Composition& base, std::string baseToken, Composition result, StableId track, Tick a, Tick b,
                                 int readStartBar, int readEndBar, int leftOutProtected) {
    const Track* bt = findTrack(base, track);
    const Track* rt = findTrack(result, track);
    SelectionProposal sp;
    for (const auto& n : bt->notes)
        if (!hasNote(rt->notes, n)) ++sp.removed;
    for (const auto& n : rt->notes)
        if (!hasNote(bt->notes, n)) ++sp.added;
    RegenScope scope;
    scope.tracks = {track};
    scope.begin = a;
    scope.end = b;
    auto p = makeScopedProposal(base, std::move(baseToken), std::move(result), scope);
    if (!p) return p.error();
    sp.proposal = std::move(p.value());
    sp.readStartBar = readStartBar;
    sp.readEndBar = readEndBar;
    sp.leftOutProtected = leftOutProtected;
    return sp;
}

}  // namespace

Result<SelectionProposal> proposeSelectionRegeneration(const Composition& base, std::string baseToken, StableId track,
                                                       Tick selectionStart, Tick selectionEnd, std::uint64_t seed,
                                                       const std::optional<bool>& guardPadBass) {
    const Tick a = selectionStart, b = selectionEnd;
    if (auto st = checkSelection(base, track, a, b); !st) return st.error();
    const auto& tm = base.timeMap;
    RegenSpec spec;
    spec.tracks = {track};
    spec.startBar = tm.tickToBar(a).bar;
    const auto eb = tm.tickToBar(b);
    spec.endBar = eb.bar + (eb.tickInBar > 0 ? 1 : 0);
    const OwnedBars bars = ownedBars(base, a, b);  // MG-5404
    // The selection ends inside a bar and holds the early first note of the bar after it: the engine writes that bar too, else it keeps this note.
    const OwnedBars read = ownedBars(base, tm.barToTick(spec.startBar), tm.barToTick(spec.endBar));
    const auto& own = findTrack(base, track)->notes;
    if (std::any_of(own.begin(), own.end(), [&](const Note& n) { return bars.contains(n) && read.earlyForNext(n); })) ++spec.endBar;
    spec.seed = seed;
    spec.guardPadBass = guardPadBass;  // MG-1544
    Composition work = base;  // the engine reads and writes whole bars, on this copy only
    auto rep = regenerateRegion(work, spec);
    if (!rep) return rep.error();
    const Track* bt = findTrack(base, track);
    const Track* wt = findTrack(work, track);
    if (!wt) return Result<SelectionProposal>::fail("regen.no_track", "the regenerated copy lost the track; nothing was proposed");
    // Kept: every note of the song outside the selection, and inside it every note the engine kept (protected ones).
    std::vector<Note> retained, fresh;
    for (const auto& n : bt->notes)
        if (!bars.contains(n) || hasNote(wt->notes, n)) retained.push_back(n);
    // Taken from the copy: only new notes that belong to the selection.
    for (const auto& n : wt->notes)
        if (bars.contains(n) && !hasNote(bt->notes, n)) fresh.push_back(n);
    fitBesideKept(fresh, retained, bars);
    sortByOnset(fresh);
    RegenReport counts;
    std::vector<Note> notes = retained;
    std::vector<Note> written = resolveFreshNotes(retained, std::move(fresh), a, b, counts);
    std::vector<gen::PadBassRepair> repairs = rep.value().padBassRepairs;
    const gen::PadBassGuard guard = gen::padBassGuardOf(work);
    if (guard.covers(bt->role)) {  // MG-1544: once more beside the notes of the song that stay outside the selection
        int low = 127, high = 0;
        for (const auto& n : wt->notes) { low = std::min(low, n.pitch); high = std::max(high, n.pitch); }
        const auto& inst = theory::roleRangeInSong(base, bt->role, bt->program);
        written = gen::guardPadBassTrack(std::move(written), retained, gen::contextFromComposition(base, spec.startBar),
                                         {bt->name, bt->role, std::min(low, inst.low), std::max(high, inst.high),
                                          {{"selection", rep.value().strategies.front().second.id, spec.startBar, spec.endBar - spec.startBar}}},
                                         gen::GeneratorRegistry::builtin(), repairs);
        std::set<StableId> seen;  // a split note gets an id of its own
        for (auto& n : written)
            if (!seen.insert(n.id).second) n.id = work.allocateId();
    }
    notes.insert(notes.end(), written.begin(), written.end());
    Composition result = base;
    if (guardPadBass) gen::storePadBassGuard(result, guard);
    Track* rt = findTrack(result, track);
    rt->notes = std::move(notes);
    rt->sortEvents();
    result.nextId = std::max(result.nextId, work.nextId);  // the new notes keep the ids the copy gave them
    auto sp = finish(base, std::move(baseToken), std::move(result), track, a, b, spec.startBar, spec.endBar, rep.value().leftOutProtected);
    if (sp) sp.value().padBassRepairs = std::move(repairs);
    if (sp && sp.value().added == 0 && sp.value().removed == 0)
        return Result<SelectionProposal>::fail("regen.unchanged", "the engine wrote no new note inside the selection; nothing was proposed");
    return sp;
}

Result<SelectionProposal> proposeExtensionInsert(const Composition& base, std::string baseToken, StableId track,
                                                 Tick selectionStart, Tick selectionEnd, std::vector<Note> fresh) {
    const Tick a = selectionStart, b = selectionEnd;
    if (auto st = checkSelection(base, track, a, b); !st) return st.error();
    auto spans = lockedSpansOf(base);
    if (!spans) return spans.error();
    std::vector<Note> inside;
    int leftOut = 0;
    for (Note n : fresh) {
        if (n.start < a || n.start >= b || n.duration <= 0) continue;
        n.duration = std::min(n.duration, b - n.start);
        n.locked = false;
        n.id = 0;
        if (spans.value().protects(track, n)) {
            ++leftOut;
            continue;
        }
        inside.push_back(n);
    }
    sortByOnset(inside);
    const Track* bt = findTrack(base, track);
    RegenReport counts;
    auto kept = resolveFreshNotes(bt->notes, std::move(inside), a, b, counts);
    if (kept.empty())
        return Result<SelectionProposal>::fail("extension.empty", "the extension returned no note that fits inside the selection" +
                                                                       std::string(leftOut > 0 ? " outside locked material" : "") + "; nothing was proposed");
    Composition result = base;
    Track* rt = findTrack(result, track);
    for (Note n : kept) {
        n.id = result.allocateId();
        rt->notes.push_back(n);
    }
    rt->sortEvents();
    const auto& tm = base.timeMap;
    const auto eb = tm.tickToBar(b);
    return finish(base, std::move(baseToken), std::move(result), track, a, b, tm.tickToBar(a).bar, eb.bar + (eb.tickInBar > 0 ? 1 : 0), leftOut);
}

std::string selectionProposalText(const Composition& base, const SelectionProposal& p) {
    const auto& s = p.proposal.scope;
    const Track* t = s.tracks.empty() ? nullptr : findTrack(base, s.tracks.front());
    std::string text = "Proposal for " + (t ? "'" + t->name + "'" : std::string("the track")) + ": selection " +
                       formatPosition(base.timeMap.positionAt(s.begin)) + " to " + formatPosition(base.timeMap.positionAt(s.end)) +
                       ", the engine read bars " + std::to_string(p.readStartBar + 1) + "-" + std::to_string(p.readEndBar) + "; " +
                       std::to_string(p.added) + " notes added, " + std::to_string(p.removed) + " removed";
    if (p.leftOutProtected > 0) text += ", " + std::to_string(p.leftOutProtected) + " left out because of locks";
    for (const auto& r : p.padBassRepairs) text += "; " + gen::padBassRepairText(r);  // MG-1544
    return text + ". Nothing is changed until you accept it.";
}

Result<ScopedProposal> adoptVariant(const Composition& base, std::string baseToken, const Composition& variant) {
    bool sameTracks = base.tracks.size() == variant.tracks.size();
    for (std::size_t i = 0; sameTracks && i < base.tracks.size(); ++i) sameTracks = base.tracks[i].id == variant.tracks[i].id;
    if (!sameTracks)
        return Result<ScopedProposal>::fail("variant.other_song", "this candidate is not a version of the open song (its parts differ); nothing was changed");
    Composition result = base;
    RegenScope scope;
    Tick last = 0;
    for (std::size_t i = 0; i < base.tracks.size(); ++i) {
        for (const auto& n : base.tracks[i].notes) last = std::max(last, n.start);
        for (const auto& n : variant.tracks[i].notes) last = std::max(last, n.start);
    }
    // MG-3579 (second read F4): protected notes of the song (note locks, notes region locks, locked sections) stay as
    // they are. A variant note with the same content as one of them (pitch, start, length, velocity on the same track;
    // the variant's copy has other ids) is that note; a variant note that would sound in a locked range is skipped. The
    // rest of the adoption goes ahead instead of failing on a lock.
    auto regions = regionLocksOf(base);
    if (!regions) return Result<ScopedProposal>::fail("regen.locked", "the song's region locks cannot be read (" + regions.error().message +
                                                                         "); nothing was changed");
    const auto sections = lockedSectionRegions(base);
    const auto inLockedRange = [&](StableId track, const Note& n) {
        for (const auto& l : regions.value())
            if ((l.kinds & kRegionNotes) && regionLockCovers(l, track) && noteSoundsIn(n, l)) return true;
        for (const auto& l : sections)
            if (noteSoundsIn(n, l)) return true;
        return false;
    };
    const auto sameContent = [](const Note& a, const Note& b) {
        return a.pitch == b.pitch && a.start == b.start && a.duration == b.duration && a.velocity == b.velocity;
    };
    for (std::size_t i = 0; i < base.tracks.size(); ++i) {
        const Track& bt = base.tracks[i];
        const Track& vt = variant.tracks[i];
        if (bt.notes == vt.notes) continue;
        std::vector<Note> notes, kept;
        for (const auto& n : bt.notes)
            if (n.locked || inLockedRange(bt.id, n)) kept.push_back(n);
        notes = kept;
        const StableId firstFree = result.nextId;  // given back when the track is not adopted
        for (Note n : vt.notes) {
            if (std::any_of(kept.begin(), kept.end(), [&](const Note& k) { return sameContent(k, n); })) continue;
            if (inLockedRange(bt.id, n)) continue;
            if (!hasNote(bt.notes, n)) n.id = result.allocateId();  // ids of the variant's copy are not the song's
            notes.push_back(n);
        }
        Track adopted = bt;
        adopted.notes = std::move(notes);
        adopted.sortEvents();
        Track before = bt;
        before.sortEvents();
        if (adopted.notes == before.notes) {  // only protected notes differed
            result.nextId = firstFree;
            continue;
        }
        result.tracks[i].notes = std::move(adopted.notes);
        scope.tracks.push_back(bt.id);
    }
    if (scope.tracks.empty()) return Result<ScopedProposal>::fail("variant.unchanged", "this variant changes no note of the song; nothing was changed");
    std::stable_sort(scope.tracks.begin(), scope.tracks.end());
    scope.begin = 0;
    scope.end = last + 1;
    return makeScopedProposal(base, std::move(baseToken), std::move(result), scope);
}

}  // namespace mg::edit
