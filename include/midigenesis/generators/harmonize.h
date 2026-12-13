#pragma once
// MG-1469: a chord track written under a given melody. The bars of the melody are split into chord spans (one per bar,
// or two halves when no single chord of the vocabulary holds at least 80% of the bar's strong-beat notes and the bar
// splits evenly), and a best path through the chords of a harmonic grammar (theory::grammarFor) is chosen: each span
// scores its strong-beat chord tones (10 each) and other chord tones (1 each), each step the grammar's transition weight
// (or -4 when the grammar does not allow it), a repeated chord -3, the grammar's opening chord +1 on the first span and
// its final chord +3 on the last. Ties keep the earlier vocabulary chord. Deterministic, Qt-free, no random draws.
// A strong-beat note starts on the bar's first tick or, in a bar whose numerator is even, exactly at its middle.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::gen {

struct HarmonizeOptions {
    std::string grammar = "pop";  // pop | classical | jazz | trance | ambient | modal
    bool splitBars = true;        // allow two chords in a bar (see above)
    int low = 48, high = 67;      // register of the chord track
};

struct HarmonizeReport {
    int spans = 0;
    int strongNotes = 0;        // melody notes on strong beats inside the bars
    int strongChordTones = 0;   // of them chord tones of the chord sounding there
    double strongShare = 0.0;   // strongChordTones / strongNotes (1 when there are none)
    int distinctChords = 0;
    std::vector<std::string> romans;  // one per span
};

bool isStrongBeat(const TimeMap& tm, Tick t);

// Chords over bars [startBar, startBar + bars) for the melody's notes. Refusals: harmonize.bad_span (bars < 1 or
// startBar < 0), harmonize.bad_key (a scale the theory library does not know), harmonize.bad_grammar.
Result<std::vector<ChordEvent>> harmonizeMelody(const std::vector<Note>& melody, const TimeMap& tm, const KeySignature& key, int startBar, int bars,
                                                const HarmonizeOptions& options = {}, HarmonizeReport* report = nullptr);

// Block chords for the chord events, close position inside [low, high] (one note per pitch class), velocity 72.
std::vector<Note> chordTrackNotes(const std::vector<ChordEvent>& chords, int low, int high);

}  // namespace mg::gen
