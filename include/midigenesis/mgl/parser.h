#pragma once
// MGL text parser (MG-149): recursive descent over the MG-148 token stream producing the MG-147 Document.
// Grammar: docs/mgl/grammar/mgl-1.ebnf (generated from grammar_export.cpp, MG-724; was the MG-149 contract). Bounded nesting, panic-mode recovery
// with multiple diagnostics, final re-validation through the JSON schema loader (one rule set for text and
// JSON). Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/lexer.h"

namespace mg::mgl {

struct ParseLimits {
    LexLimits lex;
    int maxDepth = 8;                  // nested harmony repeat groups (keeps canonical JSON under the depth-32 JSON cap)
    std::size_t maxDiagnostics = 100;  // shared by lexer and parser diagnostics
};

struct ParseResult {
    std::optional<Document> document;  // present if and only if there are no error diagnostics
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return document.has_value(); }
};

ParseResult parseText(std::string_view source, const ParseLimits& limits = {});
// JSON (MG-147 loader) when the first non-whitespace character is '{' (after an optional BOM), text otherwise.
ParseResult parseAny(std::string_view source, const ParseLimits& limits = {});

}  // namespace mg::mgl
