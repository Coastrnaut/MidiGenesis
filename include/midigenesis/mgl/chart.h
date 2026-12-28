#pragma once
// MG Chart (.mgchart), MG-3570..3574: the line-based song text that Claude wrote for the 400 industrial metal and funk
// songs of the command-line album pipeline. This header holds the reader's document (MG-3570), the expansion to notes
// with the pipeline builders' exact timing (MG-3571) and the exact SMF writer (MG-3572). It sits beside MGL and does
// not change MGL's reading of MGL text. Qt-free, part of mg_core; no file, network, provider or AI access, and the
// compiler never reads a reference MIDI file.
//
// Reference behaviour: the pipeline builders (industrial song-tools build_song.py of 2026-12-13 02:34 and funk
// tools/build_song.py with DECISIONS items 12 and 14), ported line by line. specs/3570-*/research.md R1-R5.
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::chart {

enum class Dialect { Industrial, Funk };
std::optional<Dialect> dialectFromName(std::string_view name);  // "industrial" | "funk"
const char* dialectName(Dialect d);

// ---------------- dialect tables (the builders' lanes.py and kit.py) ----------------
struct LaneInfo {
    std::string code;       // "KICK", "GTL", ...
    std::string trackName;  // "01 Kick", ...
    int loose = 0;          // timing looseness in ticks
    int spread = 3;         // loudness spread
    int channel = 0;        // 9 for drum lanes, else the builder's rotation
};
struct DialectInfo {
    Dialect dialect = Dialect::Industrial;
    std::vector<LaneInfo> lanes;                          // in track order
    std::vector<std::string> drumLanes;
    std::vector<std::string> guitars;
    std::vector<std::pair<std::string, int>> drums;       // drum names and pitches, in the builder's dict order
    std::map<char, int> drumLoud;                         // grid letters of drum rows
    std::map<char, int> noteLoud;                         // grid letters of notes lanes
    std::vector<std::pair<std::string, std::string>> oldCodes;  // PART codes of the older industrial form
    // The builder's credit text meta: creditLead, the model that wrote the chart, ", " and the date (industrial: creditDate;
    // funk: the build date). The model is never built in (MG-172): it comes from the caller (ExpandOptions::model).
    std::string creditLead = "Composed by Claude";
    std::string creditDate;                               // industrial: the fixed date; funk: empty (the build date)
    bool funk() const { return dialect == Dialect::Funk; }
    const LaneInfo* lane(std::string_view code) const;
    int laneIndex(std::string_view code) const;           // -1 when unknown
    std::optional<int> drum(std::string_view name) const;
    std::string kindOf(std::string_view part) const;      // drums | guitar | notes | anvil; "" when not a lane
    std::vector<std::string> covers(std::string_view part) const;
    std::string drumLaneOfPitch(int pitch) const;         // DRUM_OF; "" when the pitch is no drum
    std::string drumLaneOfName(std::string_view name) const;
};
const DialectInfo& dialectInfo(Dialect d);
// The credit as the builder wrote it: "<lead>, model <model>, <date>" ("<lead>, <date>" when no model is named).
std::string creditText(const DialectInfo& info, const std::string& model, const std::string& buildDate);
// The model named in a delivered file's credit line ("" when there is none); the run's own record of its writer.
std::string creditModel(const std::string& bytes);
// The YYYY-MM-DD written right after the credit's model ("" when there is none).
std::string creditDateOf(const std::string& bytes);

// ---------------- the reader's document (MG-3570) ----------------
struct Span {
    int line = 0;    // from 1; 0 = song level
    int col = 0;     // byte column from 1 in the decoded line
    int endCol = 0;  // exclusive
};

// MG-3593 (chart_check, design v2 F1): every diagnostic carries a stable code, a severity and the phase that found it.
enum class Severity { Error, Warning, Note };
enum class Phase { Read, Expand, Check };
const char* severityName(Severity s);  // "error" | "warning" | "note"
const char* phaseName(Phase p);        // "read" | "expand" | "check"

struct Diagnostic {
    Span span;
    std::string message;  // the builder's wording
    std::string excerpt;  // the stripped line, first 90 characters ("" at song level)
    bool songLevel = false;  // appended without a line ("no END OF SONG line ...", build remarks)
    std::string code;        // MG-3593: chart.<area>.<name>, from classifyDiagnostic
    Severity severity = Severity::Error;
    Phase phase = Phase::Read;
    std::string text() const;  // the builder's problem line: "line N: message   [excerpt]" or the message itself
};

// MG-3593: the one table from the builder's fixed wordings to a stable code and severity (src/mgl/chart_codes.cpp).
// Sets d.code and d.severity from d.message and d.phase; an unknown wording gets chart.read.other (error) or
// chart.expand.other (warning), never nothing.
void classifyDiagnostic(Diagnostic& d);

struct WrittenEvent {
    std::string id;  // "<pattern>#<n>", n from 1 in the pattern's final event order
    int bar = 0;
    double step = 0;    // sixteenths inside the bar, after unit
    double length = 0;  // sixteenths, after unit
    std::vector<int> pitches;
    int vel = 100;
    std::string voice = "main";  // main | mute | open | large | small | far
    std::string marks;
    int line = 0;
};

struct Control {
    int bar = 0;
    double step = 0;
    std::string kind;  // BEND DIP SWELL CC
    std::vector<double> values;
    int line = 0;
};

struct Metre {
    int num = 4;
    int den = 4;
    bool operator==(const Metre&) const = default;
};
int stepsIn(const Metre& m);

struct Pattern {
    std::string name, part, kind;
    Metre metre;
    double unit = 1.0;
    int vel = 0;
    double length = 0.8;
    std::optional<double> swing;  // funk
    double late = 0.0;            // funk
    std::vector<WrittenEvent> events;
    std::vector<Control> controls;
    int bar = 0;
    int bars = 1;
    std::optional<int> pump;
    int line = 0;
    Span span;
    std::string copiedFrom;
    int size() const { return stepsIn(metre); }
};

struct Use {  // one pattern occurrence in a section
    std::string id;  // "s<section>.l<statement>.p<position>"
    int a = 0, b = 0, st = 0;
    double en = 999.0;
    std::string pattern;
    bool over = false, loop = false, once = false;
    int up = 0, vel = 0;
    double fade0 = 100, fade1 = 100;
    int start = 0;
    std::set<int> skip;
    int line = 0;
};

struct Derive {
    std::string to, from;
    std::map<std::string, double> options;  // up steps min max vel later len top
    bool has(const char* k) const { return options.count(k) != 0; }
    double get(const char* k, double dflt) const {
        auto it = options.find(k);
        return it == options.end() ? dflt : it->second;
    }
};

struct Mute {
    int a = 0, b = 0, st = 0;
    double en = 999.0;
    std::vector<std::string> who;
    int line = 0;  // MG-4575
};

struct TempoChange {
    int a = 0, b = 0;
    std::vector<double> values;
};

struct DerivedUse {
    int a = 0, b = 0;
    Derive derive;
};

// MG-3599 (design v2 F4): a chord a version-2 chart declares on a CHORDS line of a section, for whole bars. It makes no
// note and changes no timing; it becomes the song's chord list (Composition::chords, not estimated).
struct DeclaredChord {
    int a = 0, b = 0;                // first and last bar inside the section, from 0
    std::string symbol;              // as written
    int root = 0;                    // pitch class
    int bass = -1;                   // slash bass pitch class, -1 = none
    std::vector<int> pitchClasses;   // the chord's notes, root first
    int line = 0;
    bool tone(int pitch) const;      // pitch class in the chord or the slash bass
};

// A TAKE is a literal, post-expansion performance of one lane in a section.
struct TakeNote {
    int start, duration, pitch, velocity;
    bool operator==(const TakeNote&) const = default;
};
struct LaneTake {
    int line = 0;
    std::vector<TakeNote> notes;
    bool preserveEdges = false;
    std::vector<int> wireOrder{};  // optional lane-wide pitch order for simultaneous MIDI messages
    bool empty = false;  // MG-3673: `TAKE LANE preserve [order ...] empty` (CHART 3+): no notes, edge notes kept
};
struct Section {
    std::string name;
    int bars = 1;
    std::vector<Metre> metres;
    std::vector<TempoChange> tempo;
    std::optional<double> swing;  // funk
    std::vector<Use> uses;
    std::vector<Mute> mutes;
    std::vector<DerivedUse> derived;
    int line = 0;
    int statements = 0;  // statement counter (occurrence IDs)
    std::vector<DeclaredChord> chords;  // MG-3599: version 2 only; CHORDS lines take no statement number
    std::map<std::string, LaneTake> takes;
};

struct Layer {
    int line = 0;
    Derive derive;
    std::optional<std::vector<std::string>> sections;  // none = every section
};

// MG-3714: a CHART 3 `LANE <code> channel=<1..16> [program=<0..127>]` header line. Sets the lane's MIDI channel and,
// with a program, writes one program change at tick 0 of the lane's track. Charts without LANE lines are unchanged.
struct LaneMidi {
    int channel = 0;             // 0..15
    std::optional<int> program;  // 0..127
    std::string name;            // MG-3729: name="TEXT", the lane's exported track name; empty = the dialect's
    int line = 0;
};

// MG-3714: a CHART 3 `MAP ...` header line: one tempo (0x51), time signature (0x58) or key signature (0x59) event at an
// absolute tick, written as given. Any MAP line (also `MAP exact`) makes the MAP events the song's whole tempo, metre and
// key map: the header TEMPO, section metres and KEY write no such events then.
struct MapEvent {
    int tick = 0;
    int kind = 0;
    std::vector<std::uint8_t> data;
    int line = 0;
};

// MG-4253: a drum row longer than one bar that stopped inside a bar and was read as if rests ('.') followed to the end of
// that bar. Steps are the pattern's own (its unit). The same facts are in the row's chart.count.bar_steps warning.
struct FilledRow {
    int line = 0;
    int steps = 0;        // steps found
    double barSteps = 0;  // steps of one bar
    int bars = 0;         // bars after filling
    bool oneOver = false; // exactly one step more than whole bars: perhaps a miscount
    std::string pattern;  // the pattern that has the row
};

struct ChartDocument {
    Dialect dialect = Dialect::Industrial;
    int version = 1;  // MG-3599: 2 when a `CHART 2` line comes before the first PAT or SECTION; MG-3620: 3 for `CHART 3`
    std::vector<std::string> lines;  // decoded lines (str.splitlines)
    std::string title = "Untitled";
    double tempo = 120.0;
    Metre metre;
    std::int64_t seed = 1;
    double swing = 50.0;                   // funk header swing
    bool hitsLouder = false;               // MG-4221: a `HITS louder` line: of drum hits that meet at one place the louder stays
    std::optional<std::vector<int>> scale;  // sorted pitch classes
    std::optional<KeySignature> declaredKey;  // first KEY pitch plus a matching built-in scale, if recognized
    std::vector<std::pair<std::string, std::string>> alias;  // PART name -> lane, insertion order
    std::map<std::string, std::string> aliasKind;
    std::vector<Layer> layers;
    std::map<std::string, LaneMidi> laneMidi;  // MG-3714: LANE lines by lane code
    // MG-3747: the program of each SOUND line that names one, by lane code or "KIT" (the last line wins), with its line.
    // Read always; written into the MIDI only with ExpandOptions::soundPrograms.
    std::map<std::string, std::pair<int, int>> soundPrograms;  // target -> {program 0..127, line}
    int ppq = 480;              // MG-3714: PPQ line (CHART 3); other than 480 only TAKE content
    int ppqLine = 0;
    bool exactMap = false;      // MG-3714: any MAP line
    std::vector<MapEvent> map;  // MG-3714: MAP events in time order
    std::vector<Pattern> patterns;  // definition order, unique names
    std::vector<Section> sections;
    std::vector<Diagnostic> problems;  // the builder's problem lines, in its order
    std::vector<FilledRow> filledRows;  // MG-4253, in line order; empty with ReadOptions::wholeDrumRows
    bool newDrumRule = false;  // MG-4253: a drum row was accepted that ReadOptions::wholeDrumRows refuses
    bool finished = false;             // END OF SONG seen
    std::string fatal;  // non-empty: the builder itself would have stopped here (an exception it does not catch)
    const Pattern* pattern(std::string_view name) const;
    std::optional<std::string> aliasOf(std::string_view name) const;
};

struct ReadOptions {
    // MG-4253: read as before that feature: a drum row longer than one bar must have whole bars, else it is an error
    // (chart.count.bar_steps). For joining replies, where such a row may be lost text, and for proving older records again.
    bool wholeDrumRows = false;
    // MG-4221: read the header line `HITS louder`. False reads it as before that feature, an unknown line (an error), for
    // proving older records again.
    bool hitsLine = true;
};

// Reads MG Chart text (any bytes; invalid UTF-8 replaced as Python's errors="replace"). Never fails: problems are in
// ChartDocument::problems with the builder's wording.
ChartDocument readChart(std::string_view text, Dialect dialect, const ReadOptions& options = {});
// MG-4253: "chart.count.bar_steps: line N: TEXT" for each drum row that was filled with rests, in line order. For every place
// that writes or shows a song of the chart and doesn't list all its findings; empty when no row was filled.
std::vector<std::string> filledRowWarnings(const ChartDocument& doc);
// The column span of the statement on line `line` (from 1): the code part of the line, comment cut and stripped.
// Every statement keeps its line, so this gives occurrences, sections, controls, layers and events their spans.
Span statementSpan(const ChartDocument& doc, int line);

// ---------------- expansion (MG-3571) ----------------
// Versioned timing rules: "mgchart-timing/1" is the builders' behaviour of 2026-12-13 (swing on sixteenth-grid
// patterns only, triplet units and compound metres left straight, CPython random.Random(seed) for looseness and
// loudness spread, bend gestures resolved after all notes). A later change of the rules gets a new version string.
inline constexpr const char* kTimingRules = "mgchart-timing/1";
// MG-3620 step 2: CHART 3 songs (swing read in both dialects, ramps cut at the pattern end).
inline constexpr const char* kTimingRulesV3 = "mgchart-timing/2";

// MG-3595 (design v2 F8): where one built note came from. Kept beside the score, never in it: the score, its motif
// labels and the SMF bytes are the same with or without traces. Key forms:
//   written note  "<event>@<placement>/r<repeat>[.v<voice>]/p<part>"
//   derived note  "<parent key without /p>><derivation>.c<child>/p<part>", derivation "s<section>.d<line>" or "L<layer>"
struct NoteTrace {
    std::string key;         // unique within one song (collisions are counted by the reader, never hidden)
    std::string event;       // "<pattern>#<n>" of the written event (the root of a derived chain)
    std::string placement;   // "s<section>.l<statement>.p<position>" of that root event
    int repeat = 0;          // pattern pass inside the placement, from 0
    int part = 0;            // index among the notes one placed event makes, from 0
    std::string derivation;  // "" for written notes
    std::string parent;      // the parent's placed key ("" for written notes)
    int child = -1;          // ordinal among the parent's children in the section (-1 for written notes)
};

// MG-4221: where a built note is written, before the lane's random shift and loudness spread.
struct HitPlace {
    int tick = -1;       // after swing and late=, rounded down, at least 0 (a TAKE note: its start); -1 when unknown
    int loud = 0;        // the written loudness, after vel= and fade=
    int line = 0;        // the chart line of its row or N line, or of the TAKE
    double written = 0;  // the tick of its written step, before swing and late=
};

struct BuiltNote {  // one sounding note after looseness: what the builder's Part.note stored
    int start = 0;
    int length = 0;   // ticks (before the same-pitch overlap trim of the writer)
    int pitch = 0;
    int vel = 0;
    std::string eventId;  // the written event it came from ("" for derived and layered notes)
    std::string useId;    // the occurrence ("" for derived)
    NoteTrace trace;      // MG-3595
    bool literal = false;
    HitPlace hit{};       // MG-4221
};
// MG-4221: drum hits of one lane and pitch that meet at one place, where a louder one is not in the MIDI.
struct LouderHitLost {
    std::string lane;
    int pitch = 0;
    std::vector<HitPlace> lost;  // the hits louder than the one that stays, in placing order
    HitPlace stays;              // the loudest that sounds
    bool take = false;           // it is a TAKE note
};
struct BuiltEvent {  // a controller or bend message of a lane, in the builder's order
    int tick = 0;
    std::vector<std::uint8_t> bytes;
    // Edit provenance only. A combined bend or ornament has no unique placement.
    std::string placement{};
    int repeat = -1;
    bool operator==(const BuiltEvent&) const = default;
};
struct BuiltLane {
    LaneInfo info;
    std::vector<BuiltNote> notes;
    std::vector<BuiltEvent> events;
    std::vector<int> wireOrder{};
    std::optional<int> program{};  // MG-3714: a LANE line's program (program change at tick 0)
    std::string programSource{};   // MG-3747: "" none, "lane" (LANE line), "sound" (own SOUND line), "kit" (SOUND KIT)
};
struct BuiltMeta {
    int tick = 0;
    int kind = 0;  // 0x51 tempo, 0x58 metre, 0x59 signature, 1 mode text, 6 marker
    std::vector<std::uint8_t> data;
};
// MG-4575: what the expansion saw and chartWarnings (chart_places.h) puts into words. Never in doc.problems, so neither the chart
// check nor a stored record nor --strict-warnings reads it.
struct BendFall {  // a bend whose lane falls back to 0 while a note under it rings on
    std::string lane, pattern;
    int line = 0;          // the BEND line
    double tick = 0;       // the end of the ramp, in the song
    int controlBar = 0;    // the bar of the BEND inside its pattern, from 0
    double from = 0;       // the end of the ramp in sixteenths from the pattern's start
    double rings = 0;      // where the note ends, or the lane's next note begins, counted the same way
    double value = 0;      // half steps held at the ramp's end
    int pitch = 0;
};
struct MuteTook {  // one mute line in one playing of its section, and the lanes it silences without naming them
    int section = 0;  // index of the section
    int line = 0;
    double tick = 0;  // the written step of the first such note
    std::vector<std::string> who;                     // the words of the line
    std::vector<std::pair<std::string, int>> lanes;   // lane and its notes (each of a chord), in track order
};
struct SectionRow {
    std::string name;
    int bars = 0;
    int events = 0;
    std::vector<std::string> lanes;
};
struct BuiltSong {
    std::string title, credit;
    std::vector<BuiltMeta> meta;
    std::vector<BuiltLane> lanes;
    int now = 0;  // end of the last section in ticks
    std::vector<SectionRow> table;
    bool written = false;  // false: nothing to write (no notes at all), as the builder's NOTHING WRITTEN
    std::string timingRules = kTimingRules;  // the rules that built it (FR-010)
    int ppq = 480;  // MG-3714: the SMF division (the chart's PPQ line)
    std::vector<LouderHitLost> takeWins;  // MG-4221: with `HITS louder`, louder hits that gave way to a TAKE note
    // MG-4575: the ticks at which each pattern begins to play (every pass of every use), and the finds above
    std::map<std::string, std::vector<double>> plays;
    std::vector<BendFall> bendFalls;
    std::vector<MuteTook> muteTook;
};

struct ExpandOptions {
    std::string credit;  // empty: the dialect's credit (creditText with model and buildDate)
    std::string model;   // the model that wrote the chart, from the run's records (MG-3571 FR-013; no built-in id, MG-172)
    std::string buildDate = "2026-12-13";  // funk credit date (the builder wrote the day of the build)
    bool legacyKeylessSmf = false;  // reproduce archived Python deliveries that lacked KEY events
    // MG-3671: expand on the written grid (no swing, no pattern late=, no lane looseness) to pair intended unisons. Never
    // used for delivered bytes; off by default, so every existing output is unchanged.
    bool writtenGrid = false;
    // MG-3747: write each lane's SOUND program (LANE program first, then the lane's own SOUND line, then SOUND KIT for the
    // dialect's drum lanes) as the tick-0 program change, and drop the CHART 3 "SOUND writes nothing" warning of each
    // line applied (MG-4283: the warning of a line not used says that another line gives the program). Off by default: only
    // the chart exports (midi-export, chart.export_midi) switch it on.
    bool soundPrograms = false;
    bool wholeDrumRows = false;  // MG-4253: ReadOptions::wholeDrumRows, for compileChart's reading
    bool hitsLine = true;        // MG-4221: ReadOptions::hitsLine, for compileChart's reading
};

// Expands a read document with the builder's exact rules. Song-level remarks of the build (unused patterns, bars
// without notes, overlapping lanes, metre mismatch) are appended to doc.problems, in the builder's order.
// Errors: chart.expand.unknown_drum_pitch (a pitch in a KIT pattern that is no drum: the builder would crash).
Result<BuiltSong> expandChart(ChartDocument& doc, const ExpandOptions& options = {});

// The builder's Standard MIDI file bytes (kit.Song.save): format 1, PPQ 480, conductor track then one track per lane.
std::vector<int> wirePitchOrder(const BuiltLane& lane);
// MG-4576: the notes of a lane that the writer puts into the MIDI, by pitch and then time.
std::vector<const BuiltNote*> soundingNotes(const BuiltLane& lane);
std::vector<std::uint8_t> writeSmf(const BuiltSong& song);
// MG-4221: every place where a softer drum hit is in the MIDI and a louder one of the same drum is not, by lane and time. The
// writer starts each hit at its shifted time and cuts it at the next of its pitch, so of two hits at one place the later stays.
std::vector<LouderHitLost> louderHitsLost(const BuiltSong& song, Dialect dialect);

// MG-3571: the same song as the one editable score (mg::Composition): one track per lane (empty lanes kept), notes
// after the writer's same-pitch trim, controllers and bends, sections from the markers, tempo and metre map. Notes
// carry the chart event ID in motifId ("chart:<event id>@<use id>").
// MG-3595: with `traces`, also fills one NoteTrace per emitted note, keyed by the note's id; the score is unchanged.
Composition toComposition(const BuiltSong& song, const ChartDocument& doc, std::map<StableId, NoteTrace>* traces = nullptr);

// Reads, expands and writes in one call (no reference MIDI is read).
struct CompileOutput {
    ChartDocument doc;
    BuiltSong song;
    std::vector<std::uint8_t> smf;
};
Result<CompileOutput> compileChart(std::string_view text, Dialect dialect, const ExpandOptions& options = {});

}  // namespace mg::chart
