// Locks in a composer session (MG-3947).
#include "midigenesis/orchestration/session_locks.h"

#include <algorithm>
#include <iterator>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/orchestration/lock_check.h"

namespace mg::orch {

namespace {

constexpr std::size_t kMaxNamed = 8;            // broken locks named in one refusal
constexpr std::size_t kMaxReasonList = 600;     // characters of the list in a refusal

std::string firstError(const std::vector<mgl::Diagnostic>& diagnostics) {
    for (const auto& d : diagnostics)
        if (d.severity == mgl::Severity::Error) return d.message;
    return "the plan does not compile over the song";
}

Track* counterpart(const Track& of, const Composition& song, Composition& in) {
    auto count = [](const Composition& c, auto&& same) { return std::count_if(c.tracks.begin(), c.tracks.end(), same); };
    auto byId = [&](const Track& t) { return t.id == of.id; };
    auto byName = [&](const Track& t) { return t.name == of.name; };
    if (of.id != 0 && count(song, byId) == 1 && count(in, byId) == 1) return &*std::find_if(in.tracks.begin(), in.tracks.end(), byId);
    if (count(song, byName) == 1 && count(in, byName) == 1) return &*std::find_if(in.tracks.begin(), in.tracks.end(), byName);
    return nullptr;
}

}  // namespace

SongCompile compileOverSong(const mgl::Document& plan, mgl::CompileOptions options, const Composition& song) {
    SongCompile out;
    options.base = nullptr;
    if (!mgl::compositionHasLocks(song)) {
        out.made = mgl::compile(plan, options);
        return out;
    }
    if (!regionLocksOf(song).ok()) {
        out.lockReason = "the region locks of this song cannot be read, so nobody can tell what is protected";
        return out;
    }
    options.base = &song;
    out.made = mgl::compile(plan, options);
    if (out.made.ok()) {
        const auto broken = brokenLocks(song, *out.made.composition);
        for (std::size_t i = 0; i < broken.size() && i < kMaxNamed; ++i) out.lockReason += (i == 0 ? "" : "; ") + broken[i];
        if (broken.size() > kMaxNamed) out.lockReason += " and " + std::to_string(broken.size() - kMaxNamed) + " more";
        if (!broken.empty()) out.made.composition.reset();
        return out;
    }
    options.base = nullptr;
    if (mgl::compile(plan, options).ok())
        out.lockReason = firstError(out.made.diagnostics) + ". Locked in this song: " + lockedMusicText(song, kMaxReasonList);
    return out;
}

std::string lockNote(const Composition& song) {
    static const std::string before = "\n\nLocked music (the person keeps it as it is; a change to it is refused): ";
    static const std::string after = ". Propose changes to other music only.";
    const std::string locked = lockedMusicText(song, kMaxLockNote - before.size() - after.size());
    return locked.empty() ? std::string() : before + locked + after;
}

ai::StructuredResponse LockNotedProvider::send(const ai::StructuredRequest& req) {
    ai::StructuredRequest noted = req;
    noted.system += note_;
    return inner_.send(noted);
}

Composition withLocksOf(const Composition& song, Composition result) {
    for (const Track& was : song.tracks) {
        const bool lockedNotes = std::any_of(was.notes.begin(), was.notes.end(), [](const Note& n) { return n.locked; });
        if (!was.locked && !lockedNotes) continue;
        Track* now = counterpart(was, song, result);
        if (!now) continue;
        now->locked = now->locked || was.locked;
        for (const Note& n : was.notes)
            if (n.locked)
                for (Note& other : now->notes)
                    if (other.id == n.id) other.locked = true;
    }
    for (std::size_t i = 0; i < std::min(song.chords.size(), result.chords.size()); ++i)
        if (song.chords[i].locked && song.chords[i].start == result.chords[i].start && song.chords[i].symbol == result.chords[i].symbol)
            result.chords[i].locked = true;
    for (const Section& was : song.sections)
        if (was.locked)
            for (Section& now : result.sections)
                if (now.label == was.label && now.startBar == was.startBar) now.locked = true;
    if (const auto regions = song.metadata.find(kRegionLocksKey); regions != song.metadata.end()) result.metadata[kRegionLocksKey] = regions->second;
    return result;
}

bool onlyLocksAdded(const Composition& before, const Composition& after) {
    if (before.tracks.size() != after.tracks.size() || before.chords.size() != after.chords.size() || before.sections.size() != after.sections.size())
        return false;
    bool added = false, cleared = false;
    auto takeBack = [&](bool was, bool& now) {
        added = added || (now && !was);
        cleared = cleared || (was && !now);
        now = was;
    };
    Composition rest = after;  // `after` with the locks of `before`
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        const Track& was = before.tracks[i];
        Track& now = rest.tracks[i];
        if (was.notes.size() != now.notes.size()) return false;
        takeBack(was.locked, now.locked);
        for (std::size_t k = 0; k < was.notes.size(); ++k) takeBack(was.notes[k].locked, now.notes[k].locked);
    }
    for (std::size_t i = 0; i < before.chords.size(); ++i) takeBack(before.chords[i].locked, rest.chords[i].locked);
    for (std::size_t i = 0; i < before.sections.size(); ++i) takeBack(before.sections[i].locked, rest.sections[i].locked);
    const auto was = regionLockSummaryKeys(before), now = regionLockSummaryKeys(after);
    for (const auto& key : was) cleared = cleared || std::find(now.begin(), now.end(), key) == now.end();
    added = added || now.size() > was.size();
    rest.metadata.erase(kRegionLocksKey);
    if (const auto regions = before.metadata.find(kRegionLocksKey); regions != before.metadata.end()) rest.metadata[kRegionLocksKey] = regions->second;
    return added && !cleared && toJson(rest).dump() == toJson(before).dump();
}

}  // namespace mg::orch
