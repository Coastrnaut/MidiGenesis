#pragma once
// MG-2700: a details view beside the MG-742 voice-leading reports, for real songs:
//  - the version 2 definitions reading, which reads a polyphonic part as lines (sep/1), with the list of split parts;
//  - parallels a style asks for (power chords), moved to their own list and never dropped;
//  - per pair of pitched parts the crossings and the mean distance, counted at the moments of voice.crossing_rate;
//  - which leading-tone findings of the metric reading apply in the key at their bar.
// It changes no metric, no frozen definition and no existing report. Observations, not verdicts. Qt-free, deterministic.
// Contract: specs/2700-mg-2700-extends-mg-742-located-voice-leading-checkers/contracts/voice-details.md.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/theory/checkers.h"

namespace mg::theory {

inline constexpr const char* kVoiceDetailsSchema = "mg.theory.voice_details/1";

enum class VoiceStyle { None, PowerChords };
std::string voiceStyleName(VoiceStyle style);  // none | power_chords
std::optional<VoiceStyle> voiceStyleFromName(const std::string& name);

struct SplitPart {
    int track = 0;
    std::string name;
    std::size_t lines = 0;  // 2 or more
};

struct PartPair {
    int higherTrack = 0, lowerTrack = 0;  // by median pitch; equal medians: by track index
    std::string higher, lower;
    bool ordered = true;      // false for equal medians
    std::size_t moments = 0;  // note starts of any pitched part at which both parts sound
    std::size_t crossings = 0;
    std::optional<double> crossingShare;  // nothing without an order or without a shared moment
    std::optional<double> meanDistance;   // semitones between the nearest notes; negative while the parts cross
};

struct LeadingToneUse {
    std::size_t applies = 0;               // the pitch is the leading tone of the key at its bar
    std::size_t leftOut = 0;               // it is not, or that key has no leading tone
    std::vector<std::string> keysLeftOut;  // the keys at those places, each once, in song order
};

struct VoiceDetails {
    VoiceStyle style = VoiceStyle::None;
    std::vector<SplitPart> splitParts;
    VoiceCheckReport voice;         // definitions version 2, without the intended findings
    std::vector<Finding> intended;  // parallels the style asks for
    std::vector<PartPair> pairs;    // by higher track, then lower track
    LeadingToneUse leadingTone;
};

// True when the scale is known and has a note a semitone below its tonic. "minor" counts: its seventh is raised in cadences.
bool hasLeadingTone(const std::string& scaleName);
// True when the pitches are a root with its fifth, its octave or both, in any octave, and at least two notes.
bool isPowerChord(const std::vector<int>& pitches);

// Errors: those of voicedPassageFromComposition and checkVoiceLeading.
Result<VoiceDetails> voiceDetails(const Composition& c, VoiceStyle style = VoiceStyle::None);
Json voiceDetailsJson(const VoiceDetails& details);

}  // namespace mg::theory
