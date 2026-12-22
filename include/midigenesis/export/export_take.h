#pragma once
// MG-3524: an interrupted export leaves the MIDI and its export report from the same take. The take is the sha256 of
// the MIDI bytes as written (the file is never changed, MG-1532); the report records it as take_sha256, so a reader can
// tell an old report beside a new MIDI. Qt-free.
#include <optional>
#include <string>

#include "midigenesis/core/json.h"

namespace mg::exporter {

// The take hash of MIDI bytes: sha256, 64 lowercase hex.
std::string takeHash(const std::string& midiBytes);

struct PairVerdict {
    std::string pair;                       // same_take, no_report, unmarked_report or mixed
    std::string reason;                     // mixed only: take_differs
    std::string midiTake;                   // takeHash of the MIDI
    std::optional<std::string> reportTake;  // the report's take_sha256, when it has one
    bool mixed() const { return pair == "mixed"; }
};

// Judges one MIDI file and its report (none: no report beside it). The report must already be a JSON object.
PairVerdict judgePair(const std::string& midiBytes, const Json* report);

}  // namespace mg::exporter
