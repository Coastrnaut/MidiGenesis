#pragma once
// MG-1486 playability profile. Beyond pitch range (the MG-618 hard gate), lists each note of a pitched part that makes the
// part sound more notes together than its instrument plays (the MG-030 table's simultaneous-note limit) or, for keyboard
// instruments, more hand groups than the player has hands (hand-span table below: a playable estimate). Every finding is
// located by tick, 1-based bar and beat, and note. Read-only, deterministic, Qt-free; the hard gate and every metric are
// unchanged. Contract: specs/1486-mg-1486-evaluation-metric-catalog-and-calibration-musician-guard/contracts/playability-profile.md
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::analysis {

// A keyboard instrument's hands and the span one hand reaches (semitones, lowest to highest pitch of the group).
struct HandSpan {
    int hands = 2;
    int semitones = 14;
};
// acoustic_piano and electric_piano: 2 hands of 14 semitones (a major ninth); nullopt for every other instrument.
std::optional<HandSpan> handSpanFor(const std::string& instrument);

enum class PlayabilityKind { Polyphony, HandSpan };

struct PlayabilityFinding {
    PlayabilityKind kind = PlayabilityKind::Polyphony;
    std::string part;          // track name
    Tick tick = 0;             // the note's onset
    int bar = 1;               // 1-based
    int beat = 1;              // 1-based, time map beat of that bar
    int pitch = 0;
    std::string pitchName;     // e.g. "C4"
    int measured = 0;          // notes sounding (Polyphony) or hands needed (HandSpan)
    int limit = 0;             // the instrument's simultaneous-note limit, or its hands
    int span = 0;              // HandSpan: semitones per hand; 0 for Polyphony
    std::string instrument;
    bool operator==(const PlayabilityFinding&) const = default;
};

struct PlayabilityPart {
    std::string part;
    std::string instrument;
    std::string source;        // "program" | "role default" | "tuning"
    bool handSpanChecked = false;
    int polyphonyFindings = 0;
    int handSpanFindings = 0;
    bool operator==(const PlayabilityPart&) const = default;
};

struct PlayabilityReport {
    std::vector<PlayabilityFinding> findings;  // by tick, then part (track order), then pitch, polyphony before hand span
    std::vector<PlayabilityPart> parts;        // pitched parts in track order
    int polyphonyFindings = 0;
    int handSpanFindings = 0;
};

// Parts: tracks whose role is not drums or percussion and whose channel is not 9. Instrument: theory::instrumentInSong
// (the MG-618 rule). Sounding at t: start <= t < start + length, length > 0.
PlayabilityReport playabilityProfile(const Composition& song);
std::string playabilityKindName(PlayabilityKind k);  // "polyphony" | "hand span"
// One line per finding, one per part, then "polyphony findings: <p>, hand-span findings: <h>" (see the contract).
std::string playabilityText(const PlayabilityReport& report);

}  // namespace mg::analysis
