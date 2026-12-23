# Contract: development views (MG-2413)

Header `midigenesis/analysis/development_views.h`, namespace `mg::analysis`. Read-only, Qt-free, deterministic.

- `Result<DevelopmentSeedSensitivity> developmentSeedSensitivity(const std::vector<DevelopmentTake>&)`
  - rows: the five MG-267 metrics in registry order; raw values from `computeDevelopmentDescriptors`.
  - text: `"seed sensitive: <id>, <id>"` or `"seed sensitive: none"`, then one line per metric
    `"<id>: <v1> | <v2> ... (change from <first label>: <d1> ..., range <r>)"`, unknown printed as `unknown`.
  - errors `development.takes.count`, `development.takes.label`.
- `NoveltySplit developmentNoveltySplit(const Composition&)`
  - text: `"melodic novelty <m>, rhythmic novelty <r> (separate values, never pooled)"`.
- `Composition developmentShuffledCopy(const Composition&)` (the control; identity-safe, fixed seed 267).
- `std::optional<bool> developmentAboveShuffled(const Composition&)`.
- `RefineShuffleCheck refineShuffleCheck(const Composition& original, const Composition& refined)`
  - text for lost: `"refine lost development: the original was above its shuffled copy, the refined song is not"`.

No registry row, CLI command, MCP tool or schema literal is added.
