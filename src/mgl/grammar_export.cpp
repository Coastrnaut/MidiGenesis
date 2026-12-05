// MG-724 (R6-166) red-phase stub: replaced by the production table and renderers.
#include "midigenesis/mgl/grammar_export.h"

namespace mg::mgl {
const std::vector<GrammarProduction>& grammarProductions() { static const std::vector<GrammarProduction> v; return v; }
const std::vector<GrammarTerminal>& grammarTerminals() { static const std::vector<GrammarTerminal> v; return v; }
std::vector<GrammarTerm> grammarRhsTerms(const std::string&) { return {}; }
std::vector<std::string> grammarKeywords(const std::vector<GrammarProduction>&) { return {}; }
std::string grammarSentenceText(const GrammarProduction&, const std::string& s) { return s; }
Json mglGrammarJson() { return Json::object(); }
std::string mglGrammarJsonText() { return {}; }
std::string mglGrammarEbnf() { return {}; }
Json mglGrammarJsonSchema() { return Json::object(); }
std::string mglGrammarSchemaText() { return {}; }
std::string mglGrammarTableSha256() { return {}; }
}  // namespace mg::mgl
