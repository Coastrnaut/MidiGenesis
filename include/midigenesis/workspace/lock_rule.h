#pragma once
// The lock rule for one step of a song (MG-3931). Contract:
// specs/3931-mg-3931-classic-song-lock-check/contracts/lock-rule.md.
//
// One rule for both forms of a song: the workspace service asks it before it stores a version (service.cpp), and the
// studio asks it before it changes a classic song (StudioDocument). Locked tracks, notes, chords, sections and region
// locks keep their content, locked bars are heard as before, and locks change only in a step that changes nothing else
// in the locked music. Part of mg_core: no Qt, no files, no network.
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ws {

// The locks of two songs, as the keys of orch::lockViolations, with the identity keys of tracks (MG-829) and of sections
// whose lock changed (MG-3561).
struct LockDelta {
    std::set<std::string> before, after;
    bool changed() const { return before != after; }
    // The locks that the step clears. The bare name of a track is left out: only its identity key exempts it, so renaming
    // a locked track stays a change of locked material (MG-829).
    std::vector<std::string> exempt() const;
};
LockDelta lockDelta(const Composition& before, const Composition& after);
std::set<std::string> lockNames(const Composition& song);  // MG-4749: the locks of one song, without the identity keys
std::string lockNamesText(const std::set<std::string>& locks);  // for a person: "LEAD, section B, 2 notes"

enum class LockStep {
    Edit,         // the locks stay as they are
    LockChange,   // the person sets or clears locks, and nothing else of the locked music changes
    PlanCompile,  // as Edit; the advice speaks of the plan, which keeps no controllers of the song
    GoingBack,    // undo, redo, restore: may change locks, never the content of material locked now (MG-4688); not
                  // asked how locked bars are heard
    GoingBackOverride  // MG-1226: a command line going back with --allow-lock-override may clear a lock and change the
                       // formerly locked material (recorded with the override author)
};

// Whether a locked track may still be muted, played solo or grouped. These are listening aids, not music. Allowed for the
// person's own steps in the studio, in both kinds of song (MG-3938); strict for approvals, agents, merges and command lines.
enum class ListeningAids { Strict, Allowed };

// ws.service.locked or ws.service.lock_change_content; the message names every lock that is touched. `delta` is
// lockDelta(before, after).
Status checkLockRule(const Composition& before, const Composition& after, const LockDelta& delta, LockStep step,
                     ListeningAids aids = ListeningAids::Strict);

// An edit by the person: LockChange when the locks differ, otherwise Edit.
Status checkPersonEdit(const Composition& before, const Composition& after, ListeningAids aids = ListeningAids::Strict);
// A result that was prepared elsewhere and is now approved: it may not set or clear a lock.
Status checkPersonApproval(const Composition& before, const Composition& after);

}  // namespace mg::ws
