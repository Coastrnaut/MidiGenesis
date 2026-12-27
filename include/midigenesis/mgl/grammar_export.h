#pragma once
// Machine-readable MGL 1 text grammar (MG-724, R6-166). Contract:
// specs/724-mg-724-machine-readable-mgl-text-grammar-generated-from/contracts/grammar-format.md.
// One ordered production table (plan language, start symbol `document`, and the PATCH statement, start symbol `patch`)
// generates an ISO/IEC 14977 EBNF text, a JSON grammar (`midigenesis.mgl.grammar.v1`) and the JSON Schema of that format.
// The recursive-descent parser (parser.cpp) stays the implementation; core.r6_mgl_grammar_conformance checks that both
// agree (keywords, sentences that parse, reachability). Right-hand sides use ISO 14977 notation: `,` concatenation, `|`
// alternation, `[ ]` option, `{ }` repetition, `( )` grouping; reserved keywords and punctuation in double quotes,
// identifier values (enumerated words, any case) in single quotes, token classes by name. The committed copies under
// docs/mgl/grammar/ must equal the export byte for byte (governance.r6_mgl_grammar_fresh).
// Part of mg_core: no Qt, no I/O (the CLI writes the files).
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::mgl {

inline constexpr const char* kMglGrammarId = "midigenesis.mgl.grammar.v1";
inline constexpr int kMglGrammarRevision = 9;  // 2: GENRE, PRESSURE, THEME item METER; 3: CHANNELS REPEAT; 4: SCALE, DIATONIC and the items of MG-1478, MG-1519, MG-1465, MG-1404;
                                              // 5: ARRANGE ENERGY, section ENDING, track KEY_CHANGE (MG-3756, MG-3759, MG-3760); 6: STYLE (MG-1959); 7: TUNING (MG-1424); 8: ANCHOR (MG-3812); 9: CUE (MG-2339), follow mode RELATIVE (MG-2592)

struct GrammarProduction {
    std::string name;                           // lower snake case, unique
    std::string kind;                           // start | statement | item | operand | value
    std::string rhs;                            // ISO 14977 right-hand side without the final ';'
    std::string ast;                            // MGL AST struct it builds, empty when stored in the parent node
    std::vector<std::string> codes;             // parse/lex diagnostic codes it can raise
    std::vector<std::string> follow;            // semantic, time, compile, patch and lint codes that can follow
    std::map<std::string, std::string> limits;  // keyword -> once | once_per_document | repeatable
    std::string context;                        // wrapping MGL text with one "%s" where a sentence goes
    std::vector<std::string> sentences;         // at least one; each parses inside context
    std::string note;                           // short reading note
};

struct GrammarTerminal {
    std::string name;                   // Integer | Decimal | Fraction | String | Identifier | Symbol | Keyword
    std::string pattern;                // ECMAScript regular expression matching the whole lexeme
    std::string limit;                  // length or range limit
    std::vector<std::string> codes;     // mgl.lex.* codes
    std::vector<std::string> examples;  // each lexes to exactly one token of this class
};

const std::vector<GrammarProduction>& grammarProductions();
const std::vector<GrammarTerminal>& grammarTerminals();

// One term of a right-hand side: quote '"' (keyword or punctuation), '\'' (identifier value) or 0 (name of a production
// or token class).
struct GrammarTerm {
    char quote = 0;
    std::string text;
};
std::vector<GrammarTerm> grammarRhsTerms(const std::string& rhs);
// Double-quoted alphabetic terminals of the given productions, sorted and unique (the grammar's keyword list).
std::vector<std::string> grammarKeywords(const std::vector<GrammarProduction>& productions);
// Sentence substituted into its production's context (the first "%s" replaced).
std::string grammarSentenceText(const GrammarProduction& p, const std::string& sentence);

Json mglGrammarJson();             // the JSON grammar including table_sha256
std::string mglGrammarJsonText();  // mglGrammarJson().dump(2) + "\n"
std::string mglGrammarEbnf();      // EBNF text, LF line ends
// MG-1254: the same table as GBNF, the grammar text llama.cpp's server takes (grammar_gbnf.cpp). It accepts slightly more
// than the parser, so a constrained reply is still parsed and validated.
std::string mglGrammarGbnf();
Json mglGrammarJsonSchema();       // JSON Schema (subset of validateJsonSchema) of the grammar format
std::string mglGrammarSchemaText();
std::string mglGrammarTableSha256();  // sha256 of the compact dump of the grammar JSON without table_sha256

}  // namespace mg::mgl
