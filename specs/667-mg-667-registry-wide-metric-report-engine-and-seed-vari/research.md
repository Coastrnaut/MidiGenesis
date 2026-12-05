# Research: Registry-wide metric report engine and seed variance (MG-667, R6-005)

## R1 Where does the registry-wide evaluation live today?
- Decision: wrap the existing `computeAllMetrics` (src/analysis/metric_registry.cpp) in one engine function
  `registryReport`; the legacy `midigenesis analyze --all` (src/cli/main.cpp, Round 5 mismatch item 13) becomes its first
  caller with unchanged output.
- Rationale: the registry already computes every family in registry order; a second implementation would be exactly the
  "second registry-wide evaluation path" the spec forbids.
- Alternatives: a new evaluator per host (rejected: duplicates); moving `computeAllMetrics` itself (rejected: orchestration
  specialists use it internally for candidate scoring and are not report paths).

## R2 How is a generator spec realised per seed?
- Decision: an MGL plan realised by the existing legacy import reader with the MGL compile seed (the same path as studio
  `--input`); the engine receives a realise callback so mg_core analysis stays I/O-free.
- Rationale: verified on the current build: pop.mgl gives different score hashes and note counts for seeds 1 and 2
  (1865 vs 1846 notes), minimal.json gives 0 notes (all note metrics unknown).
- Alternatives: `midigenesis generate` presets (rejected: not a studio input; the R6 experiments drive MGL plans).

## R3 Bootstrap
- Decision: percentile bootstrap of the mean, seed 20261203, 10,000 resamples, Hyndman-Fan type 7 quantiles (existing
  `quantile7`), existing `RandomStream` (also used by `bootstrapRankBiserial`), fresh stream per metric.
- Rationale: clarification Q2; reuse keeps numbers identical across features using the same conventions.
- Alternatives: BCa (rejected: unstable for n = 5, not requested).

## R4 Studio command shape
- Decision: `studio analyze seeds --spec FILE --n N`; `--spec` and `--n` copied into params by the shared parser; `--spec`
  opens the envelope song when `--project`/`--input` are absent. Exit codes from the R6-061 table only.
- Rationale: R6-061 requires a song per envelope; reusing the spec avoids a dummy input.
- Alternatives: `--params '{"spec":..}'` only (kept working too, but less discoverable); a new "no song" row flag
  (rejected: larger shared edit while other agents add commands).

## R5 Determinism of the whole envelope
- Decision: byte-identity of the envelope relies on R6-061 `--clock` and `--seed`; the `result` object is deterministic
  on its own (no time, no random ids, no paths).
- Rationale: revision ids come from the injected id generator (MG-662 design).
