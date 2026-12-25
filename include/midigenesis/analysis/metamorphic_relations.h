#pragma once
// MG-707 (R6-136) metamorphic relation library. Contract: docs/lab/engineering/rounds/round6/contracts/
// metamorphic-relations.md and specs/707-mg-707-metamorphic-relation-library/contracts/metamorphic-relations-api.md.
// One catalogue of the seven metamorphic relations Round 6 uses (transpose, tempo_scale, time_shift, track_reorder,
// channel_remap, enharmonic_respell, section_reorder): each a named, deterministic transform with an inverse, a
// footprint (the score parts it may change) and an expectation kind per component class. A declared-change check
// reports every change outside the footprint and every declared map that does not hold. Basis: Chen et al. 2018,
// doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875.
// Part of mg_core: pure functions, no Qt, no network, no file I/O.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/mgl/ast.h"

namespace mg::analysis::mr {

enum class ExpectationKind { Invariant, Equivariant, KnownChange, Undeclared };

enum class ComponentClass {
    PitchAbsolute, PitchRelative, Key, Spelling, OnsetTicks, MetrePosition, BarRelative, DurationTicks, Seconds,
    Tempo, PerTrack, Channel, SectionLocal, SongRecurrence, Drums
};
inline constexpr std::size_t kComponentClassCount = 15;

// Footprint unit: one comparable part of the score of record.
enum class ScoreComponent {
    PitchedNotePitch, DrumNotePitch, NoteTiming, NoteAttributes, Controls, TrackMeta, TrackChannel, TrackOrder,
    ChordPitch, ChordSymbol, ChordTiming, Key, KeyTiming, TempoMap, MeterMap, Sections, SongMeta
};
inline constexpr std::size_t kScoreComponentCount = 17;

enum class Form { Composition, Mgl, Both };

struct Expectation {
    ComponentClass componentClass = ComponentClass::PitchAbsolute;
    ExpectationKind kind = ExpectationKind::Undeclared;
    std::string map;  // equivariant: the map ("+k", "x 1/s", "permuted by p"); known-change: the direction
};

// One expectation set. time_shift has two (variant "bars" and "ticks"); every other relation one (variant "").
struct ExpectationSet {
    std::string variant;
    std::vector<Expectation> expectations;     // one per ComponentClass, in enum order
    std::vector<ScoreComponent> footprint;     // score parts this variant may change (empty: identity on the score)
};

struct RelationInfo {
    std::string name;            // stable catalogue name
    Form form = Form::Composition;
    std::string parameterRange;  // human-readable parameter range
    bool hasInverse = true;
    std::string inverse;         // how the inverse is formed
    std::vector<ExpectationSet> sets;
};

const std::vector<RelationInfo>& catalogue();  // the seven relations, catalogue order
const RelationInfo* findRelation(std::string_view name);
std::string kindName(ExpectationKind k);       // invariant | equivariant | known-change | undeclared
std::string className(ComponentClass c);       // pitch_absolute, ...
std::string componentName(ScoreComponent c);   // pitched_note_pitch, ...

enum class CaseOutcome { Applied, Identity, Inapplicable };
std::string outcomeName(CaseOutcome o);  // applied | identity | inapplicable

template <class T>
struct CaseResult {
    CaseOutcome outcome = CaseOutcome::Applied;
    std::string reason;     // reason code when inapplicable (transpose.out_of_range, ...), else empty
    T value{};              // transformed value; the unchanged input when inapplicable
    std::size_t changed = 0;  // number of items changed (notes, tempos, tracks, names, ...)
    std::size_t unchanged = 0;  // respelling: names left as they are (no valid twin); else 0
};

enum class ShiftUnit { Bars, Ticks };
enum class RespellMode { BlackKeys, Full };

// Parameters of one relation application, as checkDeclared needs them.
struct RelationParams {
    int semitones = 0;               // transpose
    Rational factor{1, 1};           // tempo_scale
    ShiftUnit unit = ShiftUnit::Bars;  // time_shift
    int amount = 0;                  // time_shift: bars or ticks
    std::vector<int> permutation;    // track_reorder, channel_remap (16 entries), section_reorder
    RespellMode mode = RespellMode::Full;  // enharmonic_respell
};

// ---- Transforms. Invalid parameters fail with "mr.bad_parameter" (the message names the rule). ----
Result<CaseResult<Composition>> transpose(const Composition& c, int semitones);  // 1 <= |k| <= 11
// factor in {1/2, 3/4, 3/2, 2} or the inverses {2/3, 4/3}: new tempo = round(micros / factor).
Result<CaseResult<Composition>> scaleTempo(const Composition& c, Rational factor);
Result<CaseResult<Composition>> shiftTime(const Composition& c, ShiftUnit unit, int amount);
Result<CaseResult<Composition>> reorderTracks(const Composition& c, const std::vector<int>& perm);  // out[i] = in[perm[i]]
Result<CaseResult<Composition>> remapChannels(const Composition& c, const std::vector<int>& perm16);  // perm16[9] == 9
CaseResult<Composition> respellComposition(const Composition& c);  // identity (the score stores MIDI numbers)
Result<CaseResult<mgl::Document>> respellDocument(const mgl::Document& d, RespellMode mode);  // involution
Result<CaseResult<mgl::Document>> reorderSections(const mgl::Document& d, const std::vector<int>& perm);  // perm[0] == 0

std::vector<int> invertPermutation(const std::vector<int>& perm);
// MG-1453: the plan's sections in the order `perm` (out.sections[i] = d.sections[perm[i]]), tempo and metre statements
// moving with their sections, with no first-section rule. `perm` must be a permutation of the section indices.
mgl::Document permuteDocumentSections(const mgl::Document& d, const std::vector<int>& perm);
// Enharmonic twin of one pitch name ("C#4" -> "Db4", Full: "C4" -> "B#3"); empty when it has none.
std::string respellPitchName(std::string_view name, RespellMode mode);
// Enharmonic twin of an absolute chord symbol (root and slash bass); empty when it has none or does not parse back
// to the same root, quality and bass.
std::string respellChordSymbol(std::string_view symbol, RespellMode mode);

// ---- Declared-change check: empty = the transform changed exactly what the relation declares. ----
struct Violation {
    std::string component;  // componentName(...) or an MGL area ("sections", "pitch_names", ...)
    std::string message;
};
// Which score components differ (tracks aligned by stable id when ids are unique and equal as sets, else by index).
std::vector<ScoreComponent> changedComponents(const Composition& before, const Composition& after);
std::vector<Violation> checkDeclared(std::string_view relation, const RelationParams& p, const Composition& before,
                                     const Composition& after);
std::vector<Violation> checkDeclaredDocument(std::string_view relation, const RelationParams& p,
                                             const mgl::Document& before, const mgl::Document& after);

// SMF bytes of the score as the product exports it (current export version).
std::vector<std::uint8_t> smfBytes(const Composition& c);

}  // namespace mg::analysis::mr
