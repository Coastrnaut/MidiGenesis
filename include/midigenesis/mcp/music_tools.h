#pragma once
// Musical MCP tools (MG-186+). Registered by builtinRegistry() through the MG-183 registry only: typed, closed and bounded
// schemas, capabilities from the closed set, one side-effect class each. Read-only tools never change a session; tools that
// produce material return it as data or store it as a workspace candidate through mgl::applyTransaction (locks and base
// revisions enforced) and never write to disk. Toolservice layer: no Qt, no I/O.
//   MG-186 contract: specs/186-mg-186-read-only-inspection-tools/contracts/inspection.md
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mg::mcp {

class ToolRegistry;

inline constexpr std::size_t kMaxToolResultBytes = 262144;  // compact JSON of a tool result (bounded context)
inline constexpr std::size_t kMaxToolTextBytes = 512;       // free-text fields in tool results

// score.summary, score.sections, score.notes, score.harmony, score.motifs, metrics.catalog, engines.search (MG-186)
void registerInspectionTools(ToolRegistry& r);

// generator.describe, generator.run, generator.melody|bass|drums|chords|arpeggio (read only) and generator.apply (candidate
// write) (MG-187). Contract: specs/187-mg-187-generator-tools/contracts/generator-tools.md
inline constexpr std::size_t kMaxGeneratedNotes = 3000;
void registerGeneratorTools(ToolRegistry& r);

// harmony.progression|voicing|modulation|substitute|cadence (read only) and harmony.apply (candidate write; plan lock ranges and
// score chord locks refused) (MG-188). Contract: specs/188-mg-188-harmony-tools/contracts/harmony-tools.md
void registerHarmonyTools(ToolRegistry& r);

// melody.motif|phrase|constrained|vary|counterpoint (read only; notes confined to the requested span and register, seeded) and
// melody.apply_motif (candidate write via replace_motif) (MG-189). Contract: specs/189-mg-189-melody-tools/contracts/melody-tools.md
void registerMelodyTools(ToolRegistry& r);

// rhythm.drums|groove|accent|polyrhythm|fill (read only; every event inside the requested passage, which reports its meter and
// bar count, with a preservation record) and rhythm.apply (candidate write; drums/percussion strategies only; meters, sections and
// total bars of the candidate checked against the base) (MG-190). Contract: specs/190-mg-190-rhythm-tools/contracts/rhythm-tools.md
void registerRhythmTools(ToolRegistry& r);

// arrangement.roles|density|orchestrate (read only over a project or candidate; orchestration is a preview on a copy of the
// unlocked parts), arrangement.templates|sections|transition (read only, catalog) and arrangement.apply (candidate write; part
// settings via adjust_track; change scope verified, candidate discarded when anything outside the named parts changed) (MG-191).
// Contract: specs/191-mg-191-arrangement-tools/contracts/arrangement-tools.md
void registerArrangementTools(ToolRegistry& r);

// evaluate.gate|metrics|diagnose|compare|uncertainty (read only over a project or candidate). Measuring tools refuse a score
// with structural validation errors (mcp.evaluate.invalid_score) and every measuring result carries assessment
// {aesthetic_judgement: false}: metric values are estimates of measurable properties, never quality judgements (MG-192).
// Contract: specs/192-mg-192-evaluation-tools/contracts/evaluation-tools.md
void registerEvaluationTools(ToolRegistry& r);
// evaluate.critique_support (read only): critique statements checked against measured facts (MG-747).
void registerCritiqueCheckTools(ToolRegistry& r);
// memory.check (read only): the per-title controller memory's 9A decision over the server's memory root (MG-3609).
void registerMemoryTools(ToolRegistry& r);

// recipe.list, recipe.describe, recipe.validate (read only, catalog.read): curated recipes (MG-1068).
// Contract: specs/1068-mg-1068-recipes-interface-validation-cli-mcp/contracts/recipe-mcp-tools.md
void registerRecipeTools(ToolRegistry& r);

// evolve.operators (read only, catalog), evolve.rank|mutate|recombine|refine (read only; previews on copies) and evolve.search
// (candidate write): a bounded, seeded search over region regenerations expressed as MGL transactions, with hard caps
// (population <= 16, generations <= 8, evaluations <= 64, kept candidates <= 4), full lineage and deterministic replay; stored
// candidates are created only through the workspace transaction path and carry their transaction (MG-193).
// Contract: specs/193-mg-193-evolution-tools/contracts/evolution-tools.md
void registerEvolutionTools(ToolRegistry& r);

// edit.preview, edit.compare (read only) and edit.apply, edit.undo (candidate write): MGL patches applied all-or-nothing through
// mgl::applyTransaction on copies; stale base revisions refused (mcp.edit.stale_revision); a successful apply stores exactly one
// candidate recording its parent and patch; undo removes the newest candidate of a chain after an expected-revision check. The
// user's project and its file are never changed: applying a candidate stays a user action in the studio (MG-194).
// Contract: specs/194-mg-194-transactional-edit-tools/contracts/edit-tools.md
void registerEditTools(ToolRegistry& r);

// export.midi, export.musicxml, export.audio_preview (side-effect class export, capability export.render): the Standard MIDI
// File, MusicXML 4.0 or local preview metadata (built-in oscillator synthesizer only) of an opened project or candidate returned
// as bounded content in the result. No tool accepts a destination, writes a file, plays audio or connects anywhere. Every export
// tool refuses (mcp.export.not_confirmed) unless the user granted export.render when starting the server (MG-195).
// Contract: specs/195-mg-195-audio-and-export-tools/contracts/export-tools.md
inline constexpr std::size_t kMaxExportBytes = 180000;  // before base64 encoding
inline constexpr int kPreviewSampleRate = 16000;
inline constexpr int kMaxPreviewWavSeconds = 3;
void registerExportTools(ToolRegistry& r);
// RFC 4648 base64 (standard alphabet, padded).
std::string base64Encode(const std::vector<std::uint8_t>& bytes);

}  // namespace mg::mcp
