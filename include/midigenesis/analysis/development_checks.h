#pragma once
// MG-2651 (extends MG-680): development checks report (mg.development.checks/1). Contract:
// specs/2651-mg-2651-extends-mg-680-development-detector/contracts/development-checks.md. Every check only calls the
// MG-680 detector (detectDevelopments); its eight types and its report are unchanged. A planted label is read against the
// detector's finding (making a change and finding it are judged apart); a motif is traced across the songs of albums with
// false hits counted within the motif's album and across album boundaries; misses and false hits stand beside a seeded
// chance baseline; every report states a static claim limited to its named fixture and evidence; and an inversion class
// queries the same detector with the motif mirrored around its first pitch. Measurements, never quality judgements.
// Qt-free, offline, deterministic.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/development_detector.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kDevelopmentChecksSchema = "mg.development.checks/1";
inline constexpr int kDevelopmentChanceSteps = 5;  // chance pattern steps are drawn from -5..+5 semitones

struct PlantedLabel {
    std::string type;   // one of developmentTypes()
    std::string track;  // track name
    int bar = 1, beat = 1;  // 1-based onset of the planted change
    int semitones = 0;
    std::vector<StableId> noteIds;  // the notes the change wrote
};
struct LabelCheck {
    std::vector<std::string> mismatches;  // missing | type | locator | semitones | note_change, in that order
    std::optional<DevelopmentOccurrence> finding;
};
// Reads the detector's finding in the labelled track whose span holds the labelled onset (nearest start, earliest on a
// tie). A detector refusal is reported as "missing".
LabelCheck checkPlantedLabel(const Composition& song, const std::vector<Note>& motif, const PlantedLabel& label);

struct AlbumSong {
    std::string album, id;
    Composition song;
    bool holdsMotif = false;  // independent label
};
struct TracedSong {
    std::string album, id;
    bool holdsMotif = false;
    int hits = 0;  // whole hits: not the source, type not fragmented
    std::string error;  // detector refusal, "" when none
};
struct AlbumTrace {
    std::string motifAlbum;
    std::vector<TracedSong> songs;
    int unlabelledWithin = 0, unlabelledAcross = 0;
    int falseHitsWithin = 0, falseHitsAcross = 0;  // unlabelled songs with at least one whole hit
    std::optional<double> rateWithin, rateAcross;  // null when the group has no unlabelled song
};
AlbumTrace traceAlbums(const std::vector<AlbumSong>& songs, const std::string& motifAlbum, const std::vector<Note>& motif);

struct ChanceBaseline {
    int patterns = 0;
    std::uint64_t seed = 0;
    int pairs = 0, hits = 0;
    std::optional<double> rate;
};
struct DetectionError {
    int labelled = 0, misses = 0, unlabelled = 0, falseHits = 0;
    std::optional<double> missRate, falseHitRate;
    ChanceBaseline chance;
};
// Chance patterns keep the motif's rhythm and first pitch; every later pitch is the previous one plus a uniform step in
// -5..+5, clamped to 0..127.
DetectionError detectionError(const std::vector<AlbumSong>& songs, const std::vector<Note>& motif, int patterns,
                              std::uint64_t seed);

struct Claim {
    std::string fixture;                // non-empty
    std::vector<std::string> evidence;  // test names
};
// Error development.checks.scope when the fixture name is empty.
Result<Json> developmentChecksJson(const AlbumTrace& trace, const DetectionError& error, const Claim& claim);

struct InversionHit {
    std::string type;  // the detector's developed type
    std::string track;
    int bar = 1, beat = 1;
    Tick startTick = 0, endTick = 0;
};
// Error development.checks.inversion_range when a mirrored pitch leaves 0..127; the detector's own errors pass through.
Result<std::vector<InversionHit>> detectInversions(const Composition& song, const std::vector<Note>& motif);

}  // namespace mg::analysis
