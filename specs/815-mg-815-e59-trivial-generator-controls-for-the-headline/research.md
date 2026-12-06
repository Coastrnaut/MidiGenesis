# Research: MG-815

- **Decision**: score every arm with `studio analyze --all --input FILE.mid`. **Rationale**: the studio `--input` path
  reads the SMF with readLegacy and imports it with importLegacy into a fresh in-memory workspace (src/cli/studio_core.cpp),
  the same legacy import as `midigenesis_ws import --format midi` (same score hash checked by hand on main-01).
  **Alternative**: `ctx.workspace_import` (hard-codes `--format mgl`; rejected) or a project per item (slower, same
  import).
- **Decision**: composite from the studio analysis result when present, else `not_estimable`. **Rationale**: the MG-086
  composite is printed only by the legacy `midigenesis analyze`; the runner allows studio programs only and the analysis
  must not re-implement a product score. **Alternative**: compute weights in Python (rejected: a second composite).
- **Decision**: directions from card `kind` (conformance, guard: higher). **Rationale**: the card `direction` text says
  what a higher value means, not which is better; conformance and guard metrics are the ones the registry defines as
  higher-is-better ("low values warn"). **Alternative**: parse the direction text (rejected: no preference stated).
- **Decision**: within-set bootstrap from stats.py primitives (RandomStream, `_draw`, `quantile7`), as
  `hodges_lehmann_two_sample` does. **Rationale**: the entry resamples items within set; `percentile_bootstrap_ci`
  resamples one pooled list. The point AUC is the validated `auc_mann_whitney`; the rank AUC inside the loop is tested
  equal to it.
- **Decision**: generators in C major with the reference's tempo, metre and length. **Rationale**: "at the R6-004 songs'
  lengths and tempi"; key held fixed so a control differs from songs in musical content, not in declared key.
