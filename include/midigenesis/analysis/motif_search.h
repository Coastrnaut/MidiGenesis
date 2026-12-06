#pragma once
// MG-687 (R6-019): all-voices motif search. Splits every pitched track into voice lines by pitch rank per onset
// (top1..top8 = K-th highest distinct pitch, bottom1..bottom8 = K-th lowest; identical lines listed once; top1 is the
// skyline used by MG-270 and MG-680) and runs the unchanged MG-680 development detector on every voice line, so a motif
// restated in an inner or bass voice is found and typed. Report schema midigenesis.r6.motif_search_report.v1 (contract
// specs/687-mg-687-all-voices-fingerprints-and-inner-voice-motif-se/contracts/motif-search-report.md). Known limit: where
// voices cross, each rank line follows the pitch rank, not the musical line. Qt-free, offline, deterministic.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/analysis/development_detector.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kMotifSearchReportSchema = "midigenesis.r6.motif_search_report.v1";
inline constexpr int kMaxVoiceRanks = 8;  // voices taken from the top and, separately, from the bottom of each track

struct VoiceLine {
    std::string label;        // "top1".."top8", "bottom1".."bottom8"
    int order = 0;            // 0..7 top ranks, 8..15 bottom ranks
    std::vector<Note> notes;  // one note per onset, onset order, duration > 0
};

// The voice lines of one track (FR-001). Zero-duration notes are ignored; equal pitches at one onset count once (the
// first note kept); a line identical to an earlier one in voice order is dropped; empty lines are dropped.
std::vector<VoiceLine> voiceLines(const Track& track);

struct MotifSearchVoice {
    int trackIndex = 0;
    std::string track;
    std::int64_t trackId = 0;
    std::string voice;
    int notes = 0;
};

struct MotifSearchHit {
    int trackIndex = 0;
    std::string voice;
    int voiceOrder = 0;
    DevelopmentOccurrence occurrence;  // MG-680 fields (track, track id, type, location, sizes, alternatives)
};

struct MotifSearchReport {
    int motifNotes = 0;
    Tick motifStart = 0, motifEnd = 0;
    int onsetToleranceTicks = 0;
    int topTrackIndex = -1;  // the track MG-680 would search on the whole song
    std::vector<MotifSearchVoice> voices;
    std::vector<MotifSearchHit> hits;  // start tick, track index, voice order, type order
};

// Errors: development.bad_motif (as MG-680), development.no_top_voice (no pitched track).
Result<MotifSearchReport> searchMotifAllVoices(const Composition& song, const std::vector<Note>& motif,
                                               const DevelopmentOptions& options = {});

Json motifSearchReportJson(const MotifSearchReport& report, const DevelopmentOptions& options = {});

}  // namespace mg::analysis
