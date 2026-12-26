// The lock rule for one step of a song (MG-3931). See include/midigenesis/workspace/lock_rule.h.
#include "midigenesis/workspace/lock_rule.h"

#include <algorithm>
#include <map>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/scope_check.h"

namespace mg::ws {

namespace {

// Lock-item keys ("track:X", "note:N", "chord:I", "section:L") of a summary, in orch::lockViolations notation.
std::set<std::string> lockKeys(const orch::LockSummary& l) {
    std::set<std::string> out;
    for (const auto& t : l.tracks) out.insert("track:" + t);
    for (auto n : l.notes) out.insert("note:" + std::to_string(n));
    for (auto c : l.chords) out.insert("chord:" + std::to_string(c));
    for (const auto& s : l.sections) out.insert("section:" + s);
    for (const auto& r : l.regions) out.insert("region:" + r);  // MG-443
    return out;
}

// RP-179 C07 #6: `after` with the lock marks of `before` on the material both hold (tracks by identity key, notes by id,
// chords by index, sections by label, the stored region locks), so orch::lockViolations(before, result) names exactly the
// material locked in `before` whose content, not only its lock, differs in `after`.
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
    for (std::size_t i = 0; i < after.chords.size() && i < before.chords.size(); ++i) after.chords[i].locked = before.chords[i].locked;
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

// "clears track:Lead" and "sets section:Chorus": what a step does to the locks, without the identity keys.
std::string lockChangeText(const Composition& before, const Composition& after, const LockDelta& delta) {
    const auto only = [](const std::set<std::string>& in, const std::set<std::string>& notIn) {
        std::vector<std::string> out;
        for (const auto& k : in)
            if (!notIn.count(k) && !isIdentityKey(k)) out.push_back(k);
        return out;
    };
    const auto cleared = only(delta.before, delta.after), set = only(delta.after, delta.before);
    std::string out;
    if (!cleared.empty()) out += "clears " + describeLockViolations(before, cleared);
    if (!set.empty()) out += (out.empty() ? "sets " : " and sets ") + describeLockViolations(after, set);
    return out.empty() ? out : "; this change " + out;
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
    const bool locksMayChange = step == LockStep::LockChange || step == LockStep::GoingBack;
    if (delta.changed() && !locksMayChange) return refuse("ws.service.locked", "lock changes need kind lock_change" + lockChangeText(before, changed, delta));
    if (delta.before.empty()) return okStatus();  // no lock in the song: nothing below can find one
    Composition aidsKept;
    if (aids == ListeningAids::Allowed) aidsKept = withListeningAidsOf(changed, before);
    const Composition& after = aids == ListeningAids::Allowed ? aidsKept : changed;

    const auto exempt = delta.changed() ? delta.exempt() : std::vector<std::string>{};
    if (auto v = orch::lockViolations(before, after, exempt); !v.empty()) {
        // MG-443: region locks are named with the person's reason. MG-655: a locked section also names the notes sounding
        // in it that the change would add, remove, move or alter.
        std::string msg = "change alters locked material: " + describeLockViolations(before, v);
        for (const auto& [label, ids] : lockedSectionNoteChanges(before, after))
            if (std::find(v.begin(), v.end(), "section:" + label) != v.end())
                msg += "; section:" + label + " notes " + describeNoteIds(ids);
        return refuse("ws.service.locked", msg);
    }
    // RP-179 C07 #6: a lock change changes lock metadata only. The material it unlocks (and any other material locked
    // before it) keeps its content; an unlock and an edit of the unlocked material are two versions.
    if (step == LockStep::LockChange) {
        if (auto v = orch::lockViolations(before, withLockMarksOf(after, before)); !v.empty())
            return refuse("ws.service.lock_change_content",
                          "a lock_change may change only locks, but it also changes the content of " + describeLockViolations(before, v) +
                              "; unlock first, then edit in a separate change; nothing was stored");
    }
    // MG-3561: locked bars are also heard as before. Not asked when going back (undo, redo, restore). A lock change may not
    // let them be heard differently either, also not the bars that it unlocks.
    if (step != LockStep::GoingBack) {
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
