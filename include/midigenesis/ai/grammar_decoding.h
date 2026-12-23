#pragma once
// MG-1254: optional grammar-constrained MGL decoding for the local model. Contract:
// specs/1254-mg-1254-optional-grammar-constrained-mgl-decoding-for-the-local-mode/contracts/grammar-decoding.md.
// Off by default. On + a backend that advertises grammarConstrained: the request carries the MG-724 MGL grammar and the
// record says on. On + no support: nothing is attached, the record says unsupported and carries the announcement; the
// provider is never switched. Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

inline constexpr const char* kGrammarDecodingSchema = "mg.grammar_decoding/1";
inline constexpr const char* kGrammarFormatEbnf = "iso-14977-ebnf";
inline constexpr const char* kGrammarFormatGbnf = "gbnf";  // llama.cpp's grammar notation
inline constexpr const char* kGrammarUnsupportedAnnouncement =
    "Grammar-constrained decoding is not available on this model server; this run is not constrained.";

struct GrammarOption {
    bool enabled = false;
};

enum class GrammarConstrained { Off, On, Unsupported };
std::string grammarConstrainedName(GrammarConstrained c);  // off | on | unsupported

struct GrammarDecodingRecord {
    GrammarConstrained constrained = GrammarConstrained::Off;
    std::string grammarId, grammarSha256;  // on only
    std::string announcement;              // unsupported only
};
Json grammarRecordToJson(const GrammarDecodingRecord& r);  // never the grammar text

// The MGL grammar as a request grammar (generated once per process from the MG-724 export).
const StructuredRequest::Grammar& mglDecodingGrammar();
// The same grammar in the format a backend takes: kGrammarFormatGbnf, anything else = EBNF.
const StructuredRequest::Grammar& mglDecodingGrammar(std::string_view format);

// The studio's plan route asks this before anything is recorded or sent. With the option on, a backend without support
// is refused with this reason (no unconstrained run, no other provider); nullopt = go on.
inline constexpr const char* kGrammarRefusal =
    "the option to constrain plans to the MGL grammar is on, but the connected model does not accept a grammar. Nothing was "
    "sent. Turn the option off in the AI settings, or connect a local server that accepts GBNF grammars and tick that it does";
std::optional<std::string> grammarRefusal(const ProviderCapabilities& caps, const GrammarOption& option);

// Applies the option to `req` against the backend's capabilities. A request that already carries a grammar is left as
// it is (the record then names that grammar when on).
GrammarDecodingRecord applyGrammarOption(StructuredRequest& req, const ProviderCapabilities& caps, const GrammarOption& option);

}  // namespace mg::ai
