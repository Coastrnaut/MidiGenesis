#pragma once
// Three-way conflict contract (MG-385). Contract: specs/385-mg-385-three-way-conflict-ui-contract/contracts/conflict-contract.md.
// The view model every front end (studio dialog, command line, assistant) uses for the conflicts of a staged MG-384
// merge: one row per conflict with stable key "<kind>:<identity>", a plain title, and the base (common ancestor),
// current (target branch) and incoming (alternative) values rendered as text, plus the resolution options that are
// allowed for that row. Rows are in the deterministic MG-384 order, so equal inputs always give the same conflict set.
// Resolving applies the person's choice per row - keep current, take incoming, take base, or a manual value - to the
// staged envelope and re-checks locks; plan and lock rows only allow "keep current" (the plan is never merged and locks
// are changed only by unlocking first). The result is a new staged merge (nothing is written) that commitMerge accepts
// once no conflict remains. Without the common ancestor there is no view at all (ws.merge.no_ancestor from MG-384).
// Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/selective_merge.h"

namespace mg::ws {

enum class ConflictChoice { KeepCurrent, TakeIncoming, TakeBase, Manual };
std::string_view conflictChoiceName(ConflictChoice c);  // keep_current | take_incoming | take_base | manual

struct ConflictRow {
    std::string key;                       // "<kind>:<identity>" (unique within a staged merge)
    MergeItemKind kind = MergeItemKind::Note;
    std::string title;                     // e.g. "Note 42 (track 3)", "Chord at tick 1920", "Plan"
    std::string reason;                    // MG-384 reason code
    std::string reasonText;                // plain sentence
    std::string baseText, currentText, incomingText;  // "(absent)" when the item does not exist on that side
    std::vector<ConflictChoice> options;   // allowed choices, KeepCurrent first
};

// The plain sentence of a MG-384 reason code; an unknown code comes back as it is.
std::string conflictReasonText(const std::string& reason);
// Rows of every conflict, in the staged order. Never fails.
std::vector<ConflictRow> conflictRows(const StagedMerge& staged);
// Plain one-line rendering of one side of an item.
std::string describeMergeValue(MergeItemKind kind, const MergeValue& v);

struct ConflictResolution {
    std::string key;
    ConflictChoice choice = ConflictChoice::KeepCurrent;
    std::optional<MergeValue> manual;  // Manual only: the value to use (absent value = remove the item)
};

// Applies one resolution per conflict (every conflict must be resolved exactly once). Errors: ws.merge.resolution
// (unknown, duplicate or missing key; option not allowed for the row; manual value of another kind), ws.merge.track
// (a note placed on a track that is not in the result), ws.envelope.*. A choice that would change locked material is
// reported again as a lock conflict in the returned staged merge (commit stays refused).
Result<StagedMerge> resolveConflicts(const StagedMerge& staged, const std::vector<ConflictResolution>& resolutions);

// MG-745 (R6-030) semantic merge check. Contract: specs/745-mg-745-semantic-merge-check/contracts/semantic-merge.md.
// Musical clashes the merged candidate (staged.proposed) has and the target version (staged.current) does not have:
// register_collision, parallel_fifths, parallel_octaves (the MG-742 metric reading, theory::checkVoiceLeadingMetric,
// rules metric.voice.crossing / parallel_fifths / parallel_octaves_unisons) and chord_fit_drop (a pitched,
// non-percussion part present in both by name whose chord-tone duration share falls by more than 0.10). Advisory: a
// merge with findings is stored only with the explicit acceptSemantic approval (commitMerge, ws.merge.semantic).
inline constexpr double kChordFitDropThreshold = 0.10;

struct SemanticFinding {
    std::string kind;   // register_collision | parallel_fifths | parallel_octaves | chord_fit_drop
    std::string rule;   // metric.voice.* rule id, or analysis.chord_fit
    std::string key;    // semantic:<kind>:<tick>:<id>+<id> (stable track ids ascending)
    Tick tick = 0;
    int bar = 1;        // 1-based
    double beat = 1.0;
    std::vector<StableId> tracks;         // ascending
    std::vector<std::string> trackNames;  // same order
    Json evidence = Json::object();
};

// Findings of the merged candidate absent from the target, sorted by tick, kind, key. Pure; never fails.
std::vector<SemanticFinding> semanticFindings(const StagedMerge& staged);
// MG-2663: one plain sentence naming the musical problem, the parts and the place, for example "Parallel fifths between
// Bass and Keys at bar 3, beat 1." or "Chord fit of Keys falls by 15% at bar 1, beat 1.". Parts are joined with ", " and
// " and "; an unnamed part is "track <id>"; the beat has at most two decimals. Contract:
// specs/2663-mg-2663-extends-mg-690-branch-promote-merge-restore-and-history-comm/contracts/semantic-text.md.
std::string semanticFindingText(const SemanticFinding& f);
// Every field of the finding plus "text" (semanticFindingText, MG-2663).
Json semanticFindingJson(const SemanticFinding& f);

// MG-1240 harmonic interference (contract specs/1240-.../contracts/promotion-interference.md). A bar whose chord
// symbols (the chord events whose span intersects the bar on the song's meter map, in start order) differ between the
// common ancestor `base` and the target `current`, while the incoming draft still has the base's chords there, changed
// under the draft. A draft-written note is a note of a non-percussion-channel incoming track that is new or changed
// (pitch, start or length) against `base`. One finding per draft track with written notes sounding in such a bar.
// Advisory, for review; pure and never fails.
struct HarmonicInterference {
    std::string kind = "harmonic_interference";
    StableId track = 0;
    std::string trackName;
    std::vector<int> bars;                               // 1-based, ascending
    std::vector<std::vector<std::string>> draftChords;   // per bar (same order as bars)
    std::vector<std::vector<std::string>> mainChords;    // per bar
    std::string key;                                     // harmonic_interference:<track id>
};
// Sorted by track id.
std::vector<HarmonicInterference> harmonicInterference(const Composition& base, const Composition& current, const Composition& incoming);
Json harmonicInterferenceJson(const HarmonicInterference& f);
// Ascending bar numbers as ranges: {3, 4, 7} -> "3-4", "7".
std::vector<std::string> barRanges(const std::vector<int>& bars);
// Where to look, on one line: "Bass (bars 3-4, 7); Keys (bar 5)". Empty for no findings.
std::string harmonicInterferencePlaces(const std::vector<HarmonicInterference>& findings);

}  // namespace mg::ws
