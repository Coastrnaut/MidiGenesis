// Locks in a composer session (MG-3947).
#include "midigenesis/orchestration/session_locks.h"

#include <algorithm>
#include <iterator>
#include <vector>

#include "midigenesis/core/reference_licence.h"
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
        if (out.made.ok()) keepSongRights(*out.made.composition, song);  // MG-4351; with locks the compiler does it (its base)
        return out;
    }
    if (!regionLocksOf(song).ok()) {
        out.lockReason = kRegionLocksUnreadable;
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

ai::StructuredRequest LockNotedProvider::noted(ai::StructuredRequest req) const {
    req.system += note_;
    return req;
}

ai::StructuredResponse LockNotedProvider::send(const ai::StructuredRequest& req) { return inner_.send(noted(req)); }

std::optional<ai::ProviderFailure> LockNotedProvider::refusalBeforeSend(const ai::StructuredRequest& req) const {
    return inner_.refusalBeforeSend(noted(req));
}

Composition withLocksOf(const Composition& song, Composition result) {
    for (Track& t : result.tracks) {
        t.locked = false;
        for (Note& n : t.notes) n.locked = false;
    }
    for (auto& chord : result.chords) chord.locked = false;
    for (Section& section : result.sections) section.locked = false;
    result.metadata.erase(kRegionLocksKey);
    for (const Track& was : song.tracks) {
        const bool lockedNotes = std::any_of(was.notes.begin(), was.notes.end(), [](const Note& n) { return n.locked; });
        if (!was.locked && !lockedNotes) continue;
        Track* now = counterpart(was, song, result);
        if (!now) continue;
        now->locked = was.locked;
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

bool onlyLocksDiffer(const Composition& before, const Composition& after) {
    const Composition noLocks;
    return toJson(withLocksOf(noLocks, before)).dump() == toJson(withLocksOf(noLocks, after)).dump();
}

}  // namespace mg::orch
