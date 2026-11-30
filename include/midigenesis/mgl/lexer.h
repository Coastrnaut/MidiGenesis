#pragma once
// MGL lexical grammar (MG-148). Contract: specs/148-mg-148-lexical-grammar/contracts/lexical-grammar.md.
// UTF-8 input, 1-based line/column locations (columns in code points), bounded input size, token count,
// string and word length, and diagnostic count. Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

enum class TokenKind {
    Keyword,     // reserved uppercase word (MGL, TRACK, ...): text = keyword
    Identifier,  // [A-Za-z_][A-Za-z0-9_]* that is not a keyword
    Symbol,      // word with symbol characters (#, +, (, ), /bass, -octave): pitches and chords, e.g. F#4, C/E, Bb-1
    Integer,     // [0-9]+ or -[0-9]+ ; value in intValue
    Decimal,     // [0-9]+.[0-9]+ (optionally negative); value in number, text keeps the spelling
    Fraction,    // N/D with optional dots and tuplet suffix; text is the raw lexeme (validated by the parser per context)
    String,      // "..." ; text is the decoded UTF-8 value
    LBrace, RBrace, LBracket, RBracket, Semicolon, Comma, Pipe, Equals, DotDot,
    EndOfInput,
};

struct Token {
    TokenKind kind = TokenKind::EndOfInput;
    std::string text;
    SourceLocation loc;
    std::int64_t intValue = 0;
    double number = 0.0;
};

struct LexLimits {
    std::size_t maxBytes = 1u << 20;      // 1 MiB
    std::size_t maxTokens = 200000;
    std::size_t maxStringBytes = 4096;    // decoded string literal
    std::size_t maxWordLength = 64;       // identifiers, keywords and symbols
    std::size_t maxDiagnostics = 100;
};

struct LexResult {
    std::vector<Token> tokens;  // always terminated by one EndOfInput token
    std::vector<Diagnostic> diagnostics;
    std::size_t comments = 0;  // MG-156: number of line and block comments skipped (comments are not part of the plan)
    bool ok() const { return !hasErrors(diagnostics); }
};

LexResult lex(std::string_view source, const LexLimits& limits = {});

const char* tokenKindName(TokenKind k);
bool isKeyword(std::string_view word);
const std::vector<std::string>& keywords();
// Golden form: one token per line, "line:col kind text" (strings JSON-escaped).
std::string dumpTokens(const std::vector<Token>& tokens);

}  // namespace mg::mgl
