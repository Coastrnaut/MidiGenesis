#pragma once
// MG-1264: exact repetition of whole bars in the leads of a song. For each lead: how many of its bars copy the bar
// directly before, the longest block of bars that comes back exactly, and the longest run of bar copies. A run of at
// least kLoopingBarCopies copies gives one advisory finding `melody.looping`. Bars are compared by where notes start in
// the bar, how long they last and their pitch; loudness is ignored. A figure repeated at another pitch is not a copy, and
// a loop of two or more different bars gives no finding. A description of repetition, not a quality judgement.
// Read-only, deterministic, offline, Qt-free. Contract:
// specs/1264-mg-1264-bar-copy-and-looping-findings-for-leads/contracts/lead-repetition.md.
#include <map>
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
    // MG-2996, only with a trace (the overload below): a bar copy whose notes are all later passes of the same written
    // events as the bar it copies is a marked copy (a repeat the song writes as one pattern played again). Marked copies
    // break the looping run. distinctBars = the number of different bars, marked copies included; unmarkedCopies = bars equal
    // to an earlier bar and not a marked copy of any earlier one; loopFilled when bars >= 16 and (bars - unmarkedCopies) * 2 <
    // bars. Advisory descriptions, not metrics.
    bool traced = false;
    int markedBarCopies = 0;
    int distinctBars = 0;
    int unmarkedCopies = 0;
    bool loopFilled = false;
    int unmarkedRun = 0;              // longest run of unmarked copies (decides melody.looping when traced)
    int unmarkedRunFirstBar = -1;
};

struct LeadRepetitionReport {
    std::vector<LeadRepetition> leads;  // track order
    std::vector<Finding> findings;      // melody.looping, in the order of leads
    std::string reason;                 // why `leads` is empty
};

LeadRepetitionReport leadRepetition(const Composition& c);
// MG-2996: the same report with the written event of every note (note id -> the occurrence key's text before '@', from
// an mg.export.occurrences/1 sidecar; "" or absent = untraced). Every lead is traced; findings gain melody.loop_filled.
LeadRepetitionReport leadRepetition(const Composition& c, const std::map<StableId, std::string>& rootEventByNote);
Json leadRepetitionJson(const LeadRepetitionReport& report);

}  // namespace mg::analysis
