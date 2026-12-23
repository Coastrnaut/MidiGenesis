#pragma once
// MGL harmony language (MG-152). Contract: specs/152-mg-152-harmony-language/contracts/harmony-language.md and
// mgl-ast-v1.md §9. Resolves roman numerals and absolute chords to exact chord spans on the MG-151 timeline,
// applies voicings, modulations, cadence goals and locked segments, transposes harmony intent and writes chord
// events into the score of record without ever changing a locked chord. Part of mg_core: no Qt, no I/O.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

// Expanded progression: one entry per harmony bar (repeat groups unrolled), each the chord items of that bar.
std::vector<std::vector<std::string>> expandHarmonyBars(const HarmonyStmt& h);

// Static harmony rules (mgl.harm.*) for every harmony in the document; called by validateSemantics.
// `harmonyIndex` paths are "/harmonies/<i>/...". Needs no timeline.
std::vector<Diagnostic> checkHarmony(const Document& doc);

// MG-4137: the cadence two chords make, read as numerals or as chord names in `key` (the key in force at the goal bar).
// checked is false when a chord cannot be read: reason then names the chord and the key, or says there is no key.
struct CadenceReading {
    bool checked = false;
    std::string type;    // cadenceName: "authentic", "half", "plagal", "deceptive" or "none", when checked
    std::string reason;  // when not checked
};
CadenceReading readCadence(const std::string& prev, const std::string& last, const std::optional<KeySpec>& key);
// "<prev> -> <last> is not a cadence" or "... is a <type> cadence": the reading as the plan check and mgl effects word it.
std::string cadencePairText(const std::string& prev, const std::string& last, const std::string& type);

struct ChordSpan {
    Tick start = 0;
    Tick end = 0;
    int bar = 1;          // MGL bar
    int harmonyBar = 1;   // 1-based bar of the expanded progression
    std::string harmony;  // harmony name
    std::string text;     // chord item as written (roman numeral or chord symbol)
    bool roman = false;
    std::string symbol;   // spelled absolute chord symbol
    int root = 0;         // pitch class
    std::string quality;  // theory quality suffix
    int bass = -1;        // pitch class or -1
    std::vector<int> pitchClasses;
    KeySpec key;          // key in force (empty tonic when the plan has no key)
    bool locked = false;
    std::vector<int> voicing;  // MIDI pitches, ascending
};

struct HarmonyRealization {
    std::vector<ChordSpan> spans;  // ordered by start tick
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return !hasErrors(diagnostics); }
};

// Places harmonies on the timeline: sections in order from bar 1 (section HARMONY, else "main"), the expanded
// progression cycling within each section; without sections the first harmony from bar 1 for its own length.
HarmonyRealization realizeHarmony(const Document& doc, const MusicalTimeline& timeline);

// Moves the document key, modulation keys and absolute chord roots/basses by `semitones`; roman numerals,
// voicings, cadences, locks and all positions are unchanged.
Result<Document> transposeHarmony(const Document& doc, int semitones);

// Score chord events (symbol, roman text, root, pitch classes, bass, locked) for the realization.
std::vector<ChordEvent> toChordEvents(const HarmonyRealization& r);

// Replaces the composition's chord list with `events` unless an existing locked chord would not be reproduced
// exactly; then fails with "mgl.harm.locked" and leaves the composition untouched.
Status applyHarmony(Composition& c, const std::vector<ChordEvent>& events);

}  // namespace mg::mgl
