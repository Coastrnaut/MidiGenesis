# Contract: grammar-constrained decoding (MG-1254)

`applyGrammarOption(request&, capabilities, option) -> GrammarDecodingRecord`

| option | backend support | request change | record |
|--------|-----------------|----------------|--------|
| off (default) | any | none | `{"schema":"mg.grammar_decoding/1","constrained":"off"}` |
| on | yes | `grammar` = {id, format, text, sha256} | `constrained: on`, `grammar_id`, `grammar_sha256` |
| on | no (incl. Claude, offline) | none | `constrained: unsupported`, `announcement` |

Announcement text: "Grammar-constrained decoding is not available on this model server; this run is not constrained."

The studio's plan route does not use the third row: `grammarRefusal(capabilities, option)` returns the reason and nothing
is recorded or sent.

Formats: `iso-14977-ebnf` (`mglGrammarEbnf()`), `gbnf` (`mglGrammarGbnf()`, sent as the body field `grammar`). A request with
a format the provider does not take fails with kind `unsupported` before sending.

Settings: `providers/local/supportsGrammar`, `providers/local/constrainPlans` (value `true`, absent = off).

Audit digest (`requestHash`): adds `"grammar_sha256"` only when the request carries a grammar.
