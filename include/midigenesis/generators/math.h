#pragma once
// Generator registry (MG-051) and mathematical composition engines (MG-052..MG-058).
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/generators.h"

namespace mg::gen {

// ---------------- MG-051 registry ----------------
// MG-621: `integer` parameters take whole numbers only (min, max and default must be whole; plans refuse fractions).
// integer (MG-621): only whole numbers are accepted. optIn (MG-621): a switch added to an existing engine whose default
// keeps the earlier output; parameter samplers (the discovery lab) leave it out so earlier cycles still reproduce.
// truncated (mismatch item 15): a non-integer parameter the engine uses as a whole number, rounding a fraction down for
// compatibility with older plans; MGL validation warns mgl.sem.param_truncated instead of truncating silently.
struct ParamSpec { std::string name; double min; double max; double def; std::string description; bool integer = false; bool optIn = false; bool truncated = false; };
// MG-253: how the random seed affects a strategy. Open (default): different seeds give semantically different
// material. Limited: the seed only chooses among a small fixed set of options by design. Independent: the output is
// a deterministic function of context and parameters. Non-open policies carry a reason; output is never affected.
enum class SeedPolicy { Open, Limited, Independent };
std::string seedPolicyName(SeedPolicy p);  // open | limited | independent
struct StrategyInfo {
    std::string id;           // stable, unique, snake_case
    std::string name;
    int version = 1;
    std::string category;     // melody, rhythm, harmony, bass, texture, drums, math, serial, ...
    std::vector<TrackRole> roles;
    std::string description;
    std::string provenance;   // origin of the method (literature / original), never copied code
    std::vector<ParamSpec> params;
    SeedPolicy seedPolicy = SeedPolicy::Open;  // MG-253 (declared after registration, see declareSeedPolicy)
    std::string seedPolicyReason;              // required when seedPolicy != Open
    // MG-1544: the engine holds pitches on purpose (drone, pedal point, sustained texture), so the pad and bass guard
    // never repairs its line. Declared after registration (declareSustained); metadata only, outputs unchanged.
    bool sustained = false;
};
// MG-673 (R6-013) position-in-form cue: where an engine run plays in the form. The MGL compiler fills it for every
// ENGINE cell; elsewhere it stays empty. Only the narrative-energy (ne_*) and phrase-architecture (phrase_*) engines
// read it; every other engine ignores it, so its output is unchanged.
struct CadenceCue {
    Tick start = 0, end = 0;   // the cadence chord span (score ticks)
    std::string type;          // authentic | half | plagal | deceptive
    int root = 0;              // pitch class of the cadence chord's root
    std::vector<int> targets;  // pitch classes the melody arrival should land on
};
struct FormCue {
    int sectionIndex = -1;  // 0-based index of the section in the form; -1 when unknown
    int sectionCount = 0;
    std::optional<double> tension;  // declared section TENSION (0..1, 0.5 neutral)
    std::vector<CadenceCue> cadences;  // declared cadence points inside the run's span
};
// MG-760 (R6-200) engine mode: Default keeps every output as before; BoundaryAware closes each pitched lead ENGINE
// cell on a closing tone held to the cell end (opt-in until E17 reports). It reads only the FormCue above and the key;
// it never calls the seam metrics or a cadence classifier (governance.r6_boundary_engine_heldout).
enum class EngineMode { Default, BoundaryAware };
std::string engineModeName(EngineMode m);                                // default | boundary-aware
std::optional<EngineMode> engineModeFromName(const std::string& name);  // nullopt for any other value
inline constexpr const char* kEngineModeValues = "default|boundary-aware";
// The boundary step: the last note starting in the cell (greatest start, ties: highest pitch) moves to the nearest pitch
// in [low, high] whose pitch class is a closing tone (targets of the cadence cue ending at cellEnd, else the key tonic;
// ties: the lower pitch; a pitch already used by another note with the same start is skipped) and is held to cellEnd.
// Unplaceable (no notes, no candidate): unchanged. No random numbers; no other note is touched.
void applyBoundaryClose(std::vector<Note>& notes, const FormCue& form, const Context& ctx, Tick cellEnd, int low, int high);

struct StrategyInput {
    FormCue form;  // MG-673: empty unless the MGL compiler runs the engine
    Context ctx;
    TrackRole role = TrackRole::Lead;
    int startBar = 0;
    int bars = 8;
    int low = 55, high = 84;
    std::map<std::string, double> params;  // validated & defaulted by the registry
    double param(const std::string& name) const;
};
using StrategyFn = std::function<Result<std::vector<Note>>(const StrategyInput&, RandomStream&)>;
// MG-621: value check for user-facing entry points (MGL validation, MCP): registry.param_range for a value outside
// [min, max] or not finite, registry.param_integer for a fractional value of an integer parameter. registry.run keeps
// its range check only, so internal samplers (discovery lab, evolution) keep their documented truncation.
Status checkParamValue(const ParamSpec& spec, double value);
// The one op-parameter validator against the catalogue contract, shared by every surface that takes a strategy's
// parameters by name (chart-morph --params and MCP chart.morph, catalog --control --values and MCP generator control).
// Errors: params.unknown (the strategy has no such parameter), params.number (not a finite number), params.range
// (outside min..max), params.integer (a fraction for a whole-number parameter; the message names the two neighbours).
Status checkStrategyParam(const StrategyInfo& info, const std::string& name, double value);
// MG-621 strong-beat chord snap shared by the motif and phrase engines (parameter chord_snap, integer 0..1, default 0).
ParamSpec chordSnapParam();
// Strong beat: beat 1 of the bar, beat 3 in 4/4, beat 4 in 6/x (the onset must fall exactly on the beat).
bool isStrongBeat(const Context& ctx, Tick t);
// Moves each note whose onset is a strong beat and whose pitch is not a tone of the chord sounding there to the
// nearest pitch in [low, high] with a chord pitch class (ties: nearer the previous note, then lower). Timing, velocity,
// motif ids and other notes are unchanged; without a chord, or without a chord tone in the range, the note is kept.
void snapStrongBeatsToChordTones(std::vector<Note>& notes, const Context& ctx, int low, int high, const std::vector<bool>* frozen = nullptr);
// Wraps an engine: runs it unchanged and applies the snap afterwards when chord_snap >= 1 (no extra random draws).
StrategyFn withChordSnap(StrategyFn fn);
// MG-621 (statement snap): with chord_snap on, an engine that states a cell repeatedly places each statement through
// this chooser. place(k) returns the statement transposed by k extra scale steps (k in -3..3). The chooser prefers, in
// order: every note inside [low, high] (when k = 0 is), the most strong-beat chord tones among notes starting before
// end, an interval pattern an earlier statement already used (recorded in `used`), then the smallest |k| (downwards
// first). A whole statement moves together, so its interval pattern survives and repeated cells keep recurring.
std::vector<Note> chooseChordStatement(const std::function<std::vector<Note>(int)>& place, const Context& ctx, int low, int high, Tick end,
                                       std::map<std::vector<int>, int>& used);

class GeneratorRegistry {
public:
    Status add(StrategyInfo info, StrategyFn fn);
    Status setEnabled(const std::string& id, bool enabled);  // MG-2400: clears any recorded disable reason
    // MG-2400: disables with a reason (registry.unknown for an unknown id, registry.bad_reason for an empty or
    // whitespace-only reason). disabledReason is empty for enabled strategies and for ones disabled by setEnabled.
    Status disable(const std::string& id, std::string reason);
    std::string disabledReason(const std::string& id) const;
    // MG-253: registry.unknown for an unknown id, registry.bad_policy for a non-open policy without a reason.
    Status declareSeedPolicy(const std::string& id, SeedPolicy policy, std::string reason);
    // MG-1544: marks an engine that holds pitches on purpose (registry.unknown for an unknown id).
    Status declareSustained(const std::string& id);
    bool enabled(const std::string& id) const;
    bool contains(const std::string& id) const;
    Result<StrategyInfo> info(const std::string& id) const;
    std::vector<StrategyInfo> list(bool includeDisabled = false) const;
    // Validates parameters (unknown/out-of-range rejected), fills defaults, runs with a substream named by id.
    // substreamById=false runs every strategy on the same stream (used by the catalog alias check).
    Result<std::vector<Note>> run(const std::string& id, StrategyInput input, const RandomStream& seedStream, bool substreamById = true) const;
    // Edit never falls back to run(). Keep input order and identity, even on coincident events.
    Result<std::vector<Note>> edit(const std::string& id, const std::vector<Note>& supplied,
                                  StrategyInput input, RandomStream& rng) const;
    std::size_t size() const { return entries_.size(); }
    static const GeneratorRegistry& builtin();  // the documented catalog (MG-059)

private:
    struct Entry { StrategyInfo info; StrategyFn fn; bool enabled = true; std::string disabledReason; };
    std::vector<Entry> entries_;
    const Entry* find(const std::string& id) const;
    Entry* find(const std::string& id);
};
void registerBuiltinStrategies(GeneratorRegistry& r);  // implemented in catalog.cpp

// MG-1539 chord-following mode (contract: specs/1539-mg-1539-generation-engines-musician-create-part-1-of-2-part-5/
// contracts/follow-chords.md). A lead engine is a strategy whose roles include Lead. runFollowingChords runs `id`
// through reg.run with chord_snap = 1 when the strategy declares it, then applies snapStrongBeatsToChordTones over
// the result. Engine defaults are unchanged; errors from info and run are returned as they are.
bool isLeadEngine(const StrategyInfo& s);
Result<std::vector<Note>> runFollowingChords(const GeneratorRegistry& reg, const std::string& id, StrategyInput input,
                                             const RandomStream& seedStream);

// Catalog fixtures (MG-059): standard input per strategy and a stable output fingerprint.
Context catalogFixtureContext();                           // D minor, 128 BPM, 4/4, i-VI-III-VII over 8 bars
StrategyInput catalogFixtureInput(const StrategyInfo& s);  // range chosen from the strategy's first role
std::string catalogFingerprint(const std::vector<Note>& notes);  // SHA-256 of canonical note list
inline constexpr std::uint64_t kCatalogFixtureSeed = 2026;
// MG-1262: runs strategy `id` on `input` with seeds 1 and 2 and compares the catalog fingerprints. true = the seed
// changes the notes, false = both seeds give the same notes, nullopt = a run was refused (sensitivity unknown).
std::optional<bool> measureSeedSensitivity(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& input);
// MG-1557: the same two runs, comparing only the pitch sequence (pitches in (start, pitch) order; timing, length and
// velocity ignored). true = seeds 1 and 2 give different pitch sequences, false = the same, nullopt = a run was refused.
std::optional<bool> measurePitchSensitivity(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& input);
// MG-1543 (contract: specs/1543-mg-1543-generation-engines-musician-create-part-2-of-2/contracts/mg-1543.md). A pitched
// engine has a role other than Drums and Percussion. seedIndependenceNote says whether the seed matters, for display:
// a declared independent policy gives "seed-independent (declared): <reason>"; otherwise the MG-1262 measurement on
// the catalogue fixture: refused -> "seed effect unknown (...)", same notes -> "seed-independent (measured: ...)",
// different notes -> empty for an open policy, "seed-limited (declared): <reason>" for a limited one. MG-1557: different
// notes with the same pitch sequence -> "seed leaves the pitches unchanged (measured: ...)". A limited policy's reason is
// appended to the unknown, same-notes and same-pitches texts.
bool isPitchedEngine(const StrategyInfo& s);
std::string seedIndependenceNote(const GeneratorRegistry& reg, const StrategyInfo& s);

// ---------------- MG-052 fractal ----------------
struct FractalSpec { int depth = 3; int branching = 2; std::size_t maxEvents = 512; double keepProbability = 0.85; };
// Recursively subdivides [start, start+span) into `branching` parts per level; returns leaf segments (start, duration, level).
struct Segment { Tick start; Tick duration; int level; int path; };
Result<std::vector<Segment>> fractalSubdivide(Tick start, Tick span, const FractalSpec& s, RandomStream& rng);
std::vector<bool> cantorRhythm(int levels);  // 3^levels steps, middle thirds removed

// ---------------- MG-053 integer sequences ----------------
namespace seq {
std::vector<std::int64_t> fibonacci(int n);
std::vector<std::int64_t> lucas(int n);
std::vector<std::int64_t> tribonacci(int n);
std::vector<std::int64_t> pell(int n);
std::vector<std::int64_t> padovan(int n);
std::vector<std::int64_t> catalan(int n);
std::vector<std::int64_t> primes(int n);
std::vector<std::int64_t> collatz(std::int64_t start, int maxLen);
std::vector<int> thueMorse(int n);
std::vector<int> rudinShapiro(int n);
std::vector<int> kolakoski(int n);
std::vector<std::int64_t> golomb(int n);
std::vector<std::int64_t> recaman(int n);
std::vector<double> vanDerCorput(int n, int base);
std::vector<int> fibonacciWord(int n);
std::vector<std::int64_t> sternDiatomic(int n);
std::vector<std::int64_t> norgard(int n);  // Per Nørgård infinity series
std::vector<std::int64_t> lookAndSayLengths(int n);
}  // namespace seq
// Normalizing maps from sequences to musical values.
std::vector<int> mapToDegrees(const std::vector<std::int64_t>& v, int span);         // v mod span, then centered
std::vector<Tick> mapToDurations(const std::vector<std::int64_t>& v, const std::vector<Tick>& palette);
std::vector<int> mapToAccents(const std::vector<int>& bits, int low, int high);

// ---------------- MG-054 cellular automata ----------------
std::vector<std::vector<int>> elementaryCA(int rule, int width, int generations, const std::vector<int>& init = {});
std::vector<std::vector<int>> lifeSteps(std::vector<std::vector<int>> grid, int steps);  // toroidal
Result<std::vector<std::vector<int>>> boundedGrid(int width, int height, std::size_t maxCells = 65536);

// ---------------- MG-055 chaotic systems ----------------
struct Vec3 { double x, y, z; };
struct AttractorSpec { std::string system = "lorenz"; double a = 10, b = 28, c = 8.0 / 3.0; double dt = 0.01; int steps = 1000; Vec3 init{1, 1, 1}; };
Result<std::vector<Vec3>> attractor(const AttractorSpec& s);  // lorenz, rossler; RK4; bounded params; NaN/inf refused
Result<std::vector<double>> discreteMap(const std::string& map, double r, double x0, int steps, double y0 = 0.0);  // logistic, tent, henon (x)
std::vector<int> mapToPitches(const std::vector<double>& v, int low, int high, const Context& ctx);  // normalize -> scale pitches

// ---------------- MG-056 L-systems ----------------
struct LSystem { std::string axiom; std::map<char, std::string> rules; };
Result<std::string> expandLSystem(const LSystem& l, int depth, std::size_t maxLength = 100000);
// Turtle interpretation: F/G note, f rest, + up a degree, - down a degree, [ push, ] pop, > double duration, < halve.
Result<std::vector<Note>> interpretLSystem(const std::string& s, Tick start, Tick unit, Tick limit, const Context& ctx, int tonicPitch, std::size_t maxEvents = 4096);

// ---------------- MG-057 probability ----------------
Result<int> weightedIndex(const std::vector<double>& w, RandomStream& rng);  // typed error for impossible weights
double sampleDistribution(const std::string& name, double a, double b, RandomStream& rng);  // uniform, gaussian, exponential, triangular, poisson
int zipf(int n, double s, RandomStream& rng);  // 1..n
std::vector<int> constrainedWalk(int start, int steps, int low, int high, int maxStep, int maxRepeats, RandomStream& rng);
std::vector<double> pinkNoise(int n, int rows, RandomStream& rng);  // Voss-McCartney

// ---------------- MG-058 ambience ----------------
struct AmbienceSpec { int startBar = 0; int bars = 32; int low = 36, high = 96; double maxNotesPerBar = 6.0; double drone = 1.0; double swells = 0.5; double sparkle = 0.3; };
Result<std::vector<Note>> generateAmbience(const AmbienceSpec& s, const Context& ctx, RandomStream& rng);

}  // namespace mg::gen
