#pragma once
// A/B playback plan (MG-500). Contract: specs/500-mg-500-a-b-playback/contracts/ab-playback.md.
// Prepares the two render copies of an A/B audition so that only the music differs: B (the candidate) gets, for every
// track it shares with A (the original, by stable track ID), A's channel, program, mute and solo flags and A's tick-0
// MIDI volume (CC7) and pan (CC10); the same preview mix (MG-516 trims and preview mutes) is then applied to both. Every
// setting B had that differed is reported (so an instrument change made by the candidate is never hidden silently).
// Also the switching rule: a switch keeps the musical position (the same tick through each side's own tempo map, so a
// candidate with another tempo map continues at the same bar and beat) and plays again only when it was playing. The
// content keys name the exact material (record hash or revision token plus the mix key), so audio of anything else is
// never reused. Pure: no Qt, no audio device, no network; part of mg_core.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/export/mixer.h"

namespace mg::exporter {

enum class AbSide { A, B };
const char* abSideName(AbSide s);  // "A" | "B"

struct AbPair {
    Composition a, b;               // the render copies (inputs are never modified)
    std::string keyA, keyB;         // content keys: "ab|A|<idA>|<mix>" and "ab|B|<idB>|<mix>"
    std::vector<std::string> aligned;  // one line per setting of B replaced by A's, e.g. "Bass: program 33 -> 32 (A's)"
    std::vector<std::string> onlyInB;  // tracks only in the candidate: played with their own settings
};
// `idA`/`idB` identify the material (e.g. the base revision token and the candidate record hash).
AbPair prepareAbPair(const Composition& original, const Composition& candidate, const PreviewMix& mix, const std::string& idA,
                     const std::string& idB);

struct AbSwitch {
    double toSeconds = 0.0;  // where the other side starts
    bool resume = false;     // play after loading (only when it was playing)
    std::string text;        // e.g. "Switched to B at bar 5 beat 1 (playing)"
};
// Same tick: tick = from.timeMap.secondsToTick(position), toSeconds = to.timeMap.tickToSeconds(tick), clamped to the
// end of `to` (seconds of its last note end).
AbSwitch planAbSwitch(const Composition& from, const Composition& to, double positionSeconds, bool playing, AbSide target);

}  // namespace mg::exporter
