#pragma once
// MG-2644: how often a motif detector is right and wrong on planted songs (MG-675), whether a label names exactly the
// changed events, and whether a finding holds when only the notes are read. Contract:
// specs/2644-mg-2644-extends-mg-675-planted-transform-suite/contracts/rates.md. Qt-free, offline, deterministic.
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/development_detector.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kPlantedRatesSchema = "mg.planted_rates/1";

// One place that a detector reports. The source passage itself is never a finding.
struct MotifFinding {
    DevelopmentOccurrence at;     // kind, part, place and sizes
    bool secondReading = false;   // an alternative reading of the place: only its kind, place and transposition are known
};
// Finds a passage in a song. An empty list also stands for a passage or song that the detector refuses.
using MotifDetector = std::function<std::vector<MotifFinding>(const Composition& song, const std::vector<Note>& passage)>;
MotifDetector topVoiceDetector();   // MG-680
MotifDetector allVoicesDetector();  // MG-687

struct PlantedSongSet {
    std::string id;     // its last digit decides the half (odd or even)
    Composition song;   // untouched
    Json labels;        // midigenesis.r6.planted_set.v1
};

// The report mg.planted_rates/1. A planted song that cannot be made again as its label says is an error text in "problems".
Json plantedRates(const std::vector<PlantedSongSet>& songs, const std::vector<std::pair<std::string, MotifDetector>>& detectors);

// Compares the events (notes, chords, tempos, section lengths) of both songs with a planted-copy or seeded-fault label. One
// line per event that the label misses, adds, gets wrong or names twice; empty = the label names exactly the changes.
std::vector<std::string> labelEventProblems(const Composition& before, const Composition& after, const Json& label);

// True when the notes of the part at the reported place stand in the reported relation to the passage. Reads notes and
// chords only, never the detector. A second reading is judged by its kind, place and transposition.
bool findingHolds(const Composition& song, const std::vector<Note>& passage, const DevelopmentOccurrence& finding);

}  // namespace mg::analysis
