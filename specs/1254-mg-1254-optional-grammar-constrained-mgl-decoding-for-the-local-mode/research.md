# Research: MG-1254

- Decision: the grammar is the MG-724 ISO 14977 EBNF (`mglGrammarEbnf()`), id `midigenesis.mgl.grammar.v1`, with
  SHA-256 of the text. Rationale: one generated source of truth, already fresh-checked against docs/mgl/grammar/.
  Alternatives: GBNF translation (llama.cpp) or JSON-schema grammar (LM Studio structured output): rejected until a real
  backend is verified; both would be a later adapter step reading the same attached grammar.
- Decision: capability flag `grammarConstrained` on ProviderCapabilities, default false; the shipped factories leave it
  false. Rationale: AC-1 names a mock backend; no real server format verified; keeps live bytes (AC-2).
- Decision: digest gets `grammar_sha256` only when attached (MG-625 reasoning pattern). Rationale: historical digests
  unchanged; a constrained request is distinguishable.
- Decision: unsupported = announce and continue unconstrained on the same backend. Rationale: CLAUDE.md "no silent
  fallback/switch"; switching provider is never allowed. Alternative refuse-the-run: rejected (option is an aid only).
- Decision: an existing grammar on the request is left as is (the option attaches only to a request without one).
