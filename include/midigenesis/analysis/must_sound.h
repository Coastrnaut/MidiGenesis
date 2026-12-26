#pragma once
// MG-3678 (Codex 9c, R9-39): the must-sound guards in the Qt-free core, with a versioned kit key map.
// Owner decision 140 (must sound): a note moved onto a key or range the kit does not sound needs an MG-3608 audibility
// receipt for its cell, or the title is not strict (silentNew: silent_new, unknown_new, unresolved_new). Owner decision
// 141: a candidate note may be at most 1 tick shorter than the shortest note on its lane in O (lengthCheck). Both are
// ports of the review scripts' guards (scripts/experiments/review/review_evidence.py silent_new, length_check,
// read_keymap, key_state), which stay as the parity oracle: the same inputs give the same numbers, cells and codes.
// The key map (mg.kit.keymap/1) is hashed as the review scripts' fingerprint does (sha256 of its compact, sorted,
// ASCII-escaped JSON), and the hash is in every result. Qt-free, network-free, deterministic.
// Spec: specs/3678-mg-3678-core-must-sound/.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/midi/match.h"
#include "midigenesis/midi/note_events.h"

namespace mg::analysis::sound {

inline constexpr const char* kKeymapSchema = "mg.kit.keymap/1";
inline constexpr const char* kCheckSchema = "mg.sound.check/1";
inline constexpr const char* kSilentRule =
    "owner decision 140 (A, must sound): a note moved onto a key or range the kit does not sound needs an MG-3608 "
    "audibility receipt for its cell, or the title is not strict";
inline constexpr const char* kLengthRule =
    "owner decision 141: a candidate note may be at most 1 tick shorter than the shortest note on its lane in O; a "
    "shorter note needs an MG-3608 gate receipt, or the title is pending";

struct Span {
    int lo = 0, hi = 0;
};
struct LaneSpec {
    std::string name;  // the lane code or track name, as written in the map (UTF-8)
    int shift = 0;     // trigger = written key + shift
    std::vector<Span> ranges;
    std::vector<int> keys;
    std::optional<std::vector<Span>> probed;  // given: a trigger outside every probed range is unknown, not silent
};
struct Keymap {
    std::vector<LaneSpec> lanes;  // in the order the file lists them
    Json sources;                 // the map's "sources" (an empty object when absent)
    std::string sha256;           // sha256 of the canonical JSON of the whole map
};

// Reads and validates a key map from its JSON text with the review scripts' rules. Error code sound.keymap.
Result<Keymap> readKeymap(std::string_view text);
// MG-3685: the pinned key map of a genre profile, from the embedded manifest resource (industrial:
// kit.keymap.industrial-full4, resources/kit/keymaps/industrial-full4.json), read with readKeymap so its sha256 is the
// same fingerprint as for a file with the same bytes. Error code sound.keymap_profile for a name not in keymapProfiles().
Result<Keymap> profileKeymap(std::string_view profile);
std::vector<std::string> keymapProfiles();  // {"industrial"}
// The review scripts' fingerprint bytes: compact JSON, sorted keys, non-ASCII escaped as \uXXXX (lower-case hex).
std::string canonicalAscii(const Json& value);

enum class KeyState { Ok, Silent, Unknown };
KeyState keyState(const LaneSpec& lane, int written);
// MG-4576: the map's lane for a chart lane, without comparing words: the exact lane code, else the exact track name, else the
// one lane with the same number in front of its name ("11 Chord chops guitar"). nullptr when none, or when two share the number.
const LaneSpec* keymapLaneFor(const Keymap& keymap, const std::string& code, const std::string& trackName);
const char* keyStateName(KeyState s);

// An audibility cell proven by an MG-3608 receipt: (track, key, velocity, cc7, cc11, gate_ticks); a key cell has no gate.
struct ProvenCell {
    std::string track;  // UTF-8 (a track name read from MIDI is Latin-1 and is converted the same way)
    int key = 0, velocity = 0;
    std::optional<int> cc7, cc11;
    std::optional<std::int64_t> gate;
    bool operator<(const ProvenCell& o) const;
    bool operator==(const ProvenCell& o) const;
};
// Reads a JSON array (or {"cells": [...]}) of {track, key, velocity, cc7, cc11, gate_ticks?}. Error code sound.proven.
Result<std::vector<ProvenCell>> readProven(const Json& value);

// Decision 140 against the real parent and, when given, O. `chain` (O first, then the steps up to but not including the
// parent, in real parent-chain order) carries the O identity step by step; empty pairs the final file with O directly.
// Returns the review scripts' silent_new object (schema, keymap_sha256, keymap_sources, rule, silent_new,
// blocking_total, resolved_by_group_bound, split, lanes, by_reference, unknown_new, unknown_lanes, unresolved_new,
// unresolved_lanes, pairing, first, cells, receipts_cleared, blocking, codes, refused).
Json silentNew(const Keymap& keymap, const std::vector<midi::NoteEvent>& finalEvents,
               const std::vector<midi::NoteEvent>& parentEvents, const std::vector<midi::NoteEvent>* originalEvents,
               const std::vector<std::vector<midi::NoteEvent>>& chain, bool reportOnly,
               const std::vector<ProvenCell>& proven, Tick tolerance = 2,
               const midi::Matcher* matcher = nullptr);  // MG-3676: null = edit-2tick v1 (pairEvents with tolerance)

// Decision 141 against O: {rule, below, exempt_one_tick, lanes, cells, blocking, codes, refused}.
Json lengthCheck(const std::vector<midi::NoteEvent>& finalEvents, const std::vector<midi::NoteEvent>& originalEvents,
                 bool reportOnly, const std::vector<ProvenCell>& proven, const Keymap* keymap);

// How the guards find a track's lane in the map (MG-4847): the exact track name, else the track's exact lane code, else
// the lane number in front of the names; never by words. Two entries with one number give no lane. A factory record names
// this rule in sound.lane_rules; a record without the mark was made by the older rule, which compared words.
inline constexpr const char* kLaneRules = "mg.keymap.lanes/1";
//
// A song with no parent (the factory): each note's own key state. A lane the map does not list is unknown.
// {silent, unknown, lanes {track: {silent, unknown}}, first}.
Json absoluteSound(const Keymap& keymap, const std::vector<midi::NoteEvent>& events);

// MG-4847: why no lane of the map may judge this song ("" when it can be used): the map's names are those of the other
// chart dialect, where the same number is another instrument. Every lane is then unknown and the status is pending.
std::string keymapUnused(const Keymap& keymap, const std::vector<midi::NoteEvent>& events);

// The status of a sound check: "fail" when any silent_new (relative) or silent note (absolute) is counted; else
// "pending" when there is no key map, a map with "keymap_unused", or any needs_probe, needs_review or needs_length_probe code; else "pass".
std::string soundStatus(const Json& check);

// The Latin-1 track name of a MIDI file as UTF-8 (the review scripts decode names as Latin-1).
std::string latin1ToUtf8(const std::string& raw);

}  // namespace mg::analysis::sound
