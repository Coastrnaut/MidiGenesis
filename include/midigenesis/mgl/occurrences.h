#pragma once
// MG-3677: the export occurrence sidecar (mg.export.occurrences/1), lineage-stable logical ids and the trace join
// (mg.occurrences.join/1). See specs/3677-mg-3677-export-occurrence-sidecar/contracts/occurrences.md. Qt-free, offline,
// deterministic: the same inputs give the same bytes.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"

namespace mg::chart {

inline constexpr const char* kOccurrencesSchema = "mg.export.occurrences/1";
inline constexpr const char* kOccurrencesJoinSchema = "mg.occurrences.join/1";
inline constexpr const char* kOccurrenceIdScheme = "mg.occurrence.id/1";
inline constexpr const char* kLineageScheme = "mg.lineage/1";

// A recorded lineage: the previous export's sidecar and the edit trace(s) that turned its chart into this one.
struct Lineage {
    Json previous;             // an mg.export.occurrences/1 object
    std::string previousText;  // its bytes (for the lineage hash)
    std::vector<Json> traces;  // mg.edit.trace/1 objects
    std::string traceText;     // the trace file's bytes (for the lineage hash)
};

// The traces inside a trace file: a bare mg.edit.trace/1, a result with `edit_trace`, or a chart-replace result with
// `scopes[].edit_trace`. Refused (occurrences.trace) when none is found.
Result<std::vector<Json>> tracesOf(const Json& file);

// The sidecar of one compiled chart (`smf` must be the compile's bytes). With a lineage, logical ids are inherited
// along it; refusals: occurrences.lineage_missing, occurrences.lineage_duplicate, occurrences.schema.
Result<Json> occurrenceSidecar(const CompileOutput& compiled, const std::string& chartText, Dialect dialect,
                               const std::optional<Lineage>& lineage = std::nullopt);

// Each trace occurrence with the logical ids of its before and after notes. Refusals: occurrences.schema,
// occurrences.lineage_missing (a sidecar lacks a note the trace names on its side).
Result<Json> joinTrace(const std::vector<Json>& traces, const std::string& traceText, const Json& before,
                       const std::string& beforeText, const Json& after, const std::string& afterText);

// MG-3718: matching by position, for charts edited directly as text (no edit trace). A note of an exported file: its
// lane (track name), onset and duration in ticks, pitch and MG-3676 note id (the sidecar's midi_id).
struct PositionNote {
    std::string lane;
    std::int64_t onset = 0, duration = 0;
    int pitch = 0;
    std::string midiId;
};
struct PositionMatch {
    std::vector<std::pair<std::size_t, std::size_t>> pairs;  // (before index, after index), same lane
    std::vector<std::size_t> beforeOnly, afterOnly;          // unmatched notes, in input order
};
// The notes of an exported SMF and its ticks per quarter. Refusal occurrences.midi.
Result<std::pair<std::vector<PositionNote>, int>> positionNotes(const std::vector<std::uint8_t>& smf);

// MG-2996: per midi_id of an mg.export.occurrences/1 sidecar, the written event the note comes from: the occurrence key's
// text before '@' ("" for an untraced row). Refusal occurrences.schema (another schema or no rows array).
Result<std::map<std::string, std::string>> rootEventsByMidiId(const Json& sidecar);
// MG-2996: the written event of every note (by note id) of `score`, the song read from the MIDI file `midi` (its bytes),
// from the text of that file's sidecar. Notes are joined by lane (track name), onset and pitch. Refusals:
// occurrences.schema (not JSON, or not a sidecar), occurrences.midi_mismatch (the sidecar names another file),
// occurrences.midi, occurrences.lineage_missing (a note without a row).
Result<std::map<StableId, std::string>> writtenEventsByNote(const Composition& score, const std::string& midi, const std::string& sidecarText);
// Per lane, a before note and an after note are the same position when their onsets and their durations each differ by
// at most `tolerance` ticks, whatever their pitch. Same pitch is paired first, then any pitch; among candidates the
// nearer onset, then the nearer duration, then the nearer pitch, then the earlier note wins. Deterministic.
PositionMatch matchByPosition(const std::vector<PositionNote>& before, const std::vector<PositionNote>& after, std::int64_t tolerance);
// The position tolerance for a file: a thirty-second note (ticks per quarter / 8, at least 1).
std::int64_t positionTolerance(int ticksPerQuarter);
// mg.occurrences.join/1 without a trace: the two sidecars' rows matched by lane, onset and duration through their
// exported MIDI files (each must be the file its sidecar names by midi_sha256). A paired note whose pitch differs is
// "changed", an unpaired before note "removed", an unpaired after note "added"; unchanged notes are not listed.
// Refusals: occurrences.schema, occurrences.midi (bytes not a plain SMF), occurrences.midi_mismatch (sha256 differs),
// occurrences.lineage_missing (a note without a sidecar row).
Result<Json> joinByPosition(const Json& before, const std::string& beforeText, const std::vector<std::uint8_t>& beforeMidi,
                            const Json& after, const std::string& afterText, const std::vector<std::uint8_t>& afterMidi);

}  // namespace mg::chart
