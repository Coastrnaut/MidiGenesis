#pragma once
// MG-1070 (Round 8 F16-a): motif identity from actual song notes. A figure is taken from a track and tick range (exact
// pitches, scale degrees in the key sounding at each onset, span = the selected range), then answered (real or diatonic
// transposition), varied rhythmically (displacement, dotted pairing, rational augmentation/diminution, rotation of
// durations; MG-223 transforms on an index figure) or given an alternate ending (landing evaluated as an MG-1054
// finding). Every development returns a relation report measured from the notes; it reaches the song only as an
// MG-1059 scoped proposal. Deterministic, Qt-free, no IO.
// Contract: specs/1070-mg-1070-motif-identity-hook-answer-rhythmic/contracts/motif-develop.md.
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/motif_transforms.h"

namespace mg::gen::motif {

// MG-1071 FR-001: Default resolves per song origin: Unset for an imported song (metadata source = smf-import), Highest
// otherwise (MG-1070 behaviour). Unset refuses with motif.selection_ambiguous when several notes share an onset.
enum class Voice { Default, Unset, Highest, Lowest, Range };

struct SourceSelection {
    StableId track = 0;
    Tick begin = 0, end = 0;          // begin < end
    std::optional<int> low, high;     // optional pitch range
    Voice voice = Voice::Default;     // one note per onset: highest or lowest; Range = highest inside low..high
};

struct NoteFigure {
    Figure figure;                    // degree = note index; onsets relative to begin; span = end - begin
    std::vector<int> pitches;         // exact pitch per note
    std::vector<int> scaleDegrees;    // absolute scale step from pitch 0's octave of the tonic, key at each onset
    std::vector<int> chromaticOffsets;  // semitones above that scale step (0 = in the scale)
    std::vector<KeySignature> keys;   // key sounding at each onset
    std::vector<StableId> noteIds;    // source note ids
    Tick begin = 0;
    StableId track = 0;
    std::string selection;            // what was selected, reported
};

enum class AnswerMode { Real, Diatonic };
struct AnswerSpec {
    Tick targetBegin = 0;
    AnswerMode mode = AnswerMode::Real;
    int semitones = 0;                // real
    int steps = 0;                    // diatonic
    bool allowOctave = false;
    int low = 0, high = 127;          // track range
};

enum class RhythmKind { Displacement, Dotted, Augment, Diminish, Rotate };
struct RhythmRelation {
    RhythmKind kind = RhythmKind::Displacement;
    Tick offset = 0;                  // displacement
    int p = 1, q = 1;                 // augment p/q (p >= q), diminish p/q (p <= q)
    int k = 1;                        // rotate
};

struct EndingSpec {
    int beats = 2;                    // final N beats rewritten
    std::optional<int> landing;       // degree 1..7; empty = open
    bool hard = true;                 // with a degree: hard finding
};

struct RelationPair {
    Tick sourceOnset = 0, sourceDuration = 0;
    int sourcePitch = 0;
    Tick resultOnset = 0, resultDuration = 0;
    int resultPitch = 0;
    int interval = 0;                 // result - source pitch
    Tick timeOffset = 0;              // result - source onset
    bool holds = false;
    std::string note;                 // "" | chromatic_source
};

struct RelationReport {
    std::string relation;             // e.g. "real +5", "diatonic +3", "displacement 720", "ending land 1"
    std::vector<RelationPair> pairs;
    bool holds = false;               // every pair holds
    int octaveShift = 0;              // whole octaves applied (answer with allowOctave)
    std::optional<analysis::Finding> landing;
    std::vector<std::string> warnings;  // MG-2279: notes the move took out of the key
};

// MG-2279: one note before and after a transposing move. leftKeyWarning names the different pitches that were in the key
// where they sounded and are outside the key where they sound now; empty when there is none, the song declares no key or
// its scale is unknown.
struct MovedNote {
    Tick before = 0;
    int pitchBefore = 0;
    Tick after = 0;
    int pitchAfter = 0;
};
std::string leftKeyWarning(const Composition& c, const std::vector<MovedNote>& moved);

// motif.invalid: unknown track, begin >= end, no note selected. motif.selection_ambiguous (MG-1071): Unset voice and
// several notes at one onset; the message lists "highest: <low>-<high> (<n> notes); lowest: <low>-<high> (<n> notes)".
Result<NoteFigure> figureFromNotes(const Composition& c, const SourceSelection& s);
// motif.range: a note leaves [low, high] (names the first; with allowOctave the whole answer moves by whole octaves
// towards the range, refused only when it still does not fit).
Result<std::pair<std::vector<Note>, RelationReport>> answer(const Composition& c, const NoteFigure& f, const AnswerSpec& a);
// Notes at the figure's own position. motif.invalid (fewer than two notes, below 30 ticks, no equal pair, bad
// parameter), motif.overrun (past the span), motif.locked (a locked note would change).
Result<std::pair<std::vector<Note>, RelationReport>> varyRhythm(const NoteFigure& f, const RhythmRelation& r);
// Notes of the final `beats` beats only (the rewritten ones), at their song position. motif.invalid when no note starts
// in the final beats or the key is not heptatonic.
Result<std::pair<std::vector<Note>, RelationReport>> alternateEnding(const Composition& c, const NoteFigure& f, const EndingSpec& e);
// code motif.landing: requested "degree d" (hard met/violated) or "open" (advisory, never violated); actual "degree x"
// (or "chromatic"); location in the MG-1054 format.
analysis::Finding landingFinding(const Composition& c, StableId track, const Note& last, const EndingSpec& e);
// The song with `notes` (new ids) on `track` in place of the unprotected notes of `track` starting in the scope, as an
// MG-1059 proposal (makeScopedProposal). regen.bad_region, regen.no_track, regen.locked, regen.outside_scope, ...
Result<edit::ScopedProposal> placeDevelopment(const Composition& base, std::string baseToken, StableId track,
                                              std::vector<Note> notes, edit::RegenScope scope,
                                              std::vector<StableId> extraProtected = {});
// MG-1071 FR-004: a hard landing degree whose pitch class is not in the locked chord (or a chord under a chords-kind
// region lock) sounding at `landingTick` -> motif.conflict naming the chord, its start and the landing tick. Soft or
// unlocked: ok. alternateEnding calls it before computing any note.
Status checkLandingConflict(const Composition& c, StableId track, Tick landingTick, int landingDegree, bool hard);

// MG-1071 FR-005: a blind audition pair of the same source: the plain repetition and the variation, each a one-track
// song (program 0, channel 0, the source velocities) of equal length starting at tick 0; order drawn from `seed`.
struct AuditionPair {
    Composition a, b;
    std::string order;                // repetition_first | variation_first
    std::uint64_t seed = 0;
    Tick lengthTicks = 0;
};
Result<AuditionPair> makeAuditionPair(const Composition& base, const NoteFigure& f, const std::vector<Note>& variation,
                                      std::uint64_t seed);

// One line per pair: "<so> <sd> <sp> -> <ro> <rd> <rp> interval <i> offset <t> holds|fails[ chromatic_source]".
std::string relationReportText(const RelationReport& r);

// MG-4151: the answer of bars of one part placed at a later bar, as a scoped proposal with its relation report, shared by
// `studio motif answer` and the Develop idea panel. Bars are 0-based, endBar not included; the answer bars are
// [atBar, atBar + endBar - startBar). Refusals (nothing is made): motif.invalid (unknown part, bad bars, answer bars
// overlapping the source bars), motif.empty (no note of the part starts in the source bars), motif.locked (a locked part,
// or a locked note, a notes region lock covering the part or a locked section sounding in the answer bars), and those of
// answer() (motif.range ...) and placeDevelopment(). Messages show bars 1-based.
struct AnswerRequest {
    StableId track = 0;
    int startBar = 0, endBar = 1, atBar = 1;
    AnswerMode mode = AnswerMode::Real;
    int semitones = 0;                // real
    int steps = 0;                    // diatonic
    bool allowOctave = false;
};
struct AnswerProposal {
    edit::ScopedProposal proposal;
    RelationReport report;
    std::string reportText;           // relationReportText(report)
    int notes = 0;                    // answer notes placed
};
Result<AnswerProposal> answerProposal(const Composition& c, std::string baseToken, const AnswerRequest& r);

}  // namespace mg::gen::motif
