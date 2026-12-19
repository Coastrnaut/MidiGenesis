# Research: analysis shelf

## R1 Where to store
- Decision: a caller-named folder (`analysis/` of a project directory), one file per (revision, version).
- Rationale: no workspace schema migration; append-only by construction; same pattern as the MG-3631 replay cache.
- Alternatives: new SQLite table (migration, Qt adapter change); view preferences (misuse, overwrite semantics).

## R2 Identity and conflicts
- Decision: file name = sha256(version) hex; identical = same canonical result JSON and same score hash; otherwise
  `ws.analysis.conflict`.
- Rationale: safe names on every platform; exact, deterministic comparison.

## R3 Writes
- Decision: `platform::saveAtomic` (temp + rename); a refused write returns its error and leaves nothing partial.
