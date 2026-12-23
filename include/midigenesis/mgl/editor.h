#pragma once
// MGL editor support (MG-162). Contract: specs/162-mg-162-mgl-studio-editor/contracts/editor.md and mgl-ast-v1.md §9.11.
// Qt-free language services for editors: lexer-based line highlighting (one grammar), context-aware completion that works
// on incomplete text, the plan check pipeline shared with `midigenesis mgl validate` (load text or migrated JSON, then the
// generator-free preview) and a lock probe used to decide whether a compile must run over the open composition.
// Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/mgl/song_flags.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/preview.h"

namespace mg::gen { class GeneratorRegistry; }

namespace mg::mgl {

// ---------------- highlighting ----------------

enum class HighlightKind { Keyword, Identifier, Number, String, Symbol, Punctuation, Comment };
const char* highlightKindName(HighlightKind k);  // keyword | identifier | number | string | symbol | punctuation | comment

struct HighlightSpan {
    std::size_t start = 0;   // byte offset in the line
    std::size_t length = 0;  // bytes
    HighlightKind kind = HighlightKind::Identifier;
    bool operator==(const HighlightSpan&) const = default;
};

struct LineHighlight {
    std::vector<HighlightSpan> spans;  // ascending, non-overlapping, inside the line
    bool endsInBlockComment = false;   // an unterminated /* continues on the next line
};

// Classifies one line (without its line break) with the core lexer and its comment rules. Never fails: characters the
// lexer rejects are left unclassified.
LineHighlight highlightLine(std::string_view line, bool startsInBlockComment = false);

// ---------------- completion ----------------

enum class CompletionKind { Keyword, Section, Track, Theme, Phrase, Harmony, Engine, Instrument, Role, Bar, Duration };  // MG-1412: Bar, Duration
const char* completionKindName(CompletionKind k);

struct CompletionItem {
    std::string text;
    CompletionKind kind = CompletionKind::Keyword;
    bool operator==(const CompletionItem&) const = default;
};

inline constexpr std::size_t kMaxCompletionItems = 200;

struct CompletionResult {
    std::size_t replaceFrom = 0, replaceTo = 0;  // byte range of the word being completed
    std::string prefix;                          // text of that word
    std::string context;  // keyword | engine | role | instrument | section | theme | track_theme (MG-164) | harmony | track | phrase_item | bar | duration (MG-1412) | none
    // Case-insensitive prefix matches, unique, <= kMaxCompletionItems, sorted by text. MG-1412: bars are in number order,
    // durations from long to short, and roles that other tracks of the plan have come before the rest.
    std::vector<CompletionItem> items;
};

// `offset` is a byte offset (clamped to the text size). Works on invalid or incomplete text. MG-1412: a bar number is one
// that exists at the caret (the bars of the section, patch, harmony or song around it, without bars that already have such
// an item), a duration is a whole number of ticks that fits there (plan_values.h).
CompletionResult completeAt(std::string_view text, std::size_t offset, const gen::GeneratorRegistry* registry = nullptr);

// ---------------- plan check ----------------

struct PlanLoad {
    std::optional<Document> document;
    std::vector<Diagnostic> diagnostics;
};

// Text, or JSON (first non-space character '{' after an optional BOM) migrated to the current version (MG-156) and
// loaded; exactly the loading rules of `midigenesis mgl` (MG-161).
PlanLoad loadPlanSource(std::string_view text);

struct PlanCheck {
    std::optional<Document> document;     // set when the plan loaded
    std::vector<Diagnostic> diagnostics;  // load diagnostics, then preview (validation) diagnostics
    std::optional<PreviewReport> preview; // set when the plan loaded
    // MG-1982: flags of the song the engine stage compiled (no notes, silent section, ...). The plan stays ok.
    std::vector<mgl::SongFlag> flags;
    bool ok() const { return document.has_value() && !hasErrors(diagnostics); }
};

// loadPlanSource + previewCompile (base optional); same diagnostics as `midigenesis mgl validate` / `inspect --base`.
// MG-1258: when the preview passed within the compile limits, an engine stage runs the strict compile once (engine
// fallback off, seed 1, same base) and appends its errors (engine preconditions, patch overlaps) to the preview and
// the merged list, so ok() implies that the strict compile succeeds. previewCompile itself stays generator-free.
PlanCheck checkPlan(std::string_view text, const Composition* base = nullptr);

// MG-1258: the engine stage alone: the error diagnostics of one strict compile of `doc` (engine fallback off, seed 1,
// over `base` when given). Callers run it only after the generator-free stages passed within the compile limits.
std::vector<Diagnostic> engineStageErrors(const Document& doc, const Composition* base = nullptr);
// MG-1982: the same one compile, with the flags of the compiled song (empty when the compile failed).
struct EngineStage {
    std::vector<Diagnostic> errors;
    std::vector<mgl::SongFlag> flags;
};
EngineStage runEngineStage(const Document& doc, const Composition* base = nullptr);

// True if any track, note, chord or section of `c` is locked, or if it has region locks, also ones that cannot be read
// (MG-3933). A plan for such a song is compiled over it, so that what is locked is kept.
bool compositionHasLocks(const Composition& c);

}  // namespace mg::mgl
