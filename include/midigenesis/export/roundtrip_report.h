// MG-2991: the round-trip report of an export. The score (MusicXML) and the full MIDI file of a song are read back with the
// product's own readers and compared with the song: every loss is listed (diagnostics), and three intent checks say whether
// the song read back still keeps its expressive intent: where notes start (onsets), which onset is louder than the one
// before it (loudness_order) and how notes are played (articulations). Qt-free, no network, deterministic.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"

namespace mg::exporter {

// One intent check of one file. `carried` is false when the format cannot hold that content at all (a MIDI file holds no
// articulation); such a check is listed as a loss and does not count. `part` and `bar` count from 1 (0: none) and name the
// first place where the check failed.
struct RoundTripCheck {
    std::string name;  // onsets | loudness_order | articulations
    bool carried = true;
    bool kept = true;
    int differing = 0;
    int part = 0;
    int bar = 0;
    std::string detail;
    Json toJson() const;
};

struct RoundTripFile {
    std::string target;  // score.musicxml | full_composition.mid
    bool readBackOk = false;
    std::string readBackError;
    int notes = 0;    // notes of the song
    int matched = 0;  // of these, found again (same part and pitch, start within a 1/32 note)
    std::vector<ScoreFinding> diagnostics;
    std::vector<RoundTripCheck> checks;  // onsets, loudness_order, articulations
    bool intentKept() const;             // read back and every carried check kept
    Json toJson() const;
};

struct RoundTripReport {
    std::vector<RoundTripFile> files;
    bool intentKept() const;
    std::string summary() const;  // "score intent kept, midi intent not kept"
    Json toJson() const;          // schema midigenesis.roundtrip_report, version 1
};

// The report of a score text and the bytes of a MIDI file written from `song`.
RoundTripReport roundTripReport(const Composition& song, const std::string& scoreXml, const std::vector<std::uint8_t>& midiBytes);
// The same for the score and the full MIDI file this exporter writes of `song` (no mark, no song marks).
Result<RoundTripReport> roundTripReport(const Composition& song, const ScoreOptions& options = {});

}  // namespace mg::exporter
