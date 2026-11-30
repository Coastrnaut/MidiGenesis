#pragma once
// MGL semantic validation (MG-150). Rules: specs/150-mg-150-semantic-validation/contracts/semantic-rules.md.
// Resolves names, references, registered engines and their parameter contracts (gen::GeneratorRegistry), keys,
// scales and chords (mg::theory), numeric ranges, contradictions and dependency cycles. Read-only, iterative,
// no I/O; never runs a generator. Part of mg_core: no Qt.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::gen { class GeneratorRegistry; }

namespace mg::mgl {

struct SemanticOptions {
    const gen::GeneratorRegistry* registry = nullptr;  // null = gen::GeneratorRegistry::builtin()
};

struct SymbolTable {
    std::map<std::string, std::size_t> sections, harmonies, themes, tracks;  // first declaration wins
    std::map<std::string, std::size_t> phrases;  // MG-153
    std::vector<std::size_t> trackOrder;  // followed tracks before followers; members of cycles omitted
    std::vector<std::size_t> themeOrder;  // source themes before derived themes; members of cycles omitted
};

struct SemanticResult {
    std::vector<Diagnostic> diagnostics;
    SymbolTable symbols;
    bool ok() const { return !hasErrors(diagnostics); }
};

SemanticResult validateSemantics(const Document& doc, const SemanticOptions& options = {});

// Scientific pitch notation to MIDI number (C4 = 60); fails for invalid names or results outside 0..127.
Result<int> pitchToMidi(std::string_view name);
// Closest candidate by case-insensitive edit distance when within max(2, len/3); ties: lexicographically first.
std::optional<std::string> nearestName(std::string_view word, const std::vector<std::string>& candidates);

}  // namespace mg::mgl
