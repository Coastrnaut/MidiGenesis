#pragma once
// Music Genesis Language (MGL) AST, version 1 (MG-147). Contract: specs/147-mg-147-mgl-design-contract/
// contracts/mgl-ast-v1.md.
//
// The AST is a composition *plan* (intent and structure). It deliberately stores no note or controller
// events: mg::Composition remains the only score of record and the compile target (MG-157). Time values
// are exact mg::Rational quantities converted to mg::Tick with an explicit meter/PPQ (MG-151).
// Part of mg_core: no Qt, no network, no filesystem access.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/time.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

inline constexpr int kMglVersion = 1;
inline constexpr std::size_t kMaxIdentifierLength = 64;
inline constexpr std::size_t kMaxTitleBytes = 256;
inline constexpr std::size_t kMaxChordLength = 32;
inline constexpr std::int64_t kMaxDurationTerm = 65536;  // numerator/denominator/tuplet terms

// ---------------- value notations (contract §2) ----------------

// Note value as a fraction of a whole note, with optional dots and tuplet ratio.
// value = num/den * (2 - 2^-dots) * tupletNormal/tupletActual.
struct Duration {
    std::int64_t num = 1;
    std::int64_t den = 4;
    int dots = 0;            // 0..2
    int tupletActual = 0;    // 0 = no tuplet; e.g. 3 for a triplet
    int tupletNormal = 0;    // e.g. 2 for a triplet
    Rational value() const;
    std::string toString() const;  // canonical: reduced fraction, explicit "tA:N"
    // Accepts "N/D", dots, and tuplet suffix "t", "tA" or "tA:N"; fraction is reduced.
    static Result<Duration> parse(std::string_view text);
    bool operator==(const Duration&) const = default;
};

// 1-based bar (0 = pickup bar when the document declares a pickup) and 1-based rational beat.
struct BeatPosition {
    int bar = 1;
    Rational beat{1, 1};
    bool operator==(const BeatPosition& o) const { return bar == o.bar && beat == o.beat; }
};

bool isIdentifier(std::string_view s);    // [A-Za-z_][A-Za-z0-9_]*, 1..64
bool isEnumWord(std::string_view s);      // lowercase identifier
bool isPitchName(std::string_view s);     // [A-G](#|##|b|bb)?(-1|[0-9])
bool isPitchClassName(std::string_view s);  // [A-G](#|b)?
bool isChordSymbol(std::string_view s);   // root + suffix + optional /bass, <= 32 chars
// MG-152: [b|#](I..VII|i..vii) + suffix chars [A-Za-z0-9+] + optional /numeral, <= 32 chars (syntax only;
// the theory library decides whether the suffix is a known quality).
bool isRomanNumeral(std::string_view s);
bool isValidUtf8(std::string_view s);     // strict: no overlongs, surrogates or code points > U+10FFFF
Result<Rational> parseBeat(std::string_view s);  // "N" or "N/D", positive
std::string beatToString(const Rational& r);     // "1", "5/2"

// ---------------- plan nodes ----------------

struct KeySpec {
    std::string tonic;  // pitch class name, e.g. "D", "F#", "Bb"
    std::string mode;   // lowercase scale name, e.g. "minor", "dorian"
    SourceLocation loc;
};

struct TempoStmt {
    double bpm = 120.0;
    std::optional<BeatPosition> at;
    SourceLocation loc;
};

struct MeterStmt {
    int numerator = 4;
    int denominator = 4;
    std::optional<int> bar;  // 1-based bar where the meter starts; unset = from the start
    SourceLocation loc;
};

// MG-1404: a level of its own for the bars from..to of a section, counted from 1 inside it.
struct BarLevel {
    int from = 1;
    int to = 1;
    std::optional<double> intensity;  // 0..1, 0.5 changes nothing
    std::optional<int> polyphony;     // 1..16 notes that sound together in a track
};

struct SectionStmt {
    std::string name;
    int bars = 0;
    std::optional<std::string> type;
    std::optional<double> energy;
    std::optional<double> tension;
    std::optional<std::string> harmony;
    std::optional<double> energyTo;  // MG-154: linear ramp from `energy` to this value over the section
    std::optional<int> velocity;     // MG-1519: 1..127, the mean velocity of the first bar
    std::optional<int> velocityTo;   // MG-1519: the mean velocity of the last bar; needs `velocity`
    std::vector<BarLevel> levels;    // MG-1404: a bar at most once
    std::optional<std::string> ending;  // MG-3759: "hit" | "fade"; only on the last section
    std::optional<Rational> endingBeat;  // MG-3759: HIT AT BEAT b (1-based beat of the last bar); unset = 1
    std::optional<int> endingBars;       // MG-3759: FADE n BARS; unset = 2
    SourceLocation loc;
};

// One harmony bar (one or more chord symbols sharing the bar) or a repeat group of bars.
struct HarmonyBar {
    std::vector<std::string> chords;  // non-empty for a plain bar
    std::vector<HarmonyBar> group;    // non-empty for a group
    int repeat = 1;                   // group only
    SourceLocation loc;
    bool isGroup() const { return !group.empty(); }
};

// MG-152 harmony intent. Bar numbers are harmony-relative (1-based over the expanded progression).
struct CadenceGoal {
    std::string type;        // authentic | half | plagal | deceptive
    std::optional<int> bar;  // unset = last bar of the harmony
};

struct Modulation {
    std::string tonic;  // pitch class name
    std::string mode;   // lowercase scale name
    int bar = 1;
};

struct LockRange {
    int from = 1;
    int to = 1;
};

struct HarmonyStmt {
    std::string name = "main";
    std::vector<HarmonyBar> bars;       // chord symbols or roman numerals (MG-152)
    std::optional<std::string> voicing;  // close | open | drop2 | drop3 | spread (MG-152)
    std::vector<CadenceGoal> cadences;   // MG-152
    std::vector<Modulation> modulations; // MG-152
    std::vector<LockRange> locks;        // MG-152
    SourceLocation loc;
};

inline constexpr const char* kRest = "r";

// MG-153 motif transform. Required arguments per op: transpose: semitones; invert: axis; augment/diminish: factor;
// fragment: from, to (1-based, inclusive); retrograde: none; diatonic: steps (MG-1409). Argument presence is a semantic rule (mgl.motif.argument).
struct MotifTransform {
    std::string op;  // transpose | invert | retrograde | augment | diminish | fragment | diatonic
    std::optional<int> semitones;
    std::optional<std::string> axis;  // pitch name
    std::optional<Rational> factor;   // positive rational
    std::optional<int> from;
    std::optional<int> to;
    std::optional<int> steps;  // MG-1409: scale steps of the plan's key
    bool operator==(const MotifTransform&) const = default;
};

// MG-153 interval motif: start pitch, then signed semitone steps from the previous sounding pitch (nullopt = rest).
struct IntervalMotif {
    std::string start;
    std::vector<std::optional<int>> steps;  // >= 1
};

struct ThemeStmt {
    std::string name;
    std::optional<std::string> from;
    std::vector<std::string> motif;    // pitch names or "r"
    std::vector<Duration> rhythm;
    std::optional<std::string> development;
    std::optional<IntervalMotif> intervals;   // MG-153
    std::vector<MotifTransform> transforms;   // MG-153, applied in order
    std::optional<MeterStmt> meter;           // MG-1400: the meter the theme is written in (bar unused); unset = as placed
    std::optional<Duration> pickup;           // MG-1478: the length of the upbeat the theme starts with; unset = no upbeat
    SourceLocation loc;
};

// MG-153 phrase item: exactly one of `ref` (theme or phrase, optionally transformed) or `rest`.
struct PhraseItem {
    std::optional<std::string> ref;
    std::optional<Duration> rest;
    std::vector<MotifTransform> transforms;
};

struct PhraseStmt {
    std::string name;
    std::vector<PhraseItem> items;  // >= 1
    SourceLocation loc;
};

enum class FollowKind { Harmony, Track };
// MG-620: how a theme track realizes FOLLOW HARMONY (absent = Snap). Engines ignore it.
enum class FollowMode { Snap, Transpose, Relative };  // MG-2592: Relative

struct FollowSpec {
    FollowKind kind = FollowKind::Harmony;
    std::string target;
    std::optional<FollowMode> mode;  // MG-620: `FOLLOW HARMONY <name> SNAP|TRANSPOSE` (MG-2592: |RELATIVE); only with kind Harmony
};

// MG-1465: a MIDI controller over one section, on a straight line from `from` to `to`; without `to` one event at its start.
struct ControllerCurve {
    int controller = 0;  // 0..119
    int from = 0;        // 0..127
    std::optional<int> to;
};

// MG-3812: a note that the melody of a section keeps.
struct AnchorStmt {
    std::string pitch;             // inside the range of the track
    BeatPosition at;               // bar 1 = the first bar of the section
    Duration length;
    std::optional<int> velocity;   // 1..127; 96 without it
};

// MG-154 section-specific strategy of a track (applies only to `section`).
struct SectionOverride {
    std::string section;
    std::optional<std::string> engine;
    std::optional<double> density;      // 0..1
    std::map<std::string, double> params;  // merged over the track's params
    std::optional<double> variation;    // 0..1
    bool mute = false;
    std::optional<std::string> theme;   // MG-617: THEME or PHRASE played in this section (replaces the track's material)
    std::vector<MotifTransform> themeTransforms;  // MG-2370: phrase-item transforms of that THEME in this section; only with theme
    std::vector<ControllerCurve> controllers;  // MG-1465: each controller at most once
    std::vector<AnchorStmt> anchors;    // MG-3812: 1..64 notes that a melody made around them keeps (replaces the track's material)
};

struct TrackStmt {
    std::string name;
    std::optional<std::string> instrument;  // MG-154: instrument catalog name
    std::optional<double> density;          // MG-154: arrangement density 0..1 (not an engine parameter)
    std::vector<SectionOverride> overrides; // MG-154
    std::optional<std::string> engine;
    std::optional<std::string> role;
    std::optional<FollowSpec> follow;
    std::optional<std::string> registerLow;
    std::optional<std::string> registerHigh;
    std::optional<std::string> theme;
    std::optional<double> variation;
    std::map<std::string, double> params;
    std::vector<std::string> sections;
    std::optional<int> channel;  // 1..16 (human numbering)
    std::optional<int> program;  // 0..127
    std::vector<int> drumMap;    // MG-1404: the notes the kit has, 0..127; empty = nothing is promised
    std::optional<int> maxLeap;  // MG-1404: the largest step of the top line in semitones, 1..127
    std::optional<std::string> keyChange;  // MG-3760: "follow" | "keep"; unset = follow (authored cells move with a modulation)
    SourceLocation loc;
};

// MG-155 exact note directive. Arguments per op (others must be absent, mgl.patch.argument):
// clear: target? (notes|controls|all, default all); note: pitch, at, length, velocity?, articulation?;
// velocity: velocity; articulation: articulation; cc: controller, value, at; bend: value, at.
struct PatchOp {
    std::string op;  // clear | note | velocity | articulation | cc | bend | pressure (MG-1393; with pitch: that key only)
    std::optional<std::string> target;
    std::optional<std::string> pitch;
    std::optional<BeatPosition> at;
    std::optional<Duration> length;
    std::optional<int> velocity;
    std::optional<std::string> articulation;
    std::optional<int> controller;
    std::optional<int> value;
    SourceLocation loc;
};

struct PatchStmt {
    std::string track;  // composition track name
    int from = 1;       // MGL bars, inclusive
    int to = 1;
    std::vector<PatchOp> ops;  // >= 1
    SourceLocation loc;
};

// MG-1424: TUNING NAME cents...: the cents of each degree of the scale in use (or of each semitone) above the tonic.
struct TuningStmt {
    std::string name;  // lower case
    std::vector<double> cents;
};

struct Document {
    int version = kMglVersion;
    std::optional<std::string> title;
    std::optional<std::string> genre;  // MG-1396: id of a genre profile (gen::genreProfiles), lower case
    std::optional<std::string> style;  // MG-1959: a free style word (1-32 of a-z, 0-9, _), lower case; recorded only
    bool repeatChannels = false;       // MG-3546: CHANNELS REPEAT, melodic tracks may share channels (for a DAW)
    bool arrangeEnergy = false;        // MG-3756: ARRANGE ENERGY, section ENERGY also shapes density, roles and register
    bool privateText = false;          // MG-4340: from a song with private parts; written as a comment line, not in JSON, ignored by sameAst
    std::optional<int> ppq;
    std::optional<Duration> pickup;
    std::optional<KeySpec> key;
    std::optional<std::string> scale;  // MG-1404: the notes the engines use; chord numerals and key changes keep to the key
    std::optional<TuningStmt> tuning;  // MG-1424: only the exported MIDI follows it
    std::vector<TempoStmt> tempos;
    std::optional<double> cueSeconds;  // MG-2339: CUE n SECONDS, 0 < n <= 3600, at most 3 decimals; the last section ends on it
    SourceLocation cueLoc;             // text: the CUE statement (not serialized)
    std::vector<MeterStmt> meters;
    std::vector<SectionStmt> sections;
    std::vector<HarmonyStmt> harmonies;
    std::vector<ThemeStmt> themes;
    std::vector<PhraseStmt> phrases;  // MG-153
    std::vector<TrackStmt> tracks;
    std::vector<PatchStmt> patches;   // MG-155
    SourceLocation loc;       // document start (text: the MGL header)
    SourceLocation titleLoc;  // text: the COMPOSITION statement (not serialized)
    // MG-881: text input only, filled by the parser; never serialized, ignored by sameAst. `spans` maps the JSON pointer of
    // a plan part to the token that holds its value (or the keyword that opens it); `nameSpans` maps the pointer of a map
    // entry (e.g. /tracks/0/params/span) to its key token.
    std::map<std::string, SourceLocation> spans;
    std::map<std::string, SourceLocation> nameSpans;
};

// MG-881: the span of the longest recorded prefix of `pointer` (whole segments), else `fallback`.
SourceLocation tokenSpan(const Document& d, std::string_view pointer, SourceLocation fallback);
// MG-881: the key token of a map entry, else tokenSpan(d, pointer, fallback).
SourceLocation nameSpan(const Document& d, std::string_view pointer, SourceLocation fallback);
// MG-881: moves each diagnostic with a JSON pointer to the token span of that pointer (text input); leaves diagnostics whose
// location is already a recorded token, and every diagnostic of a document without spans, unchanged. Idempotent.
void locateAtTokens(const Document& d, std::vector<Diagnostic>& diagnostics);

// ---------------- JSON form ----------------

struct LoadLimits {
    std::size_t maxBytes = 1u << 20;  // 1 MiB
    int maxDepth = 32;
    std::size_t maxElements = 100000;
    std::size_t maxDiagnostics = 100;
};

struct LoadResult {
    std::optional<Document> document;  // set only when no error diagnostics
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return document.has_value(); }
};

// MG-4674: the one first reading of a plan in JSON, with the limits above, before any upgrade. A byte order mark is skipped.
struct PlanJson {
    std::optional<Json> json;  // set only when the text was read
    std::vector<Diagnostic> diagnostics;
};
PlanJson readPlanJson(std::string_view text, const LoadLimits& limits = {});
LoadResult loadJson(std::string_view text, const LoadLimits& limits = {});
LoadResult fromJson(const Json& j, const LoadLimits& limits = {});
Json toJson(const Document& d);
std::string dumpCanonical(const Document& d);  // toJson(d).dump(2) + "\n"
// Canonical equality (ignores source locations).
bool sameAst(const Document& a, const Document& b);

}  // namespace mg::mgl
