#pragma once
// The lock check before saving (MG-3558). Contract: specs/3558-mg-3558-locks-checked-before-saving/contracts/lock-refusal.md.
// Every command that changes a song calls this once, after its change and before it writes its first file or stores a
// candidate. The rule is orch::lockViolations (state.h); this function adds that a region lock itself must not be lost and
// that locked bars are heard as before: the same controller values, bend and program in force when they begin, and the same
// tempo, metre and key. It says in plain words which track, which bars and
// which lock. Part of mg_core: no Qt, no files, no network.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::orch {

enum class ControllerSource { Song, PlanOnly };  // PlanOnly: compiling a plan, which keeps no controllers of the song

// Ok when `after` keeps everything that is locked in `before`; otherwise the code "locks.refused" and the text of the
// contract. Not compared: the settings of a track that is not locked itself, and tempo, metre and key outside locked bars,
// also when a track or a single note is locked there.
Status checkLocksBeforeSaving(const Composition& before, const Composition& after, ControllerSource controllers = ControllerSource::Song);
// The locks that the same check finds broken, each in words ("track 'Lead' is locked (bars 1-4 would change)"), without advice.
std::vector<std::string> brokenLocks(const Composition& before, const Composition& after);

// MG-4818: "the song's tuning would change from A to B, and track 'Lead' is locked"; with another key both keys are named, because
// the tuning stands on the first note of the key. Empty when both songs sound in one tuning.
std::string tuningChangeText(const Composition& before, const Composition& after);
// One key of lockViolations for a short refusal: the key itself, and words where the key alone would say too little (MG-4818: another
// tuning; MG-4820: a locked note that would move to another track).
std::string lockKeyInWords(const Composition& before, const Composition& after, const std::string& key);

// MG-3947: what is locked in a song, as one list: "track 'Lead'; section 'B' (bars 5-8); region rl1, bars 5-8 of 'Bass' (notes);
// chord Dm in bar 3; 2 single notes of track 'Pad' in bars 1, 4". Empty without locks. At most `maxChars` characters, then "and
// N more". It never holds the reason that the person wrote for a region lock.
std::string lockedMusicText(const Composition& song, std::size_t maxChars);

// The second half of the rule alone, for the song workspace (MG-3561, contracts/workspace-lock-refusal.md): ok when the bars of
// the locked sections and region locks of `before` are heard in `after` as before. Asked after orch::lockViolations, and
// not for undo, redo and restore, which go back to a state the person already had.
Status checkHeardAsBefore(const Composition& before, const Composition& after, ControllerSource controllers = ControllerSource::Song);
// The same answer as keys of lockViolations ("section:L", "region:ID"), each once, for places that collect keys.
std::vector<std::string> heardOtherwiseKeys(const Composition& before, const Composition& after);
// For a merge: would the settings and controllers of `incoming` (not its notes), put on the track with its id in `current`,
// change the controllers in locked bars or let these be heard differently?
bool trackHeardOtherwise(const Composition& current, const Track& incoming);

// MG-2213 (contract: specs/2213-mg-2213-rs-012-residual-no-lock-warning-on-tempo-or-key-edits-in-src/contracts/
// lock-warning.md): the locked material a tempo, metre or key change reaches, for a warning before the person commits it.
// Listed: locked sections (song order), region locks (id order) and locked tracks with notes (track order; first note
// start to last note end), each once, when the tempo, metre or key in force differs inside them (the timing rule above:
// at the start and at every change point inside). Single locked notes and chords are not listed. Never refuses.
struct LockWarningItem {
    std::string kind;    // "section" | "region" | "track"
    std::string name;    // section label, region lock id or track name
    std::string reason;  // region locks only
    int firstBar = 0, lastBar = 0;  // counted from 1
    bool tempo = false, metre = false, key = false;
    int fromBar = 0;  // first bar inside the range where something changes
};
struct LockWarning {
    std::vector<LockWarningItem> items;
    bool malformed = false;  // the stored region locks cannot be read
    std::string text;        // empty when nothing is reached
    bool empty() const { return items.empty() && !malformed; }
};
LockWarning tempoKeyLockWarning(const Composition& before, const Composition& after);

}  // namespace mg::orch
