#pragma once
// MGL preview and dry run (MG-160). Contract: specs/160-mg-160-mgl-preview-and-dry-run/contracts/preview.md and
// mgl-ast-v1.md §9.9. previewCompile runs only the generator-free compiler stages (validation, timeline, arrangement,
// harmony, motifs) and reports a resource estimate, planned changes against an optional base composition and the compile's
// refusals; previewTransaction runs the MG-159 operation rules in dry-run mode (generation replaced by bookkeeping).
// Inputs are const and never modified. Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/mgl/transaction.h"

namespace mg::gen { class GeneratorRegistry; }

namespace mg::mgl {

// Heuristic upper bound of generated notes per notated beat of an engine cell (validated by tests; not a guarantee).
inline constexpr std::size_t kEngineNotesPerBeatBound = 32;

struct PreviewOptions {
    const gen::GeneratorRegistry* registry = nullptr;  // null = gen::GeneratorRegistry::builtin(); never run
    const Composition* base = nullptr;                 // previewCompile: composition the compile would replace
    CompileLimits limits;
};

struct ResourceEstimate {
    int bars = 0;
    Tick ticks = 0;
    double seconds = 0.0;
    std::size_t tracks = 0, sections = 0;
    std::size_t activeCells = 0, engineCells = 0, themeCells = 0, mutedCells = 0;
    std::size_t chords = 0, patchOps = 0, noteOps = 0;
    std::size_t themeNotes = 0;            // exact
    std::size_t engineNoteUpperBound = 0;  // kEngineNotesPerBeatBound x beats per engine cell
    std::size_t noteUpperBound = 0;        // engine bound + theme notes + NOTE operations
    bool withinLimits = true;
};

struct PlannedChange {
    std::string kind;    // section | track | chords | regenerate | retile | retain | notes (dry run: modified notes)
    std::string detail;  // added | removed | changed | ""
    std::string track, section, engine;
    Tick start = 0, end = 0;
    std::size_t count = 0;
    std::string path;  // plan JSON pointer, or "/ops/<i>" for a dry-run operation
    bool operator==(const PlannedChange&) const = default;
};

// MG-2339: start and end of a plan section in seconds (plans with CUE only).
struct SectionTime {
    std::string name;
    double startSeconds = 0, endSeconds = 0;
};

struct PreviewReport {
    bool ok = false;
    std::vector<Diagnostic> diagnostics;
    ResourceEstimate estimate;
    std::vector<PlannedChange> changes;
    std::vector<std::string> planPaths;  // dry run: plan JSON pointers the transaction would change
    std::string revision;                // dry run: the project revision that was checked
    std::vector<SectionTime> sectionTimes;  // MG-2339: plans with CUE only, in plan order
    std::optional<CueFit> cue;              // MG-2339: plans with CUE only
};

PreviewReport previewCompile(const Document& doc, const PreviewOptions& options = {});
// Implemented in transaction.cpp (shares the MG-159 operation code).
PreviewReport previewTransaction(const Project& project, const Transaction& tx, const PreviewOptions& options = {});

}  // namespace mg::mgl
