# Research: MG-923

- **Decision**: realised values come from `adherenceInstrumentJson` on the opened song. **Rationale**: e56/e57/e63 read
  exactly the `studio adherence` document; calling the same function guarantees the same fields. **Alternatives**:
  recompute the notes-only key directly (rejected: a second path could drift from `studio adherence`).
- **Decision**: the rule is a required `--mode`. **Rationale**: e56 judges plan vs brief, e57/e63 the score; one default
  would hide which. **Alternatives**: three commands (rejected: one command per family is the catalog style).
- **Decision**: brief forms: sidecar (+ --prompt-id), one row, brief_targets.v1. **Rationale**: E57 uses sidecar rows,
  E63 sealed brief_targets documents read by `brief_attrs`. **Alternatives**: sidecar only (rejected: E63 migration
  would keep Python for brief_attrs).
- **Decision**: Python truthiness and `float()` reproduced (`truthy`, `pyFloat`). **Rationale**: `if attrs.get(f)` and
  `float(actual)` decide null vs false. **Alternatives**: JSON null checks only (rejected: differs for 0 and "").
- **Decision**: unknown stated mode -> exit 5. **Rationale**: Python raises KeyError (unit excluded); a refusal is the
  honest equivalent. **Alternatives**: treat as no mode (rejected: silent change of meaning).
- **Decision**: oracle from the unchanged Python on real adherence documents. **Rationale**: independent expected values
  (T1) and real-shaped inputs (condition 9).
