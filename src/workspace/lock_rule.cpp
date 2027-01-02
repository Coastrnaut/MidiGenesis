// The lock rule for one step of a song (MG-3931). See include/midigenesis/workspace/lock_rule.h.
#include "midigenesis/workspace/lock_rule.h"

#include <algorithm>
#include <map>
#include <optional>
#include <utility>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/scope_check.h"

namespace mg::ws {

namespace {

// Lock-item keys ("track:X", "note:N", "section:L") of a summary, in orch::lockViolations notation. Chords are keyed by
// chordLockKeys (MG-4688 research recheck: by place and content, not by their number in the list).
std::set<std::string> lockKeys(const orch::LockSummary& l) {
    std::set<std::string> out;
    for (const auto& t : l.tracks) out.insert("track:" + t);
    for (auto n : l.notes) out.insert("note:" + std::to_string(n));
    for (const auto& s : l.sections) out.insert("section:" + s);
    for (const auto& r : l.regions) out.insert("region:" + r);  // MG-443
    return out;
}

// Two chords are the same chord when everything but the lock mark is equal: place, length, symbol, notes and bass.
bool sameChord(ChordEvent a, ChordEvent b) {
    a.locked = b.locked = false;
    return a == b;
}

// For each chord of `after`, the index of the same chord in `before` (each used once, first unused), or none.
std::vector<std::optional<std::size_t>> matchChords(const Composition& before, const Composition& after) {
    std::vector<bool> used(before.chords.size(), false);
    std::vector<std::optional<std::size_t>> out(after.chords.size());
    for (std::size_t j = 0; j < after.chords.size(); ++j)
        for (std::size_t i = 0; i < before.chords.size(); ++i)
            if (!used[i] && sameChord(before.chords[i], after.chords[j])) {
                used[i] = true;
                out[j] = i;
                break;
            }
    return out;
}

// MG-4688 (research second read): `matchChords`, then each locked chord of `after` left without a match takes a locked
// chord of `before` left without one: first the one at the same start, otherwise the next in order. So a locked chord
// whose content changed while it stays locked keeps its key (no lock change; its content is checked as an edit).
std::vector<std::optional<std::size_t>> pairChords(const Composition& before, const Composition& after) {
    auto out = matchChords(before, after);
    std::vector<bool> used(before.chords.size(), false);
    for (const auto& m : out)
        if (m) used[*m] = true;
    for (std::size_t j = 0; j < after.chords.size(); ++j) {
        if (out[j] || !after.chords[j].locked) continue;
        std::optional<std::size_t> pick;
        for (std::size_t i = 0; i < before.chords.size() && !pick; ++i)
            if (!used[i] && before.chords[i].locked && before.chords[i].start == after.chords[j].start) pick = i;
        for (std::size_t i = 0; i < before.chords.size() && !pick; ++i)
            if (!used[i] && before.chords[i].locked) pick = i;
        if (pick) {
            used[*pick] = true;
            out[j] = pick;
        }
    }
    return out;
}

// MG-4688 (research recheck): the locked chords as keys. A chord of `before` is "chord:I" (its index in `before`); a chord
// of `after` that is the same chord keeps that key, so adding or deleting a chord in front of it changes no key; a locked
// chord of `after` with no same chord in `before` is "chordat:J" (its index in `after`).
std::pair<std::set<std::string>, std::set<std::string>> chordLockKeys(const Composition& before, const Composition& after) {
    std::set<std::string> b, a;
    for (std::size_t i = 0; i < before.chords.size(); ++i)
        if (before.chords[i].locked) b.insert("chord:" + std::to_string(i));
    const auto match = pairChords(before, after);
    for (std::size_t j = 0; j < after.chords.size(); ++j)
        if (after.chords[j].locked) a.insert(match[j] ? "chord:" + std::to_string(*match[j]) : "chordat:" + std::to_string(j));
    return {b, a};
}

// RP-179 C07 #6: `after` with the lock marks of `before` on the material both hold (tracks by identity key, notes by id,
// chords by index, sections by label, the stored region locks), so orch::lockViolations(before, result) names exactly the
// material locked in `before` whose content, not only its lock, differs in `after`. MG-4688: chords by place and
// content, so a chord added or deleted in front of a locked chord does not move its mark to another chord.
Composition withLockMarksOf(Composition after, const Composition& before) {
    std::map<std::string, bool> tracks;
    std::map<StableId, bool> notes;
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        tracks[orch::trackIdentityKey(before, i)] = before.tracks[i].locked;
        for (const auto& n : before.tracks[i].notes) notes[n.id] = n.locked;
    }
    std::vector<std::string> keys;
    for (std::size_t i = 0; i < after.tracks.size(); ++i) keys.push_back(orch::trackIdentityKey(after, i));
    for (std::size_t i = 0; i < after.tracks.size(); ++i) {
        Track& t = after.tracks[i];
        if (auto it = tracks.find(keys[i]); it != tracks.end()) t.locked = it->second;
        for (auto& n : t.notes)
            if (auto it = notes.find(n.id); it != notes.end()) n.locked = it->second;
    }
    const auto match = pairChords(before, after);
    for (std::size_t j = 0; j < after.chords.size(); ++j)
        if (match[j]) after.chords[j].locked = before.chords[*match[j]].locked;
    for (auto& sec : after.sections) {
        // The section at the same place, otherwise the only one of that name (MG-3561: two may be called "Chorus").
        const Section* same = nullptr;
        std::size_t named = 0;
        for (const auto& b : before.sections) {
            if (b.label != sec.label) continue;
            ++named;
            if (!same || (b.startBar == sec.startBar && b.bars == sec.bars)) same = &b;
        }
        if (same && (named == 1 || (same->startBar == sec.startBar && same->bars == sec.bars))) sec.locked = same->locked;
    }
    if (auto it = before.metadata.find(kRegionLocksKey); it != before.metadata.end()) after.metadata[kRegionLocksKey] = it->second;
    else after.metadata.erase(kRegionLocksKey);
    return after;
}

// `after` with the mute, solo and group of each locked track as in `before`.
Composition withListeningAidsOf(Composition after, const Composition& before) {
    std::map<std::string, const Track*> locked;
    for (std::size_t i = 0; i < before.tracks.size(); ++i)
        if (before.tracks[i].locked) locked[orch::trackIdentityKey(before, i)] = &before.tracks[i];
    for (std::size_t i = 0; i < after.tracks.size(); ++i) {
        const auto it = locked.find(orch::trackIdentityKey(after, i));
        if (it == locked.end()) continue;
        after.tracks[i].muted = it->second->muted;
        after.tracks[i].solo = it->second->solo;
        after.tracks[i].group = it->second->group;
    }
    return after;
}

bool isIdentityKey(const std::string& k) { return k.rfind("trackid:", 0) == 0 || k.rfind("trackname:", 0) == 0 || k.rfind("sectionat:", 0) == 0; }

// MG-4841: the locks in `keys` as `song` names them. A track or section whose name another one shares is named by its place, from the
// identity keys that are only in `in`: "track 'Lead' (id 5), section 'Chorus' at bar 5". `everyPart`: also the parts with a name of their own.
std::string changedLocksText(const Composition& song, std::vector<std::string> keys, const std::set<std::string>& in, const std::set<std::string>& notIn, bool everyPart) {
    std::string placed;
    const auto add = [&](const std::string& identity, const std::string& key, std::ptrdiff_t sameName, const std::string& text) {
        if (!in.count(identity) || notIn.count(identity) || (sameName < 2 && !everyPart)) return;
        std::erase(keys, key);
        placed += (placed.empty() ? "" : ", ") + text;
    };
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track& t = song.tracks[i];
        if (t.locked)
            add(orch::trackIdentityKey(song, i), "track:" + t.name, std::count_if(song.tracks.begin(), song.tracks.end(), [&](const Track& x) { return x.name == t.name; }),
                "track " + laneLabel(song, i));
    }
    for (const auto& s : song.sections)
        if (s.locked)
            add(orch::sectionLockKey(s), "section:" + s.label, std::count_if(song.sections.begin(), song.sections.end(), [&](const Section& x) { return x.label == s.label; }),
                "section '" + s.label + "' at bar " + std::to_string(s.startBar + 1));
    const std::string usual = describeLockViolations(song, keys);
    return usual + (usual.empty() || placed.empty() ? "" : ", ") + placed;
}

// "clears track:Lead" and "sets section:Chorus": what a step does to the locks, without the identity keys.
std::string lockChangeText(const Composition& before, const Composition& after, const LockDelta& delta) {
    const auto only = [](const std::set<std::string>& in, const std::set<std::string>& notIn) {
        std::vector<std::string> out;
        for (const auto& k : in)
            if (!notIn.count(k) && !isIdentityKey(k)) out.push_back(k);
        return out;
    };
    const auto cleared = only(delta.before, delta.after);
    auto set = only(delta.after, delta.before);
    // MG-4688: a chord that is locked now is named by its place in `after` (its key may be its number in `before`).
    const auto match = pairChords(before, after);
    for (auto& k : set) {
        if (k.rfind("chordat:", 0) == 0) {
            k = "chord:" + k.substr(8);
        } else if (k.rfind("chord:", 0) == 0) {
            const std::size_t i = std::stoul(k.substr(6));
            for (std::size_t j = 0; j < match.size(); ++j)
                if (match[j] && *match[j] == i) k = "chord:" + std::to_string(j);
        }
    }
    const bool onlyIdentity = cleared.empty() && set.empty();  // MG-4841: as when a lock moves between two tracks of one name
    const std::string gone = changedLocksText(before, cleared, delta.before, delta.after, onlyIdentity);
    const std::string added = changedLocksText(after, set, delta.after, delta.before, onlyIdentity);
    std::string out;
    if (!gone.empty()) out += "clears " + gone;
    if (!added.empty()) out += (out.empty() ? "sets " : " and sets ") + added;
    return out.empty() ? out : "; this change " + out;
}

// MG-4688: the locked material as a person knows it: a chord by its name and bar, not by its number in the list.
std::string materialText(const Composition& before, const std::vector<std::string>& violations) {
    std::string out;
    for (const auto& v : violations) {
        const std::size_t i = v.rfind("chord:", 0) == 0 ? std::stoul(v.substr(6)) : before.chords.size();
        out += (out.empty() ? "" : ", ") +
               (i < before.chords.size() ? "chord " + before.chords[i].symbol + " in bar " + std::to_string(before.timeMap.tickToBar(before.chords[i].start).bar + 1)
                                         : describeLockViolations(before, {v}));
    }
    return out;
}

// "; " and the words for each broken lock whose key alone says too little: a note in another track (MG-4820).
std::string inWords(const Composition& before, const Composition& after, const std::vector<std::string>& violations) {
    constexpr std::size_t kMostNamed = 8;
    std::vector<std::string> named;
    for (const auto& key : violations)
        if (auto words = orch::lockKeyInWords(before, after, key); words != key) named.push_back(std::move(words));
    std::string out;
    for (std::size_t i = 0; i < named.size() && i < kMostNamed; ++i) out += "; " + named[i];
    return named.size() > kMostNamed ? out + "; and " + std::to_string(named.size() - kMostNamed) + " more" : out;
}

Status refuse(const char* code, std::string message) { return Status::fail(code, std::move(message)); }

}  // namespace

std::vector<std::string> LockDelta::exempt() const {
    std::vector<std::string> out;
    for (const auto& k : before)
        if (!after.count(k) && k.rfind("track:", 0) != 0) out.push_back(k);
    return out;
}

LockDelta lockDelta(const Composition& before, const Composition& after) {
    LockDelta d{lockKeys(orch::lockSummaryOf(before)), lockKeys(orch::lockSummaryOf(after))};
    auto [cb, ca] = chordLockKeys(before, after);  // MG-4688: chords by place and content
    d.before.merge(cb);
    d.after.merge(ca);
    // MG-829: plus the identity keys of the locked tracks, so a lock change on one of several same-named tracks is seen
    // and the person's unlock exempts exactly that track.
    d.before.merge(orch::lockedTrackKeys(before));
    d.after.merge(orch::lockedTrackKeys(after));
    // MG-3561: and the sections whose lock changed, each by its place, so one of two with the same name can be unlocked.
    const auto sections = orch::sectionLockChanges(before, after);
    d.before.insert(sections.cleared.begin(), sections.cleared.end());
    d.after.insert(sections.set.begin(), sections.set.end());
    return d;
}

std::set<std::string> lockNames(const Composition& song) {
    std::set<std::string> out;
    for (const auto& k : lockKeys(orch::lockSummaryOf(song)))
        if (!isIdentityKey(k)) out.insert(k);
    for (std::size_t i = 0; i < song.chords.size(); ++i)  // MG-4688: lockKeys holds no chords
        if (song.chords[i].locked) out.insert("chord:" + std::to_string(i));
    return out;
}

std::string lockNamesText(const std::set<std::string>& locks) {
    std::string out;
    int notes = 0, regions = 0;
    const auto add = [&](const std::string& name) { out += (out.empty() ? "" : ", ") + name; };
    const auto count = [&](int n, const char* what) {
        if (n > 0) add(std::to_string(n) + " " + what + (n > 1 ? "s" : ""));
    };
    for (const auto& k : locks) {
        if (k.rfind("track:", 0) == 0) add(k.substr(6));
        else if (k.rfind("section:", 0) == 0) add("section " + k.substr(8));
        else if (k.rfind("chord:", 0) == 0) add("chord " + std::to_string(std::stoi(k.substr(6)) + 1));
        else (k.rfind("note:", 0) == 0 ? notes : regions) += 1;
    }
    count(notes, "note");
    count(regions, "region");
    return out;
}

Status checkLockRule(const Composition& before, const Composition& changed, const LockDelta& delta, LockStep step, ListeningAids aids) {
    const bool locksMayChange = step == LockStep::LockChange || step == LockStep::GoingBack || step == LockStep::GoingBackOverride;
    if (delta.changed() && !locksMayChange) return refuse("ws.service.locked", "lock changes need kind lock_change" + lockChangeText(before, changed, delta));
    if (delta.before.empty()) return okStatus();  // no lock in the song: nothing below can find one
    Composition aidsKept;
    if (aids == ListeningAids::Allowed) aidsKept = withListeningAidsOf(changed, before);
    const Composition& after = aids == ListeningAids::Allowed ? aidsKept : changed;

    // MG-4688: going back (undo, redo, restore) by the person may change lock marks, but never the content of material
    // locked at the head: the person unlocks first. Only the command line's override keeps the MG-1226 exemption.
    if (step == LockStep::GoingBack) {
        if (auto v = orch::lockViolations(before, withLockMarksOf(after, before)); !v.empty())
            // Owner wording (MG-4688, draft).
            return refuse("ws.service.locked", "going back would change locked material: " + materialText(before, v) + inWords(before, after, v) +
                                                   "; unlock it first, then go back; nothing was stored");
        return okStatus();  // not asked how locked bars are heard when going back (MG-3561)
    }
    const auto exempt = delta.changed() ? delta.exempt() : std::vector<std::string>{};
    if (auto v = orch::lockViolations(before, after, exempt); !v.empty()) {
        // MG-443: region locks are named with the person's reason. MG-655: a locked section also names the notes sounding
        // in it that the change would add, remove, move or alter.
        std::string msg = "change alters locked material: " + describeLockViolations(before, v);
        for (const auto& [label, ids] : lockedSectionNoteChanges(before, after))
            if (std::find(v.begin(), v.end(), "section:" + label) != v.end())
                msg += "; section:" + label + " notes " + describeNoteIds(ids);
        return refuse("ws.service.locked", msg + inWords(before, after, v));
    }
    // RP-179 C07 #6: a lock change changes lock metadata only. The material it unlocks (and any other material locked
    // before it) keeps its content; an unlock and an edit of the unlocked material are two versions.
    if (step == LockStep::LockChange) {
        if (auto v = orch::lockViolations(before, withLockMarksOf(after, before)); !v.empty())
            return refuse("ws.service.lock_change_content",
                          "a lock_change may change only locks, but it also changes the content of " + describeLockViolations(before, v) + inWords(before, after, v) +
                              "; unlock first, then edit in a separate change; nothing was stored");
    }
    // MG-3561: locked bars are also heard as before. Not asked when going back (undo, redo, restore). A lock change may not
    // let them be heard differently either, also not the bars that it unlocks.
    if (step != LockStep::GoingBack && step != LockStep::GoingBackOverride) {
        const auto source = step == LockStep::PlanCompile ? orch::ControllerSource::PlanOnly : orch::ControllerSource::Song;
        if (auto st = orch::checkHeardAsBefore(before, after, source); !st.ok()) {
            if (step == LockStep::LockChange)
                return refuse("ws.service.lock_change_content",
                              "a lock_change may change only locks; unlock first, then edit in a separate change. " + st.error().message);
            return refuse("ws.service.locked", st.error().message);
        }
    }
    return okStatus();
}

Status checkPersonEdit(const Composition& before, const Composition& after, ListeningAids aids) {
    const auto delta = lockDelta(before, after);
    return checkLockRule(before, after, delta, delta.changed() ? LockStep::LockChange : LockStep::Edit, aids);
}

Status checkPersonApproval(const Composition& before, const Composition& after) {
    return checkLockRule(before, after, lockDelta(before, after), LockStep::Edit);
}

}  // namespace mg::ws
