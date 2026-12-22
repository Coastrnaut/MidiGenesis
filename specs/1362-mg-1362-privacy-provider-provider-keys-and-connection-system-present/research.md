# Research: MG-1362

- **Decision**: take the date from the model list field `retires_at`; show its UTC calendar date. **Rationale**: the
  official List Models reference names it as the scheduled retirement date and says it may be revised; `lifecycle` is
  the retirement signal. **Alternatives**: `deprecated_at` (a different event, out of scope per clarification 3); a
  hard-coded table of dates (stale, and MG-172 forbids model ids in product sources).
- **Decision**: label assumed limits from the existing `limitsView` instead of a new rule. **Rationale**: MG-2577 already
  decides "stated by the provider or the person, else a working assumption"; one rule for both. **Alternatives**: a new
  flag on `ParameterRow` (duplicates the rule).
- **Decision**: keep the previous date in the saved metadata. **Rationale**: the change note must outlive a restart and
  must not touch projects (FR-006). **Alternatives**: in-memory only (lost on restart); in the project (forbidden).
- **Decision**: write the new JSON keys only when set. **Rationale**: snapshots without a date stay byte-identical
  (FR-007, SC-004). **Alternatives**: bump the snapshot version (forces a migration for no gain).
- **Decision**: the local server states no date. **Rationale**: the LM Studio v1 model list carries no retirement field
  (src/qt/local_detect.h reads context and capabilities only).
