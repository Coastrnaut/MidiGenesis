#pragma once
// MGL compiler (MG-157). Contract: specs/157-mg-157-mgl-compiler/contracts/compiler.md and mgl-ast-v1.md §9.6.
// Compiles a validated plan into the score of record (mg::Composition) with the existing stages (semantic validation,
// timeline, arrangement skeleton, harmony, motifs, patches) and the registered generators; the source map holds only
// stable ids, plan paths and text locations, never a second copy of the score. Same canonical plan + seed => identical
// composition and canonical MIDI. A base composition can be given to recompile without breaking its locks.
// Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/patch.h"
#include "midigenesis/midi/smf_doc.h"

namespace mg::gen { class GeneratorRegistry; }

namespace mg::mgl {

inline constexpr const char* kCompilerId = "mgl-compile-1";

struct CompileLimits {
    std::size_t maxNotes = 1'000'000;
};

// MG-1271: how a cell's random streams are keyed. Name: "mgl/<track>/<section>" (today's keys; every output
// byte-identical). Position: the track's declaration index and the index of the first section entry with that name, so
// renaming a track or a section leaves its realised notes unchanged.
enum class CellSeedKeys { Name, Position };
const char* cellSeedKeysName(CellSeedKeys k);  // name | position

struct CompileOptions {
    std::uint64_t seed = 1;
    const gen::GeneratorRegistry* registry = nullptr;  // null = gen::GeneratorRegistry::builtin()
    const Composition* base = nullptr;  // optional: recompile over this composition, preserving its locks (never modified)
    CompileLimits limits;
    // MG-636: when an engine fails in one section, write that section with the role's fallback engine (announced as the
    // warning mgl.compile.engine_fallback) instead of failing the compile; false restores mgl.compile.engine_failed.
    bool engineFallback = true;
    // MG-1976: classify each refusing cell recorded in FamilyCounts::fallbacks (FamilyFallback::cause). Off by default:
    // the default compile runs no extra engine runs and its output is unchanged either way (the runs only read copies).
    bool classifyRefusals = false;
    // MG-760 (R6-200): BoundaryAware closes each pitched lead ENGINE cell on a closing tone held to the cell end;
    // Default (and no option) leaves every output byte-identical to the output before MG-760.
    gen::EngineMode engineMode = gen::EngineMode::Default;
    // MG-897 (E44): the engine family ENGINE cells are realised with (contract
    // docs/lab/engineering/rounds/round6/contracts/engine-families.md). Declared (and no option) leaves every output
    // byte-identical to the output before MG-897; THEME and PHRASE cells are never changed.
    gen::EngineFamily engineFamily = gen::EngineFamily::Declared;
    // MG-1071: announce (warning mgl.compile.development_fold) each THEME statement whose DEVELOPMENT folded pitches by
    // octaves into 0..127. Off (and no option) leaves the diagnostics byte-identical; notes are never changed.
    bool developmentFoldDiagnostics = false;
    // MG-1271: Name (and no option) leaves every output byte-identical.
    CellSeedKeys cellSeedKeys = CellSeedKeys::Name;
    // MG-1539 chord-following mode: ENGINE cells whose engine is a lead engine (roles include Lead) run with
    // chord_snap = 1 when the engine declares it, then the MG-621 strong-beat snap to the cell's chords (as
    // gen::runFollowingChords). A section written by a fallback engine is left as written. Off (and no option) leaves
    // every output byte-identical.
    bool followChords = false;
    // MG-2072 drum feel: 1..100 moves the hits of drum and percussion tracks a little and changes their loudness, for each
    // drum and place in the bar (gen::applyDrumFeel, drawn from the seed). 0 leaves every output byte-identical.
    int drumFeelPercent = 0;
    // MG-1474 song-level theme stream: the engine run of every ENGINE cell of a lead-role track draws from one stream per
    // track ("mgl/<track>/song_theme"; Position keys "mgl/t<index>/song_theme") instead of the per-section key, so the
    // sections restate one basic idea; the compile reports the lead's phrase structure (CompileResult::phraseStructure).
    // The variation, tension and tension-shape substreams keep their per-section keys. Off (and no option) leaves every
    // output byte-identical.
    bool songTheme = false;
    // MG-1544 pad and bass guard on the ENGINE cells of Pad and Bass tracks (THEME, PHRASE, PATCH and locked notes are the
    // writer's own and are never changed). Unset: the setting stored with `base`; off without one, and then every output is
    // byte-identical. On is stored with the song (gen::kPadBassGuardMetadata); CompileResult::padBassRepairs names every repair.
    std::optional<bool> guardPadBass;
    std::vector<TrackRole> oneNoteRiff;
    // MG-3487 sound rules: 2 = an arpeggio step without a chord plays the third of the key's scale; 1 = the notes of the
    // builds before (always the major third). A song in which rule 2 could change a note stores kSoundRulesMetadata = "2".
    // MG-3833: 3 = rules 2, and TENSION leaves the loudness alone in a section with an ENERGY (never the default); a song in
    // which that changed a note stores kSoundRulesMetadata = "3".
    int soundRules = 2;
};
inline constexpr const char* kSoundRulesMetadata = "mgl.sound_rules";

// MG-1474: the phrase labels of one lead section (two-bar phrases from the section start; `-` for an empty phrase).
struct PhraseStructureEntry {
    std::string track, section;
    std::size_t sectionIndex = 0;
    std::vector<std::string> labels;
};

// Chore C19 (E44 census): one ENGINE cell whose realising engine failed in its section (the MG-636 fallback wrote it).
struct FamilyFallback {
    std::string track, section;
    std::string requested;      // the engine that refused (the family's pick, or the declared engine when kept)
    std::string used;           // the fallback engine that wrote the section; empty = left silent
    std::string code;           // the refusing engine's diagnostic code
    bool familyPick = false;    // the refusing engine was the family's own engine (a substitute, or any Declared cell)
    std::string stage;          // MG-2605: "validation" or "engine" (gen::refusalStage of code); the announcement keeps its own code
    // MG-4274: the text of the refusing engine's error, and the section's first and last bar in the plan (from 1).
    std::string reason;
    int fromBar = 0, toBar = 0;
    // MG-1976 (only with CompileOptions::classifyRefusals; empty otherwise): why the engine refused, from two extra runs
    // of the refusing engine on copies of the cell's input. "section_length": it plays the cell at
    // gen::kLimitProbeMaxBars bars (a candidate; the lint keeps it only when the section is below the measured minimum);
    // "chords": it plays the cell's bars over the song situation's I-V-vi-IV loop in the cell's key; "other": neither.
    std::string cause;
    int neededBars = 0;         // the bars of the passing longer run (0 = unknown)
    bool chordsFit = false;     // the chords run played (kept so a rejected section_length candidate can be re-classified)
};

// MG-897: how the engine family touched the plan's cells (unmuted cells; reported, never hidden). A cell of a locked base track is not in
// `fallback` and `fallbacks`: its notes stay, whatever the engine could do (MG-4274).
struct FamilyCounts {
    std::size_t engineCells = 0;     // ENGINE cells
    std::size_t substituted = 0;     // realised with the family's engine
    std::size_t keptDeclared = 0;    // stayed declared (pick equals the declared engine, short chain, no candidate)
    std::size_t fallback = 0;        // the realising engine failed in the section and the MG-636 fallback wrote it
    std::size_t authoredCells = 0;   // THEME and PHRASE cells (identical across families)
    std::size_t ownEngine = 0;       // chore C19: realised by the family's own engine (Declared: the plan's), no fallback
    std::vector<FamilyFallback> fallbacks;  // chore C19: one row per fallback cell, in compile order
};

enum class SourceKind { Track, Section, Chord, Notes };
std::string sourceKindName(SourceKind k);  // track | section | chord | notes

struct SourceMapEntry {
    SourceKind kind = SourceKind::Notes;
    std::string scorePath;  // "/tracks/i", "/sections/j", "/chords/k" (notes: the track path)
    std::string astPath;    // "/tracks/i", "/sections/j", "/harmonies/h", "/patches/p"; empty for retained base material
    SourceLocation location;
    std::string origin;   // engine id, "theme:<name>", "harmony:<name>", "patch", "base_lock", "plan"
    std::string section;  // section name (notes of a cell), else empty
    std::vector<StableId> noteIds;  // ascending (kind Notes only)
};

struct SourceMap {
    std::vector<SourceMapEntry> entries;
    const SourceMapEntry* forNote(StableId id) const;
};

// MG-1982: one time a theme or phrase is played, with what was done to it. `operation` is "as written", the DEVELOPMENT of
// the theme ("inversion", "sequential, step 2", ...), and what else holds: where the theme was derived from, that it was
// fitted to the harmony, or that the section ended before it did.
struct MotifOccurrence {
    std::string motif, track, section;
    int bar = 1;        // in the score, from 1
    int statement = 1;  // in this section, from 1
    std::string operation;
    std::size_t notes = 0;
};

// MG-2639 (extends MG-673, part 1): the evidence of one realised CADENCE point. Where it falls (section, phrase, score
// bar, the local key of the compiled song there), what makes it (type, approach and arrival chords as written and
// spelled) and who realises it: per pitched ENGINE track that plays it, the MG-673 outcome and the note that decided it
// (cadenceDecidingNote). realised follows the MG-673 warning rule (some track has a note and none misses).
struct CadenceChordEvidence {
    std::string text;    // as written (roman numeral or chord symbol)
    std::string symbol;  // as spelled by the harmony realiser
    int root = 0;        // pitch class
};
struct CadenceTrackEvidence {
    std::string track;
    std::size_t trackIndex = 0;  // arrangement track order
    std::string outcome;         // "met" | "missed" | "no_note"
    bool hasNote = false;
    int pitch = 0;
    Tick tick = 0;               // note start
    int bar = 1;                 // score bar of the note start, from 1
    Tick length = 0;             // at the check
};
struct CadenceEvidence {
    std::string type, harmony, section;
    int phrase = 1;  // passes of this harmony's cadence in the section, from 1
    int bar = 1;     // score bar of the arrival chord, from 1
    Tick startTick = 0, endTick = 0;
    std::string key;  // "G major": the key in force at the bar
    std::optional<KeySpec> planKey;  // MG-4137: the key in force as the plan names it; empty when the plan has no key
    std::optional<CadenceChordEvidence> approach;
    CadenceChordEvidence arrival;
    std::vector<int> targets;
    std::vector<CadenceTrackEvidence> tracks;
    bool realised = false;
};
// [{type, harmony, section, phrase, bar, start_tick, end_tick, key, approach: {text, symbol, root} | null, arrival,
//   targets, realised, tracks: [{track, outcome, note: {pitch, tick, bar, length} | null}]}]
Json cadenceEvidenceJson(const std::vector<CadenceEvidence>& evidence);

struct CompileResult {
    std::optional<Composition> composition;  // set iff no error diagnostics
    std::vector<Diagnostic> diagnostics;     // errors, warnings and notes of every stage
    SourceMap sourceMap;
    PatchReport patchReport;
    FamilyCounts familyCounts;  // MG-897
    std::vector<MotifOccurrence> motifOccurrences;  // MG-1982: in compile order; none for a locked base track
    std::vector<PhraseStructureEntry> phraseStructure;  // MG-1474: only with CompileOptions::songTheme; track then section order
    std::vector<gen::PadBassRepair> padBassRepairs;     // MG-1544: only with the guard; track then section order
    std::vector<CadenceEvidence> cadenceEvidence;       // MG-2639: per realised cadence point, in time order
    bool ok() const { return composition.has_value(); }
};

CompileResult compile(const Document& doc, const CompileOptions& options = {});
// MG-4274: every part and section of the compiled song that another engine wrote, or that is silent, in compile order. Every caller that
// answers with this song passes it on (gen::addEngineSwaps, gen::engineSwapText).
std::vector<gen::EngineSwap> engineSwaps(const CompileResult& compiled);
// MG-4818: the note of a compile over a song in a tuning, from a plan without TUNING: "the plan has no TUNING, so the song keeps its
// tuning edo19". Empty when nothing was kept. Every route that compiles over a song shows it.
inline constexpr const char* kTuningKeptCode = "mgl.compile.tuning_kept";
std::string tuningKeptText(const std::vector<Diagnostic>& found);

// MG-4262: the warnings of a compile that depend on the notes (a CADENCE that is not realised, a VOICING without effect, notes between the
// degrees of a TUNING), worked out from the song alone. An edit that writes some bars again changes these and no other warning. The list has
// one entry for each such statement of the plan, in the same order for every song of the plan; empty when the plan does not compile.
struct NoteWarning {
    std::string code;
    std::string about;    // how each wording of this warning begins (empty: the code alone tells it apart)
    std::string message;  // as compile words it; empty when there is nothing to warn of
};
std::vector<NoteWarning> noteWarnings(const Document& plan, const Composition& song);

// MG-1960 (contract specs/1960-mg-1960-mgl-plan-and-diagnostics-system-create-part-1-of-part-3/contracts/chord-tone-fit.md):
// the advisory note of a song whose harmony.chord_tone_ratio is strictly above the upper edge of its GENRE profile's
// calibrated band (MG-635; pop 0.97). No new threshold: nothing when the profile is unknown, has no such band, or the
// edge is 1.00 or more. The note carries path /genre and no location; compile adds it after a successful compile.
inline constexpr const char* kChordToneFitCode = "mgl.compile.chord_tone_fit";
std::optional<Diagnostic> chordToneFitAlarm(const std::string& genre, double chordToneRatio);

// MG-3436: where a plan cell (one track in one section) lies in the compiled MIDI file: the track's name and its bars
// counted from 1 at the start of the file (a pickup bar is bar 1 there). smf.scope.unknown_cell when the plan has no
// such track or section; otherwise the error of the plan's timeline.
Result<midi::doc::BarScope> planCellBars(const Document& doc, const std::string& track, const std::string& section);

struct RequestProjection {
    gen::ComposeRequest request;
    std::vector<Diagnostic> diagnostics;  // notes mgl.compile.request_lossy (and any validation errors)
};

// Nearest existing song request for the plan; every intent the request cannot carry is reported. Never generates.
RequestProjection toComposeRequest(const Document& doc, std::uint64_t seed = 1);

}  // namespace mg::mgl
