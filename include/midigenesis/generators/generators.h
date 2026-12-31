#pragma once
// Melody, rhythm and arrangement generators (MG-031..MG-050). Pure C++20, deterministic given a RandomStream.
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/early_note.h"
#include "midigenesis/core/random.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/theory/theory.h"

namespace mg::gen {

using theory::Scale;

// MG-1645: a song made with dotted beats says so in its metadata ("beats" = "dotted"), so that notes made for it later
// count the same way (contextFromComposition in pipeline.h reads it). Other songs have no such entry.
inline constexpr const char* kBeatsMetadata = "beats";
inline constexpr const char* kDottedBeats = "dotted";

// Common harmonic/temporal context for generators.
struct Context {
    TimeMap timeMap{480};
    KeySignature key{0, "major"};
    std::vector<ChordEvent> chords;  // harmony timeline (may be empty)
    // MG-1645: drums, bass, arpeggio and accompaniment patterns count three eighths as one beat in 6/8, 9/8 and 12/8
    // (bars with a multiple of 3 eighths, more than 3). false = every eighth is a beat, as in stored songs.
    bool compoundBeats = false;
    // MG-3487: true = an arpeggio step without a chord always plays the major third (arpeggio version 1).
    bool arpMajorThird = false;
    Scale scale() const;
    const ChordEvent* chordAt(Tick t) const;
    Tick barTick(int bar) const { return timeMap.barToTick(bar); }
    Tick beatTicks(int bar = 0) const { return timeMap.ticksPerBeat(bar); }
    // True when the patterns of this bar count dotted beats of three eighths.
    bool compound(int bar) const {
        const MeterChange m = timeMap.meterAtBar(bar);
        return compoundBeats && m.denominator == 8 && m.numerator > 3 && m.numerator % 3 == 0;
    }
};

// ---------------- MG-031 contour ----------------
enum class Contour { Ascending, Descending, Arch, InvertedArch, Wave, Flat };
struct PhraseSpec {
    Contour contour = Contour::Arch;
    int startBar = 0;
    int bars = 2;
    int low = 60, high = 79;     // inclusive range
    double climaxPosition = 0.6; // 0..1 for arch shapes
    double restProbability = 0.1;
    int notesPerBeat = 2;        // grid density (1 = quarters, 2 = eighths)
    int spanDegrees = 0;         // MG-621: scale pitches the contour covers minus one, centred in the range (0 = all)
    // MG-1263: density as a level 0..1 (below 0 = off, notesPerBeat decides; 0 = one step per beat). n = 1 + 3 level notes per beat on average: each
    // beat gets floor(n) steps, and the fraction is spread evenly (beat j gets one more when floor((j+1) f) > floor(j f)),
    // at most 4 per beat.
    double densityLevel = -1.0;
};
Result<std::vector<Note>> generatePhrase(const PhraseSpec& spec, const Context& ctx, RandomStream& rng);
double contourCorrelation(const std::vector<Note>& notes);  // Pearson correlation pitch vs time

// ---------------- MG-032 / MG-033 motifs ----------------
struct Motif {
    std::string id;
    std::vector<int> degrees;    // scale degree offsets relative to tonic degree 0
    std::vector<Tick> durations; // per note
    std::vector<int> velocities;
};
Motif makeMotif(RandomStream& rng, int length, Tick beat, const std::string& idPrefix = "m");
std::vector<Note> placeMotif(const Motif& m, Tick start, const Context& ctx, int tonicPitch);
std::vector<int> motifIntervals(const Motif& m);
Motif invert(const Motif& m);
Motif retrograde(const Motif& m);
Motif augment(const Motif& m, int factor);
Result<Motif> diminish(const Motif& m, int factor);
Motif transpose(const Motif& m, int degreeSteps);
Motif sequence(const Motif& m, int degreeStep, int repetitions);
MotifDef toMotifDef(const Motif& m, const std::string& provenance);

// ---------------- MG-034 phrase development ----------------
enum class PhrasePair { CallResponse, AntecedentConsequent, QuestionAnswer };
struct PhrasePairResult {
    std::vector<Note> first, second;
    int firstEndDegree;
    int secondEndDegree;
    bool firstEndMoved = false;  // MG-2037: the first ending moved to a tone of the chord sounding under it
    // MG-2037 (lead 2026-12-13): why it moved or not: "off", "moved", "already a chord tone", "no chord under it",
    // "no chord tone within a fifth".
    std::string firstEndReason = "off";
};
Result<PhrasePairResult> generatePhrasePair(PhrasePair type, const Motif& seed, Tick start, int barsEach, const Context& ctx, int tonicPitch, RandomStream& rng);
// MG-2037 (opt-in): with cadenceOnChord the first phrase's ending note (the half cadence or open ending) is a tone of
// the chord sounding at its start: when the fixed degree is not one, it moves to the nearest scale degree that is
// (ties go down), and firstEndDegree reports the degree used. No chord there, or no scale tone of the chord within a
// fifth: the fixed degree stays. Off (default): the output every stored song was made with.
struct PhrasePairOptions { bool cadenceOnChord = false; };
Result<PhrasePairResult> generatePhrasePair(PhrasePair type, const Motif& seed, Tick start, int barsEach, const Context& ctx, int tonicPitch, RandomStream& rng,
                                            const PhrasePairOptions& options);

// ---------------- MG-035 variation ----------------
struct VariationOptions { double ornament = 0.2, passing = 0.3, neighbor = 0.2, syncopation = 0.2, octave = 0.1; };
std::vector<Note> vary(const std::vector<Note>& notes, const Context& ctx, const VariationOptions& opt, RandomStream& rng);

// ---------------- MG-036 constrained search ----------------
struct SearchConstraints {
    int startBar = 0, bars = 2, notesPerBeat = 1;
    int low = 60, high = 76, maxLeap = 7;
    int endPitchClass = -1;          // required final pitch class, -1 = tonic
    bool chordTonesOnStrongBeats = true;
    int beamWidth = 32;
    // MG-2287 tied repeat pattern (contract specs/2287-mg-2287-extends-mg-036-constrained-melody-search/contracts/
    // melody-conflict.md): per position -1 (free) or an earlier position whose pitch it repeats; empty = none. With
    // tieRepeats a position repeating the one just before it extends that note. Defaults keep every MG-036 output.
    std::vector<int> repeatOf;
    bool tieRepeats = false;
};
// Errors search.bad_spec (also for a repeat entry that is not -1 or an earlier position, or a pattern longer than the
// positions) and search.infeasible (MG-2287: the message ends with the minimal conflict set, "a line exists, widen the
// beam (beamWidth N)" or "undecided within the search budget").
Result<std::vector<Note>> constrainedMelody(const SearchConstraints& c, const Context& ctx, RandomStream& rng);
// MG-2239 AC-1 (specs/2239-...-2-of-2-8): an exact answer to "does any melody meet these constraints?" (the beam search's
// filters with no pruning), and the minimal conflict set over the musician's four constraints, found with QuickXplain
// (Junker 2004). A constraint outside the set takes its loosest form: range 21..108, max_leap 127, any end pitch class,
// no strong-beat chord tones. Names, in this order: range, max_leap, end_pitch_class, chord_tones_on_strong_beats.
bool melodyFeasible(const SearchConstraints& c, const Context& ctx);
struct MelodyConflict {
    enum class Kind { Feasible, BackgroundOnly, Conflict } kind = Kind::Feasible;
    std::vector<std::string> names;  // Conflict only
};
MelodyConflict minimalMelodyConflict(const SearchConstraints& c, const Context& ctx);

// MG-2287: exact feasibility of a request and, when infeasible, a minimal conflict set among the active constraints
// range, max_leap, end_pitch, chord_tones_strong_beats, repeat_pattern (deletion order; no named one can be dropped).
inline constexpr std::size_t kMelodyConflictNodeBudget = 200000;
struct MelodyConflictReport {
    std::string status;                 // feasible | infeasible | undecided
    std::vector<std::string> conflict;  // fixed order; empty unless infeasible
    std::size_t nodes = 0;
};
Result<MelodyConflictReport> explainMelodyConflict(const SearchConstraints& c, const Context& ctx);

// ---------------- MG-037 Markov ----------------
struct MarkovModel {
    int order = 1;
    std::map<std::vector<int>, std::map<int, int>> counts;  // context -> next interval -> count
};
struct TrainingSequence { std::vector<int> pitches; std::string provenance; };  // provenance "original" or "approved:<id>"
Result<MarkovModel> trainMarkov(const std::vector<TrainingSequence>& corpus, int order);
std::vector<int> sampleMarkov(const MarkovModel& m, int startPitch, int length, int low, int high, RandomStream& rng);
// MG-2288: the original exercises the markov_order1/2 strategies train on (the baseline corpus).
const std::vector<TrainingSequence>& markovBaselineCorpus();
// MG-2288: how likely an interval list is under an order-1 model. The first interval is scored by the model's unigram
// (every counted next interval, as sampleMarkov's fallback), the others by the previous interval's context; add-one
// smoothing over `vocabulary` (so no probability is 0). meanLog2 = mean log2 probability per interval; seenShare = share
// of intervals whose context the model has counted (the first: the unigram has the interval). Empty list: 0, 0, 0.
struct MarkovScore {
    double meanLog2 = 0.0;
    double seenShare = 0.0;
    std::size_t intervals = 0;
};
MarkovScore markovIntervalScore(const MarkovModel& m, const std::vector<int>& intervals, const std::set<int>& vocabulary);
// MG-2383 (contract specs/2383-mg-2383-extends-mg-222-constrained-melody-search/contracts/oracle-and-distinctness.md):
// keeps a training corpus, the walks sampled from it and the expectation (evaluation) set apart. Sequences are compared by
// their interval lists (transposed copies count); a sequence of fewer than 2 pitches is never matched. `copies` holds the
// earliest window of `window` pitches per walk/corpus pair whose intervals are equal. Error markov.bad_window (window < 2).
struct MarkovSetReport {
    struct Shared { std::size_t corpus = 0, expectation = 0; };
    struct Copy { std::size_t walk = 0, corpus = 0, walkStart = 0, corpusStart = 0; };
    struct WalkHeld { std::size_t walk = 0, expectation = 0; };
    std::vector<Shared> shared;      // corpus / expectation pairs with equal interval lists
    std::vector<Copy> copies;        // walk windows copied from a corpus sequence
    std::vector<WalkHeld> walkHeld;  // walks equal to an expectation sequence
    bool clean() const { return shared.empty() && copies.empty() && walkHeld.empty(); }
};
Result<MarkovSetReport> markovSetDistinctness(const std::vector<TrainingSequence>& corpus, const std::vector<std::vector<int>>& walks,
                                              const std::vector<std::vector<int>>& expectation, int window = 8);

// ---------------- MG-038..MG-040 rhythm ----------------
std::vector<bool> euclidean(int pulses, int steps, int rotation = 0);
std::string patternString(const std::vector<bool>& p);
struct GrooveTemplate { std::string name; std::vector<double> offsets; std::vector<double> accents; int stepsPerBeat; };
const std::vector<GrooveTemplate>& grooveTemplates();
Result<GrooveTemplate> findGroove(const std::string& name);
// Applies offsets (fraction of a grid step) and accents; notes never cross bar lines; "straight" is identity.
std::vector<Note> applyGroove(const std::vector<Note>& notes, const GrooveTemplate& g, double amount, const Context& ctx);
struct PolyLayer { int pulses; std::vector<Tick> onsets; };
Result<std::vector<PolyLayer>> polyrhythm(const std::vector<int>& ratios, Tick cycleTicks);
Result<std::vector<Tick>> additiveMeter(const std::vector<int>& groups, Tick unitTicks);  // e.g. {2,2,3} eighths

// ---------------- MG-041 drums ----------------
namespace gm {
inline constexpr int Kick = 36, Snare = 38, Clap = 39, ClosedHat = 42, PedalHat = 44, OpenHat = 46, LowTom = 45, MidTom = 47,
                     HighTom = 50, Crash = 49, Ride = 51;
}
// MG-653: energy also scales every hit velocity continuously (x(1 + 0.5 (energy - 0.7)); exactly x1 at the default 0.7)
// on top of the pattern thresholds, and velocityScale scales every hit (default 1.0 = unchanged). energyVelocity = false
// keeps the threshold-only response (the full-song engine, which applies its own continuous section dynamics).
// rules (MG-1550/MG-1493): 1 = the pattern rules every stored song was made with (unchanged); 2 = a closed hat never
// sounds on a step that has an open hat, and energy below 0.5 thins the pattern (fewer hats, extra kicks and ghost
// notes) instead of playing one base pattern for every value from 0 to 0.5. See kDrumRulesLatest.
struct DrumSpec { std::string style = "four_on_floor"; int startBar = 0; int bars = 4; double energy = 0.7; bool fillAtEnd = true; double ghostNotes = 0.2; double velocityScale = 1.0; bool energyVelocity = true; int rules = 1; };
inline constexpr int kDrumRulesLatest = 2;
Result<std::vector<Note>> generateDrums(const DrumSpec& s, const Context& ctx, RandomStream& rng);
std::vector<std::string> drumStyles();

// ---------------- MG-042..MG-045 accompaniment ----------------
struct BassSpec { std::string style = "root_fifth"; int startBar = 0; int bars = 4; int low = 28, high = 55; int maxLeap = 12; };
Result<std::vector<Note>> generateBass(const BassSpec& s, const Context& ctx, RandomStream& rng);
std::vector<std::string> bassStyles();

struct ArpSpec { std::string pattern = "up"; int startBar = 0; int bars = 2; int notesPerBeat = 4; double gate = 0.8; int octaves = 1; int basePitch = 60; };
// MG-3487: the third of an arpeggio step on which no chord sounds: 3 when the key's scale has a minor and no major third
// over the tonic, else 4; always 4 with ctx.arpMajorThird.
int arpFallbackThird(const Context& ctx);
Result<std::vector<Note>> generateArpeggio(const ArpSpec& s, const Context& ctx, RandomStream& rng);
std::vector<std::string> arpPatterns();

struct CompSpec { std::string style = "block"; int startBar = 0; int bars = 4; int low = 48, high = 76; };
Result<std::vector<Note>> generateAccompaniment(const CompSpec& s, const Context& ctx, RandomStream& rng);
std::vector<std::string> compStyles();

struct PadSpec { int startBar = 0; int bars = 4; int voices = 4; int low = 48, high = 84; double evolve = 0.3; double sparseLayer = 0.0; int maxSimultaneous = 6; };
Result<std::vector<Note>> generatePad(const PadSpec& s, const Context& ctx, RandomStream& rng);

// ---------------- MG-046 orchestration ----------------
struct Lane { TrackRole role; int low; int high; double density; };  // density = max notes per beat
std::vector<Lane> defaultLanes();
struct ClashReport { int clashes; std::vector<std::string> details; };
ClashReport findClashes(const std::vector<Track>& tracks);  // same pitch, overlapping, different tracks
// Moves pitched notes into lane registers by octaves and thins notes beyond the density budget (never locked notes).
int orchestrate(std::vector<Track>& tracks, const std::vector<Lane>& lanes, const TimeMap& tm);
Track doubleTrack(const Track& src, int octaveShift, TrackRole role, StableId newId, Composition& idSource);

// ---------------- MG-047 sections ----------------
// tension (research mismatch item 14, MG-637): optional declared section tension 0..1; absent = neutral 0.5 (the song engine
// plays the same notes as before). composeSong realizes a declared value with gen::applyTension (generators/tension.h).
struct FormSection { std::string label; std::string type; int bars; double energy; std::optional<double> tension{}; };
std::vector<std::string> formTemplates();
Result<std::vector<FormSection>> formTemplate(const std::string& name);  // template id, or an inline "label:bars,..." list (MG-290)
Result<std::vector<FormSection>> parseForm(const std::string& spec);  // "intro:8,verse:16,chorus:16"
// Plans sections into the composition; locked existing sections are preserved in place.
Status planSections(Composition& c, const std::vector<FormSection>& form);

// ---------------- MG-048 transitions ----------------
struct TransitionSpec { std::string kind = "fill"; int boundaryBar = 8; int windowBeats = 4; };  // fill, pickup, riser, bridge
Result<std::vector<Note>> generateTransition(const TransitionSpec& s, const Context& ctx, const KeySignature& nextKey, RandomStream& rng);

// ---------------- MG-049 recurrence ----------------
struct RecurrenceInstance { std::string sectionLabel; Tick start; std::string transform; };
struct RecurrenceResult { std::vector<Note> notes; std::vector<RecurrenceInstance> instances; };
Result<RecurrenceResult> recurTheme(const Motif& theme, const std::vector<Section>& sections, const std::vector<std::string>& targetLabels,
                                    const Context& ctx, int tonicPitch, RandomStream& rng);
// Similarity 0..1 between a reference interval sequence and the best-matching window in notes (transposition tolerant).
double motifSimilarity(const std::vector<int>& intervals, const std::vector<Note>& notes);

// ---------------- MG-050 humanization ----------------
// MG-2116: one section for the velocity arc: its start, the end of its first bar and its end (start < firstBarEnd <= end).
struct ArcSpan { Tick start = 0, firstBarEnd = 0, end = 0; };
struct HumanizeOptions {
    double timing = 0.5; double velocity = 0.5; double gate = 0.3; int maxOffsetTicks = kMaxEarlyTicks; double phraseArc = 0.5;
    // MG-2116: sorted by start; empty = the arc of every four bars (today). A note inside a span takes the arc of that section,
    // softest in its first bar; a note outside every span keeps the four-bar arc.
    std::vector<ArcSpan> sectionSpans;
};
std::vector<Note> humanize(const std::vector<Note>& notes, const HumanizeOptions& opt, const TimeMap& tm, RandomStream& rng);

}  // namespace mg::gen
