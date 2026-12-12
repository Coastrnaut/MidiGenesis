#pragma once
// MG-1264: exact repetition of whole bars in the leads of a song. For each lead: how many of its bars copy the bar
// directly before, the longest block of bars that comes back exactly, and the longest run of bar copies. A run of at
// least kLoopingBarCopies copies gives one advisory finding `melody.looping`. Bars are compared by where notes start in
// the bar, how long they last and their pitch; loudness is ignored. A figure repeated at another pitch is not a copy, and
// a loop of two or more different bars gives no finding. A description of repetition, not a quality judgement.
// Read-only, deterministic, offline, Qt-free. Contract:
// specs/1264-mg-1264-bar-copy-and-looping-findings-for-leads/contracts/lead-repetition.md.
#include <string>
#include <vector>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kLeadRepetitionSchema = "mg.lead_repetition/1";
inline constexpr int kLoopingBarCopies = 3;     // copies in a row, so one bar heard four times; a convention, uncalibrated
inline constexpr int kRepeatSearchBars = 4096;  // the longest exact repeat is searched in the first bars up to this number

struct LeadRepetition {
    int track = -1;                   // index into Composition::tracks; -1 = a melody line taken from several tracks
    std::string name;                 // track name, or "melody line"
    std::string source;               // lead | melody_line
    std::vector<std::string> tracks;  // the tracks the notes come from
    int bars = 0;                     // bars in which a note of the lead starts
    int barCopies = 0;                // of these, bars equal to the bar directly before
    double barCopyShare = 0.0;        // barCopies / bars
    int longestExactRepeatBars = 0;   // longest block of bars that comes back later without overlap
    int maxConsecutiveBarCopies = 0;
    int runFirstBar = -1;             // 0-based bar that the first longest run copies; -1 without a copy
};

struct LeadRepetitionReport {
    std::vector<LeadRepetition> leads;  // track order
    std::vector<Finding> findings;      // melody.looping, in the order of leads
    std::string reason;                 // why `leads` is empty
};

LeadRepetitionReport leadRepetition(const Composition& c);
Json leadRepetitionJson(const LeadRepetitionReport& report);

}  // namespace mg::analysis
