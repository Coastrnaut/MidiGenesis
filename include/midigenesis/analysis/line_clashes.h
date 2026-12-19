#pragma once
// MG-1471 located line clash report. Every pair of notes from two different pitched parts (tracks whose role is not
// drums or percussion and whose channel is not 9) that sound together is classified as a clash (1 or 11 semitones modulo
// 12, edit::isClash), a unison doubling (same pitch) or an octave doubling (a whole number of octaves apart); other
// pairs are not reported. Each finding is located at the first tick both sound (1-based bar and beat, the section there)
// with the sections where each note starts; a finding whose notes start in different sections is a boundary finding.
// Read-only, deterministic, Qt-free. Contract: specs/1471-mg-1471-evaluation-harmony-musician-measure/contracts/line-clashes.md
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::analysis {

enum class LineFindingKind { Clash, UnisonDoubling, OctaveDoubling };

struct LineFinding {
    LineFindingKind kind = LineFindingKind::Clash;
    std::string partA, partB;  // partA comes first in track order
    int pitchA = 0, pitchB = 0;
    std::string interval;      // "minor second" | "major seventh" | "unison" | "octave"
    Tick tick = 0;             // first tick both notes sound
    int bar = 1;               // 1-based
    int beat = 1;              // 1-based, time map beat of that bar
    std::string section;       // the section at `tick`, "(none)" outside every section
    std::string sectionA, sectionB;  // sections where each note starts
    bool boundary = false;     // sectionA != sectionB
    std::string fromSection, toSection;  // the two start sections in time order (earlier-starting note first)
    bool operator==(const LineFinding&) const = default;
};

struct ClashReport {
    std::vector<LineFinding> findings;  // by tick, then part A's and part B's track index, then pitches
    int clashes = 0;
    int unisonDoublings = 0;
    int octaveDoublings = 0;
};

ClashReport lineClashes(const Composition& song);
std::string lineFindingKindName(LineFindingKind k);  // "clash" | "unison doubling" | "octave doubling"
// One line per finding: "<kind> bar <b> beat <n> (<section> | <A> -> <B>): <partA> <name> against <partB> <name>
// (<interval>)", then "clashes: <n>, unison doublings: <u>, octave doublings: <o>".
std::string lineClashText(const ClashReport& report);

}  // namespace mg::analysis
