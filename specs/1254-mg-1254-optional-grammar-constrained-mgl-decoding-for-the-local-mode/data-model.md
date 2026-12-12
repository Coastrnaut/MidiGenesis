# Data Model: MG-1254

- **GrammarOption**: `enabled` bool, default false.
- **AttachedGrammar** (optional on the request): `id` = `midigenesis.mgl.grammar.v1`; `format` = `iso-14977-ebnf`;
  `text` = MG-724 EBNF export; `sha256` = 64 lowercase hex of `text`.
- **ProviderCapabilities.grammarConstrained**: bool, default false (all shipped factories).
- **GrammarDecodingRecord** (`mg.grammar_decoding/1`): `constrained` in {on, off, unsupported}; `grammar_id`,
  `grammar_sha256` present only when on; `announcement` present only when unsupported (fixed text from the spec).
  Never the grammar text.
- State: option off -> off; option on + support -> on; option on + no support -> unsupported.
