#pragma once
// MG-1469: a chord track written under a given melody. The bars of the melody are split into chord spans (one per bar,
// or two halves when no single chord of the vocabulary holds at least 80% of the bar's strong-beat notes and the bar
// splits evenly), and a best path through the chords of a harmonic grammar (theory::grammarFor) is chosen: each span
// scores its strong-beat chord tones (10 each) and other chord tones (1 each), each step the grammar's transition weight
// (or -4 when the grammar does not allow it), a repeated chord -3, the grammar's opening chord +1 on the first span and
// its final chord +3 on the last. Ties keep the earlier vocabulary chord. Deterministic, Qt-free, no random draws.
// A strong-beat note starts on the bar's first tick or, in a bar whose numerator is even, at its middle, within
// HarmonizeOptions::strongTolerance ticks (0 = exactly; a note just before a bar line then counts for the next bar).
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::gen {

struct HarmonizeOptions {
    std::string grammar = "pop";  // pop | classical | jazz | trance | ambient | modal
    bool splitBars = true;        // allow two chords in a bar (see above)
    int low = 48, high = 67;      // register of the chord track
    Tick strongTolerance = 0;     // ticks a played note may sit off a strong beat and still count (lead 2026-12-13)
};

struct HarmonizeReport {
    int spans = 0;
    int strongNotes = 0;        // melody notes on strong beats inside the bars (0: none found, the share means nothing)
    int strongChordTones = 0;   // of them chord tones of the chord sounding there
    double strongShare = 0.0;   // strongChordTones / strongNotes (0 when there are none)
    int distinctChords = 0;
    std::vector<std::string> romans;  // one per span
};

bool isStrongBeat(const TimeMap& tm, Tick t);
// The strong beat within `tolerance` ticks of `t` (the nearest; the next bar's downbeat included), if any.
std::optional<Tick> strongBeatNear(const TimeMap& tm, Tick t, Tick tolerance);
// The melody's bars (0-based, inclusive): from the bar of its first note (a note within `tolerance` before a bar line
// counts for that bar) to the bar where its last note ends. {0, -1} for an empty melody.
std::pair<int, int> melodyBarRange(const std::vector<Note>& melody, const TimeMap& tm, Tick tolerance);

// Chords over bars [startBar, startBar + bars) for the melody's notes. Refusals: harmonize.bad_span (bars < 1 or
// startBar < 0), harmonize.bad_key (a scale the theory library does not know), harmonize.bad_grammar.
Result<std::vector<ChordEvent>> harmonizeMelody(const std::vector<Note>& melody, const TimeMap& tm, const KeySignature& key, int startBar, int bars,
                                                const HarmonizeOptions& options = {}, HarmonizeReport* report = nullptr);

// MG-3828: a run of bars (0-based, inclusive) in which one key holds.
struct KeyStretch {
    int firstBar = 0, lastBar = -1;
    KeySignature key;
    bool operator==(const KeyStretch&) const = default;
};
// The keys that hold in bars [firstBar, lastBar], in bar order: the song's first key and its key changes (the change listed
// last holds when two are at one bar). Neighbours have different keys. Empty when lastBar < firstBar.
std::vector<KeyStretch> keyStretches(const Composition& song, int firstBar, int lastBar);
// "C major from bar 1, Eb major from bar 5" (bars from 1).
std::string keyStretchText(const std::vector<KeyStretch>& stretches);
// harmonizeMelody per stretch, each in its own key and with the opening and closing chords of that key, joined: no chord
// crosses a key change. One stretch gives exactly harmonizeMelody's result. The report sums the stretches; with more than
// one, distinctChords counts chord symbols. Refusals: harmonizeMelody's.
Result<std::vector<ChordEvent>> harmonizeStretches(const std::vector<Note>& melody, const TimeMap& tm, const std::vector<KeyStretch>& stretches,
                                                   const HarmonizeOptions& options = {}, HarmonizeReport* report = nullptr);

// Block chords for the chord events, close position inside [low, high] (one note per pitch class), velocity 72.
std::vector<Note> chordTrackNotes(const std::vector<ChordEvent>& chords, int low, int high);

// Lead 2026-12-13: the harmonized chords go only into the melody's bars [a, b), and only outside the protected spans
// (locked chords, locked sections, chord region locks). Every existing chord outside [a, b) or inside a protected span
// stays; a chord crossing a or b keeps its part outside (cut at the line). `added` are the generated chords as kept
// (cut around protected spans), `chords` the whole new list in time order.
struct HarmonizeMerge {
    std::vector<ChordEvent> chords;
    std::vector<ChordEvent> added;
    int replaced = 0;  // existing chords with a part inside [a, b) outside the protected spans
};
HarmonizeMerge mergeHarmonizedChords(const std::vector<ChordEvent>& existing, const std::vector<ChordEvent>& generated, Tick a, Tick b,
                                     std::vector<std::pair<Tick, Tick>> protectedSpans);

// MG-3827: the whole step of `midigenesis harmonize`, shared by the command and by the tool melody.harmonize: checks the
// melody (tracks[melody]), harmonizes its own bars in the key that holds in each of them (MG-3828), keeps protected chords, and adds the chord
// track (role Chords, program 0, first free channel that is not the drum channel, engine "harmonize"). The song is changed
// only when the call succeeds. The caller checks locks before it stores the song. Refusals, in this order:
// harmonize.drum_melody, harmonize.empty, harmonize.name_taken, harmonize.no_channel, then harmonizeMelody's.
struct HarmonizeSongOptions {
    std::string grammar = "pop";
    bool splitBars = true;
    std::string name = "Harmony";  // of the chord track
};
struct HarmonizeSongReport {
    HarmonizeReport chords;
    int firstBar = 0, lastBar = -1;     // 0-based, inclusive
    Tick strongTolerance = 0;           // a 32nd note
    bool keyAssumed = false;            // the song declares no key; set before the chords are chosen, also when that is refused
    int replaced = 0;                   // existing chords replaced
    std::vector<KeyStretch> keys;       // the keys used, in bar order
    bool keysDiffer = false;            // more than the song's first key was used, or another one: worth telling
    std::size_t protectedSpans = 0;
    std::vector<std::size_t> oldPlayers;  // tracks that still play the chords from before in these bars
};
Status harmonizeSong(Composition& song, std::size_t melody, const HarmonizeSongOptions& options = {}, HarmonizeSongReport* report = nullptr);

// MG-1535 (contract: specs/1535-mg-1535-generation-engines-musician-create-part-1-of-2/contracts/accompany.md): an
// accompaniment for a played part. The result copies the played song's time map (ticks per quarter, every tempo and
// meter change), key, key changes and the key/tempo declared flags, so every bar starts at the same time as in the
// played song; it holds the played track unchanged, a CHORDS track (chordTrackNotes of the chords) and a BASS track
// (each chord's root at the chord's start, held for its span, the lowest pitch with that pitch class in the bass register).
// The chords are harmonizeStretches over the played notes' bars (melodyBarRange), one key per keyStretches stretch
// (MG-3849; specs/3849-mg-3849-accompany-played-part-key-changes): no chord crosses a key change, and a part whose bars
// hold one key gets exactly the earlier single-key result. Refusals: accompany.unknown_track, accompany.unpitched_part (drums or percussion), accompany.empty_part, then the
// harmonizer's codes. Deterministic, Qt-free. Tempo estimation from unquantised timing is out of scope.
struct AccompanyOptions {
    std::string grammar = "pop";
    bool splitBars = true;
    int chordLow = 48, chordHigh = 67;
    int bassLow = 36, bassHigh = 52;
    Tick strongTolerance = -1;  // ticks a played note may sit off a strong beat; -1 = ppq / 8
};
struct AccompanyReport {
    int spans = 0;
    int strongNotes = 0, strongChordTones = 0;
    double strongShare = 0.0;
    double firstBarBpm = 0.0;  // tempo at the first played bar
    int firstBar = 0, lastBar = -1;
    std::vector<KeyStretch> keys;  // MG-3849: the key stretches used, in bar order
};
Result<Composition> accompanyPlayedPart(const Composition& played, StableId track, const AccompanyOptions& options = {},
                                        AccompanyReport* report = nullptr);

}  // namespace mg::gen
