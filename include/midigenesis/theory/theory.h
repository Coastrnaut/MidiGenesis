#pragma once
// Music theory library (MG-021..MG-030): scales, spelling, chords, roman numerals, harmonic grammar,
// voice leading, substitutions, modulation, tension, counterpoint and instrument knowledge. Pure C++20.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::theory {

inline int pc(int pitch) { return ((pitch % 12) + 12) % 12; }

// ---------------- MG-021 scales and modes ----------------
struct Scale {
    std::string name;
    std::vector<int> intervals;  // ascending semitone offsets from tonic, first = 0, all < 12
    bool heptatonic() const { return intervals.size() == 7; }
};
const std::vector<Scale>& builtinScales();
Result<Scale> findScale(const std::string& name);
// MG-4194: the built-in scale has a minor third above its root (3 semitones) and no major third (4). The one rule of the
// third that the MIDI file (version 3), score.musicxml and the text scores use for a scale without an exact key
// signature: such a scale is written with its root's minor key, any other with its root's major key. False for a name
// that is not a built-in scale.
bool minorThirdOnly(const std::string& scale);
Result<Scale> makeUserScale(const std::string& name, std::vector<int> intervals);
std::vector<int> scalePitchClasses(int tonic, const Scale& s);
bool inScale(int pitch, int tonic, const Scale& s);
// Degree may be negative or exceed the scale length (wraps across octaves). degree 0 = tonic in octave of `tonicPitch`.
int degreeToPitch(int degree, int tonicPitch, const Scale& s);
// Nearest scale pitch (ties resolve downward for determinism).
int snapToScale(int pitch, int tonic, const Scale& s);
// Scale degree index of a pitch (or -1 if not in scale).
int degreeOf(int pitch, int tonic, const Scale& s);

// Note names: tonic name like "D", "Bb", "F#". Heptatonic scales get one letter per degree.
Result<std::vector<std::string>> spellScale(const std::string& tonicName, const Scale& s);
Result<int> pitchClassFromName(const std::string& name);  // "C#" -> 1, "Bb" -> 10, "E#" -> 5
std::string spellPitchClass(int pitchClass, bool preferFlats);
bool keyPrefersFlats(int tonic, const std::string& scaleName);

// ---------------- MG-022 chords ----------------
struct ChordQuality {
    std::string symbol;            // canonical suffix: "", "m", "7", "maj7", "m7b5", ...
    std::vector<int> intervals;    // semitones from root
    std::string name;
};
const std::vector<ChordQuality>& chordQualities();
struct Chord {
    int root = 0;                  // pitch class
    ChordQuality quality;
    int bass = -1;                 // pitch class or -1 (root position)
    std::vector<int> pitchClasses() const;  // unique, root first then by interval
    std::string symbol(bool preferFlats = false) const;
};
Result<Chord> parseChordSymbol(const std::string& symbol);
Result<Chord> makeChord(int root, const std::string& qualitySuffix, int bass = -1);
// Close-position realization: root (or bass) near `basePitch`, inversion 0..n-1.
std::vector<int> realizeChord(const Chord& c, int basePitch, int inversion = 0);

// ---------------- MG-023 roman numerals ----------------
struct RomanChord {
    std::string text;      // as parsed, e.g. "V7/ii"
    int degree = 1;        // 1..7 of the function (target for secondaries)
    int accidental = 0;    // -1 flat, +1 sharp applied to the root degree
    std::string quality;   // chord quality suffix after resolution
    int secondaryOf = 0;   // 0 = none, else target degree (V/x)
};
Result<RomanChord> parseRoman(const std::string& text);
// Realize in key: major keys use the major scale, minor keys natural minor with raised leading tone for V/vii°.
Result<Chord> romanToChord(const RomanChord& r, const KeySignature& key);
Result<Chord> romanToChord(const std::string& text, const KeySignature& key);
// MG-5166: a flat on a degree that the key has already lowered (bIII, bVI, bVII in minor; the lowered degrees of the modes)
// lowers it twice: bVI in D minor is A, while VI is Bb. nullopt for every other numeral, for secondary ones (bVII/V) and for
// text that is no numeral. romanToChord is unchanged; the two chords named are the ones it gives.
struct LoweredTwice {
    std::string plain;    // the numeral without the flat
    std::string message;  // "bVI in D minor is A: the key's own sixth chord VI is already Bb, and the b lowers it once more"
    std::string hint;     // "write VI for Bb, or the chord name A if you mean that"
};
std::optional<LoweredTwice> loweredTwice(const std::string& numeral, const KeySignature& key);
enum class Cadence { None, Authentic, Plagal, Half, Deceptive };
Cadence classifyCadence(const std::string& penultimate, const std::string& final);
// MG-4137: the same rule on parsed numerals; the string form parses and calls this one.
Cadence classifyCadence(const RomanChord& penultimate, const RomanChord& final);
// MG-4137: a chord read as a degree of the key (the inverse of romanToChord): the root placed on the key's scale, chosen
// as romanToChord chooses it; in a minor key a diminished chord on the raised leading tone is degree 7. A root off the
// scale gives no reading.
std::optional<RomanChord> romanOfChord(const Chord& chord, const KeySignature& key);
std::string cadenceName(Cadence c);

// ---------------- MG-024 harmonic grammar ----------------
enum class HarmonicFunction { Tonic, Predominant, Dominant };
struct GrammarRule { std::string from; std::string to; double weight; };
struct HarmonicGrammar {
    std::string name;
    bool minorKey = false;
    std::vector<std::string> vocabulary;          // roman numerals
    std::vector<GrammarRule> rules;               // allowed transitions with weights
    std::string start = "I";
    std::vector<std::string> cadenceApproach;     // chords allowed before the final cadence chord
    std::string final = "I";
};
HarmonicGrammar grammarFor(const std::string& genre, bool minorKey);  // "pop","classical","jazz","trance","ambient","modal"
struct ProgressionStep { std::string roman; int bars = 1; bool exception = false; std::string note; };
struct ProgressionRequest {
    int bars = 8;
    int barsPerChord = 1;
    Cadence endCadence = Cadence::Authentic;   // Authentic or Half or Plagal or Deceptive or None
    double exceptionRate = 0.0;                // probability of an intentional out-of-grammar chord (labeled)
};
Result<std::vector<ProgressionStep>> generateProgression(const HarmonicGrammar& g, const ProgressionRequest& req, RandomStream& rng);
bool transitionAllowed(const HarmonicGrammar& g, const std::string& from, const std::string& to);
HarmonicFunction functionOf(const std::string& roman);

// ---------------- MG-025 voice leading ----------------
struct VoiceRange { int low; int high; };
struct VoiceLeadingOptions {
    std::vector<VoiceRange> voices = {{48, 64}, {55, 69}, {60, 74}, {64, 79}};  // bottom..top
    bool forbidCrossing = true;
    int maxSpacing = 12;          // between adjacent upper voices
    bool requireRoot = true;      // root present in every voicing
};
// Returns one voicing (pitches bottom..top) per chord minimizing total absolute movement.
Result<std::vector<std::vector<int>>> voiceLead(const std::vector<Chord>& chords, const VoiceLeadingOptions& opt);
std::vector<std::vector<int>> candidateVoicings(const Chord& c, const VoiceLeadingOptions& opt);
int movementCost(const std::vector<int>& a, const std::vector<int>& b);

// ---------------- MG-026 substitutions ----------------
struct SubstitutionOptions { bool diatonic = true; bool borrowed = true; bool tritone = false; double probability = 0.5; };
struct SubstitutionRecord { std::size_t index; std::string from; std::string to; std::string rule; };
// Operates on roman numerals in a key; locked indices are never changed.
std::vector<SubstitutionRecord> substitute(std::vector<std::string>& romans, const std::vector<bool>& locked, bool minorKey,
                                           const SubstitutionOptions& opt, RandomStream& rng);

// ---------------- MG-027 modulation ----------------
struct ModulationPlan {
    std::vector<std::string> fromKeyRomans;  // chords before the boundary (in old key)
    std::vector<std::string> toKeyRomans;    // chords from the boundary (in new key), ending with cadence
    std::string pivot;                       // pivot chord symbol (if any)
    std::string method;                      // "pivot" or "direct"
};
Result<ModulationPlan> planModulation(const KeySignature& from, const KeySignature& to);
// Apply to a composition: writes chords/keyChange around `bar` (bars of 1 chord each).
Status applyModulation(Composition& c, int bar, const KeySignature& to, int chordBars = 1);

// ---------------- MG-028 tension ----------------
double chordTension(const Chord& chord, const KeySignature& key);  // 0 (stable tonic) .. 1 (unstable)
struct ResolutionReport { bool resolved; double finalTension; std::string label; };
ResolutionReport analyzeResolution(const std::vector<Chord>& chords, const KeySignature& key, bool intentionalOpenEnding = false);

// ---------------- MG-029 counterpoint ----------------
struct CounterpointOptions { bool strict = true; int above = 1; int lowLimit = 48; int highLimit = 84; };
struct CounterpointViolation { std::size_t index; std::string rule; };
std::vector<CounterpointViolation> checkFirstSpecies(const std::vector<int>& cantus, const std::vector<int>& counter, const CounterpointOptions& opt);
Result<std::vector<int>> generateFirstSpecies(const std::vector<int>& cantus, const KeySignature& key, const CounterpointOptions& opt, RandomStream& rng);
// MG-1545 (AC-4): a first-species result's rules. Hard rules (enforced by the MG-029 search) each with its violation
// count: out-of-scale, dissonance, voice-crossing, range, leap, parallel-perfect, perfect-start, perfect-end, length.
// Soft rules (style, not enforced), counted apart: big-leap (more than a fourth, up to an octave), repeated-note (three
// equal pitches in a row), parallel-imperfect-run (more than three consecutive parallel thirds or sixths). Soft
// violations never count as hard failures.
struct CounterpointRuleReport {
    std::vector<std::pair<std::string, int>> hard;  // every hard rule, in the order above
    std::vector<std::pair<std::string, int>> soft;  // every soft rule, in the order above
    int softViolations = 0;
    bool hardOk = true;
};
CounterpointRuleReport counterpointRules(const std::vector<int>& cantus, const std::vector<int>& counter, const KeySignature& key,
                                         const CounterpointOptions& opt);
bool isConsonant(int interval);
// MG-1541: the same search with the candidates it rejected and the rule each broke
// (contract: specs/1541-mg-1541-generation-engines-musician-create-part-1-of-2-part-7/contracts/traced-first-species.md).
// Rules: out-of-scale, dissonance, perfect-start, perfect-end, leap, the MG-029 pair rules (voice-crossing, range,
// parallel-perfect, ...), dead-end (drawn, then backtracked). Distinct rejections are listed once in search order, at
// most kCounterpointTraceLimit, and all are counted. `chosen` equals generateFirstSpecies' line for the same inputs.
inline constexpr std::size_t kCounterpointTraceLimit = 256;
struct CounterpointReject { std::size_t index; int pitch; int previous; std::string rule; };  // previous -1 at position 0
struct CounterpointTrace {
    std::vector<int> chosen;
    std::vector<CounterpointReject> rejected;
    std::size_t totalRejected = 0;
};
Result<CounterpointTrace> generateFirstSpeciesTraced(const std::vector<int>& cantus, const KeySignature& key, const CounterpointOptions& opt,
                                                     RandomStream& rng);
// "chosen: ...", "rejected: N (showing M)", then "position i: pitch p after q: rule".
std::vector<std::string> counterpointTraceLines(const CounterpointTrace& t);

// ---------------- MG-030 instruments ----------------
struct InstrumentProfile {
    std::string name;
    TrackRole role;
    int program;            // GM program 0..127 (ignored for drums)
    int low, high;          // sounding MIDI range (playable estimate)
    int transposition;      // written = sounding + transposition (semitones)
    int maxPolyphony;
    std::vector<Articulation> articulations;
};
const std::vector<InstrumentProfile>& instruments();
// MG-3712: the other GM guitar and bass programs, for range checks and lookups only (not offered by generation).
const std::vector<InstrumentProfile>& gmRangeInstruments();
Result<InstrumentProfile> findInstrument(const std::string& name);
const InstrumentProfile& defaultInstrumentFor(TrackRole r);
// MG-618: the catalogued instrument with this role AND GM program, else the role default; `source` says which.
enum class RangeSource { Program, RoleDefault, Tuning };  // Tuning: MG-3538, see low_tuning.h
struct ResolvedInstrument {
    const InstrumentProfile* profile = nullptr;
    RangeSource source = RangeSource::RoleDefault;
};
ResolvedInstrument instrumentForTrack(TrackRole role, int program);
// MG-4139: the first catalogued instrument with this GM program in any pitched role (instruments(), then
// gmRangeInstruments(); the drum kit is skipped); nullptr when the catalogue does not know the program.
const InstrumentProfile* catalogueInstrumentForProgram(int program);
std::string midiPitchName(int pitch);  // 26 -> "D1", 60 -> "C4" (sharps)
struct InstrumentIssue { StableId noteId; std::string rule; };
std::vector<InstrumentIssue> checkInstrument(const Track& t, const InstrumentProfile& p);
// Octave-shifts out-of-range notes into range (deterministic); returns number changed. Locked notes untouched.
int fitToRange(Track& t, const InstrumentProfile& p);

}  // namespace mg::theory
