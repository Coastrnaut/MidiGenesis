# Data model: MG-164 MGL coverage

- **ConstructKind**: statement | field | value | notation.
- **Realization**: compiled (changes the score) | validated (diagnostics only) | recorded (kept, reported as
  `mgl.compile.unrealized`).
- **ConstructInfo**: `id` (unique, dotted), `kind`, `json` (unique canonical identity: pointer pattern, `*` wildcards,
  optional `=value`), `text` (canonical text form), `semantics` (non-empty), `realization`, `since` (MG-147..MG-164), `aliases`.
- **Counted**: realization ≠ recorded. `kMinCoveredConstructs = 100`.
- **Conformance case** (test only): id → plan text + expectation.
- **Density**: effective d = override density (section) ?? track density ?? 1; applied to engine cell notes before ids and base
  merge.
- **Phrase track**: `TrackStmt.theme` resolves to a theme or, if none, a phrase; origin `phrase:<name>`.
