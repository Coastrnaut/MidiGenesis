#pragma once
// MG-3334 (full-review group DRAFT-04a): MIDI differences and export losses located by bar and beat, each with a diagnostic id.
//  - noteEvents: every note that differs between two Standard MIDI Files (studio smf diff --what notes --events).
//  - exportRisks: every note the current MIDI writer shortens or moves, every key it approximates and every tuning gap, read
//    from the writer's own report (studio smf risks), so the list is the export's and never a second guess.
// Qt-free, no files, no network. Contract: specs/3334-mg-3334-full-review-group-draft-04a/contracts/smf-located.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf_doc.h"

namespace mg::midi {

namespace doc {

struct NoteValues {
    std::int64_t duration = 0, velocity = 0;
};
struct NoteEvent {
    std::string id;  // smf.diff.note_lost | smf.diff.note_added | smf.diff.note_length | smf.diff.note_velocity
    std::string track;
    std::int64_t channel = 0, pitch = 0, tick = 0;  // tick at a's PPQ
    int bar = 1, beat = 1;                          // from 1, in a's metre (4/4 when a has none)
    std::int64_t offset = 0;                        // ticks after the beat
    bool exact = true;                              // false when b's tick did not scale exactly to a's PPQ (rounded down)
    std::optional<NoteValues> a, b;
};
// Bar, beat (both from 1) and offset (ticks after the beat) of `tick` in the metre map of `d` at its PPQ; 4/4 before the
// first time signature, and a time signature inside a bar starts the next bar (MG-3334; public for MG-3335).
void placeTick(const Doc& d, std::int64_t tick, int& bar, int& beat, std::int64_t& offset);
// Ordered by tick, track, pitch, id.
std::vector<NoteEvent> noteEvents(const Doc& a, const Doc& b);
Json noteEventsJson(const std::vector<NoteEvent>& events);

}  // namespace doc

inline constexpr const char* kSmfRisksSchema = "mg.smf.risks/1";

struct ExportRisk {
    std::string id;  // smf.overlap_shortened | smf.overlap_moved | smf.key_approximated | smf.tuning_gap
    int track = -1;  // 0-based score track, -1 for the conductor
    std::string trackName;
    int pitch = -1;
    int bar = 0, beat = 0;  // from 1; 0 for a tuning gap (no single place)
    Tick offset = 0, tick = 0;
    Tick from = 0, to = 0;  // the end (shortened) or the start (moved) before and after the writer
    Tick ticksLost = 0;
    int notes = 0;  // tuning gap: notes without a bend channel
    std::string detail;
};
// The writer's report for SmfExportVersion::V3 (the version of every new export), in its order.
std::vector<ExportRisk> exportRisks(const Composition& song);
// {schema, writer_version, risks, counts, text}.
Json exportRisksJson(const std::vector<ExportRisk>& risks);

}  // namespace mg::midi
