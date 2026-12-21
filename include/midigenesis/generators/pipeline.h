#pragma once
// MG-254 declarative generator pipelines (Qt-free, deterministic, bounded). A pipeline document
// (schema "midigenesis.pipeline", version 1) lists stages in order; each stage produces one named layer from catalog
// strategies (generate) or from earlier layers only (transform, follow, rhythm_pitch, merge). The whole document is
// validated before anything runs: references, operation and transform names, finite in-range arguments, strategy
// availability and roles, and static layer types (pitched vs percussion). Every random draw comes from a stream
// derived from the seed and the stage id ("pipeline:<id>"), so an unrelated stage never changes other layers.
// Results carry per-stage provenance and fingerprints; applyPipeline writes outputs into a composition
// transactionally and honours track and note locks. Pipelines are data only (no code is loaded). Fingerprints
// are structural identities, never quality judgements.
//
// Design lineage (register): functional decomposition of generation systems (S044), hybrid/chained algorithmic
// composition paradigms (S043, S051); motif transforms are textbook technique (see MG-223). Original implementation.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"

namespace mg::gen {

inline constexpr const char* kPipelineSchema = "midigenesis.pipeline";
inline constexpr int kPipelineVersion = 1;
inline constexpr std::size_t kPipelineMaxStages = 32;
inline constexpr std::size_t kPipelineMaxOutputs = 16;
inline constexpr std::size_t kPipelineMaxNotes = 4096;      // per layer, checked after every operation
inline constexpr std::size_t kPipelineMaxTransforms = 8;    // per transform stage
inline constexpr std::size_t kPipelineMaxMergeInputs = 8;
inline constexpr int kPipelineMaxBars = 64;
inline constexpr int kPipelineMaxStartBar = 1023;
inline constexpr int kPipelineMaxRepetitions = 16;           // sequence transform

enum class LayerType { Pitched, Percussion };
std::string layerTypeName(LayerType t);  // "pitched" | "percussion"

// Transform names and arguments (all numeric unless noted; integers where stated):
//   transpose{semitones -48..48 int}             transpose_degrees{steps -21..21 int} (key scale)
//   invert{axis 0..127 int}                      retrograde{}
//   augment{factor 2..4 int}                     diminish{factor 2..4 int}
//   sequence{interval -24..24 int, repetitions 1..16 int}  copies shifted by k region spans and k*interval semitones
//   snap_chord{}  nearest chord tone (chord at onset, else tonic triad of the key), ties downward
//   quantize{grid 10..1920 int}                  groove{template: text, amount 0..1}
//   velocity{scale 0..4 (default 1), offset -127..127 int (default 0)}
//   humanize{amount 0..1}                        articulation{value: text normal|staccato|legato|accent|tenuto|marcato}
//   double_octave{octaves -3..3 int, != 0}       clamp_range{low 0..127 int, high 0..127 int, high - low >= 11}
// Pitch-changing transforms (transpose, transpose_degrees, invert, sequence, snap_chord, double_octave,
// clamp_range) require pitched layers; the others accept both types.
struct PipelineTransform {
    std::string name;
    std::map<std::string, double> args;
    std::string text;  // groove template or articulation name
};

// op: generate | transform | follow | rhythm_pitch | merge.
// inputs: transform/follow = {source}; rhythm_pitch = {rhythm, pitch}; merge = 1..8 layers.
struct PipelineStage {
    std::string id;                 // [a-z0-9_]{1,32}, unique; names the produced layer
    std::string op;
    std::vector<std::string> inputs;
    std::string strategy;           // generate
    std::optional<TrackRole> role;  // generate (default: the strategy's first role), follow (default bass)
    std::optional<int> low, high;   // generate (default: catalog fixture range of the role), follow (default 28..55)
    std::map<std::string, double> params;  // generate: validated against the strategy's parameter specs
    std::vector<PipelineTransform> transforms;  // transform
    int every = 1;                  // follow: grid step in beats, 1..8
};

struct PipelineOutput {
    std::string layer;
    TrackRole role = TrackRole::Lead;
    StableId track = 0;  // 0 = first track with the role (or a new track)
};

struct Pipeline {
    std::uint64_t seed = 1;
    int startBar = 0;  // 0..1023
    int bars = 8;      // 1..64
    std::vector<PipelineStage> stages;
    std::vector<PipelineOutput> outputs;
    // MG-1544 pad and bass guard ("guardPadBass": bool, "oneNoteRiff": [role, ...] in the document): applyPipeline runs it
    // on the notes a Pad or Bass output writes. Unset: the setting stored with the song; a value is stored with it.
    std::optional<bool> guardPadBass;
    std::vector<TrackRole> oneNoteRiff;
};

struct PipelineLayer {
    std::string id;
    LayerType type = LayerType::Pitched;
    TrackRole role = TrackRole::Lead;
    std::vector<Note> notes;  // ids 0, unlocked, sorted by (start, pitch, duration, velocity)
};

struct StageRecord {
    std::string stage, op, strategy;
    int strategyVersion = 0;
    std::map<std::string, double> params;  // generate: resolved (defaults included)
    std::string stream;                    // "pipeline:<id>/<strategy>" for generate, "pipeline:<id>" otherwise
    std::vector<std::string> inputs;
    std::size_t notesIn = 0, notesOut = 0, skipped = 0;
    std::string fingerprint;               // catalogFingerprint(layer notes)
    std::string note;                      // transform chain / fallbacks, human-readable
};

struct PipelineResult {
    std::vector<PipelineLayer> layers;  // stage order
    std::vector<StageRecord> records;   // stage order
    std::string fingerprint;            // sha256Hex(concat of "<stage>:<fingerprint>;" in stage order)
    const PipelineLayer* layer(const std::string& id) const;
};

// MG-2543: one layer note that applyPipeline did not write because its onset is outside the applied region.
struct DroppedAddition {
    Tick start = 0;
    int pitch = 0;
    bool after = true;  // at or after the region end; false = before the region start
};
struct ApplyOutputReport {
    std::string layer;
    StableId track = 0;
    bool created = false;
    std::size_t removed = 0, added = 0, dropped = 0, clipped = 0;
    // MG-2543 (reporting only): every dropped note in layer note order (size == dropped), the layer's note count and
    // the end of its last-ending note, the end of the last-ending written note after clipping (0 = nothing written)
    // and the region [regionStart, regionEnd). added + dropped == layerNotes; writtenEnd <= regionEnd.
    std::vector<DroppedAddition> droppedNotes;
    std::size_t layerNotes = 0;
    Tick layerEnd = 0, writtenEnd = 0, regionStart = 0, regionEnd = 0;
};
struct ApplyReport {
    std::vector<ApplyOutputReport> outputs;
    std::vector<PadBassRepair> padBassRepairs;  // MG-1544: only with the guard
};

// Errors (all "pipeline.*", messages name the stage): bad_json, bad_schema, bad_version, empty, too_many_stages,
// too_many_outputs, bad_region, bad_id, duplicate_layer, unknown_layer, unknown_op, unknown_transform,
// too_many_transforms, bad_param, unknown_strategy, disabled_strategy, role_mismatch, type_mismatch,
// pitch_out_of_range, time_out_of_range, too_many_notes, stage_failed, locked_track, unknown_track,
// duplicate_target.
Result<Pipeline> parsePipeline(const Json& doc);
Result<Pipeline> parsePipelineText(std::string_view text);
Status validatePipeline(const Pipeline& p, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Result<PipelineResult> runPipeline(const Pipeline& p, const Context& ctx, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
// Transactional: on any error the composition is unchanged. Locked tracks are refused; locked notes and every
// event with an onset outside [startBar, startBar + bars) stay byte-identical; layer notes outside the region are
// dropped and durations clipped at the region end; chords, sections, tempo and other tracks are never touched.
Result<ApplyReport> applyPipeline(Composition& c, const Pipeline& p, const PipelineResult& r);

// Building blocks (used by runPipeline and the tests).
Result<std::vector<Note>> applyPipelineTransform(const std::vector<Note>& notes, LayerType type, const PipelineTransform& t,
                                                 const Context& ctx, int startBar, int bars, RandomStream& rng);
struct FollowResult { std::vector<Note> notes; std::size_t skipped = 0; bool tonicFallback = false; };
// One grid point every `every` beats from the region start; per grid cell the first source onset is selected; the
// note lasts until the next selected onset (or the region end) at the highest chord tone (chord at the onset, else
// the tonic triad) in [low, high] strictly below the highest source pitch at that onset; velocity of that source note.
Result<FollowResult> followLayer(const std::vector<Note>& source, const Context& ctx, int startBar, int bars, int low, int high, int every);
// Note i takes the timing and velocity of rhythm note i and the pitch of pitch note (i mod |pitch|), canonical order.
Result<std::vector<Note>> combineRhythmPitch(const std::vector<Note>& rhythm, const std::vector<Note>& pitch);

// Time, key, chords and beat counting (kBeatsMetadata) of a song: the context for every note made for an existing song.
// MG-1663: with the key that counts in `bar` (from 0), the first bar that is written.
Context contextFromComposition(const Composition& c, int bar = 0);
Json pipelineResultJson(const PipelineResult& r);
// MG-2543: readable lines for one output of an apply report (specs/2543-mg-2543-extends-mg-498-before-after-note-diff/
// contracts/pipeline-apply-report.md): a lengths line, one "dropped-addition" line per dropped note (at most
// kApplyReportMaxDroppedLines, then a remainder line) and a warning line when the layer had notes and none was written.
// Positions are bar.beat.tick of `tm`. Every line ends in "\n".
inline constexpr std::size_t kApplyReportMaxDroppedLines = 32;
std::string applyReportText(const ApplyOutputReport& o, const TimeMap& tm);

}  // namespace mg::gen
