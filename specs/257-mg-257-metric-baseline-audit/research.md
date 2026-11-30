# Research: MG-257 Metric baseline audit

## R1 Where new metrics live
- **Decision**: separate registry API (`metricRegistry()`, `metricCount()`, `computeAllMetrics()`); `metricCatalog()`/`computeMetrics()` remain the frozen 39.
- **Rationale**: `computeMetrics` feeds composite scores, campaign scoring, export quality JSON (hashed in manifests) and GUI tables; growing it would change exported bytes.
- **Alternatives**: append to `metricCatalog()` (rejected: silent export changes, GUI test coupling).

## R2 Value freezing format
- **Decision**: one line per (fixture, metric): `fixture=… id=… unknown=0|1 value=%.17g confidence=%.17g`, header with schema version and count.
- **Rationale**: `%.17g` round-trips IEEE doubles exactly; text diff names the failing line.
- **Alternatives**: hash only (rejected: does not name the metric); JSON (more noise, same information).

## R3 Reference fixtures
- **Decision**: seven deterministic fixtures in a header shared by the QtTest suite and the Qt-free tool: `empty`, `single_note`, `drums_only`, `c_major_song` (lead, chord piano, bass, two sections, motif), `dissonant_cluster`, `syncopated_expressive`, `reference_trance` (progressive_trance, 128 BPM, D minor, seed 2026 — the preserved round-1 reference).
- **Rationale**: covers unknown paths and every metric's known path; the reference song is itself a preserved baseline fixture.
- **Alternatives**: random compositions (rejected: harder to reason about); only composeSong outputs (rejected: couples to generator evolution more than needed).

## R4 Kind classification (descriptor vs conformance)
- **Decision**: `descriptor` = neutral measurement where higher is "more of X", not better; `conformance` = metric whose high values encode a conventional stylistic preference (scale/chord fit, cadences, plan fit, smoothness, balance). Both are estimates; neither measures taste (research register R03, R20).
- **Alternatives**: three-way (adds "hard validity") — validity lives in `hardGate`, not in metrics.

## R5 Overlap classes
- **Decision**: `independent`, `shared-input` (same intermediate data, different statistic), `high-overlap` (expected strong correlation / near-complement). Each non-independent entry names its partners.
- **Rationale**: lets later features justify non-redundancy and lets MG-274 avoid double weighting.

## R6 Sources
- MusPy metrics (R04) and jSymbolic 2.2 feature taxonomy (R05/R06) were consulted for field vocabulary (scope, units, range); no code copied.
