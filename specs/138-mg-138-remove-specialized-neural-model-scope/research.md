# Research: MG-138

## Legacy engine handling
- **Decision**: keep `EngineKind::Neural` as a legacy marker that is never available; route to fallback with reason "legacy neural engine removed".
- **Rationale**: round-1 requests/projects stay loadable; no implementation remains.
- **Alternatives**: deleting the enum value (breaks JSON/request compatibility).

## Model Manager after removal
- **Decision**: list manifest entries (name, kind, approval status) read-only; connection controls only for the general LLM endpoint path that already exists.
- **Rationale**: keeps license transparency without implying neural adapters exist.

## Policy check scope
- **Decision**: scan `src/ include/ models/ plugins/ scripts/ tests/ cmake/ docs/guides docs/licenses docs/research README.md CLAUDE.md` (case-insensitive) for: text2midi, midi-llm, midi_llm, midi-gpt, midi_gpt, anticipatory, magenta, neuralAdapters, NeuralAdapter, TokenizerConfig, TokenizeReport, detokenize(, vocabularyJson (generic `tokenize(` allowed for the MGL lexer). Excluded: specs/, docs/archive/, .autonomy/, generated docs/round2-baseline.md and docs/guides/feature-evidence.md, the checker and its test. Allowlist: `scripts/ledger.py` (historical real-gate labels), `CLAUDE.md` (states the removal rule), `docs/research/round2-musical-intelligence.md` (states the policy).
