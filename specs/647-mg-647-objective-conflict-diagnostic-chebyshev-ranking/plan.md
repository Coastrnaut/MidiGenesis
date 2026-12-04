# Implementation Plan: Objective-conflict diagnostic, Chebyshev ranking and unknown policy

**Branch**: `feat/mg-647-objective-conflict` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/647-mg-647-objective-conflict-diagnostic-chebyshev-ranking/spec.md` (MG-647, R6-010, theme T12, paper reasons C14-R1, C14-R2, C14-R4; moves no claim reason).

## Summary

Extend the MG-274 multiobjective ranking in the Qt-free core (`src/analysis/ranking.cpp` behind `include/midigenesis/analysis/ranking.h`) with:

1. A conflict diagnostic computed by `rankCandidates` before the Pareto sort: pairwise Kendall tau-b between objective columns over pairwise-resolved candidates, n per pair, a `conflicting` flag (tau < 0), a not-estimable reason (`too_few`, `constant`), the first-front size, the pool size and the per-objective and overall missingness.
2. One unknown-policy decision point, `policyValue(value, policy)`, called by Pareto dominance (`objectiveDominates`), the composite preference score, Chebyshev, the sweep and the diagnostic.
3. Two new selectable rankers, `chebyshev` and `sweep`, next to `pareto` (default, unchanged) and `composite`, through a new `selectCandidates` entry point that always carries the diagnostic, plus `selectionJson` (schema `mg.selection.v1`).

Core tests use synthetic pools with known tau, front size and missingness. No CLI, MCP or Qt change (the studio surface is R6-011 `studio lab rank`).

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: none new; mg_core only (`midigenesis/core/json.h`, `metric_registry.h`, `calibration.h`)

**Storage**: N/A (no file input or output)

**Testing**: Qt-free `mg_core_tests` programs under `tests/core_standalone/`, registered in `tests/CMakeLists.txt` as `core.r6_objective_conflict`, `core.r6_chebyshev`, `core.r6_unknown_policy`; existing `test_ranking` QtTest suite (tests/unit/test_ranking.cpp), `oracle.multiobjective_ranking`, `core.melody_guards` stay green

**Target Platform**: Windows x64, every preset including the Qt-free core preset

**Project Type**: library (Qt-free core module `analysis`)

**Performance Goals**: pools up to a few hundred candidates; diagnostic O(m^2 n^2), sweep O(V n log n) with V <= 10000 vectors

**Constraints**: Qt-free, deterministic (byte-identical JSON), offline, zero outbound connections, 0 USD, no file reads

**Scale/Scope**: 2 source files changed, 1 doc section, 3 new core test programs

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | Note |
|-----------|--------|------|
| I. Native Windows toolchain | pass | MSVC + CMake presets; no new dependency |
| II. Local-first, offline, deterministic core | pass | mg_core only, no Qt, no network, deterministic ordering with id tie-breaks |
| III. Modular engines | pass | extends the existing ranking module; default ranker unchanged |
| IV. MIDI correctness | n/a | no MIDI change |
| V. Test-first | pass | three named core tests written first, failing before implementation |
| VI. Honest, measurable quality | pass | the feature's purpose: report conflict and missingness; values are closeness to stated preference, not musical quality |
| VII. Provenance, privacy, license | pass | standard definitions (Kendall 1945 tau-b; Chebyshev scalarisation, Miettinen 1999), own implementation; no data, no credentials |

Post-design re-check: pass (no new module, no Qt include, no I/O).

## Design

### Unknown policy (FR-004..FR-006)

- `std::optional<double> policyValue(const std::optional<double>& v, UnknownPolicy p)`: the one decision point. `Incomparable` (rule `exclude`, default): returns `v` unchanged (nullopt stays nullopt: excluded and counted). `Pessimistic` (legacy opt-in): returns `v` or `-1.0` (below every known value on the 0..1 scale).
- `objectiveDominates` resolves both sides through `policyValue`; an unresolved value on either side makes the pair incomparable (identical results to today for both policies).
- Composite preference score: weighted mean over objectives with positive weight and a resolved value. Default policy: identical to today. Pessimistic: an unknown now contributes -1 (today it was skipped), so composite and Pareto agree; this is the intended alignment (FR-006). `knownWeightShare` keeps counting only truly known values.
- Diagnostic, Chebyshev and sweep use the same resolved vectors.
- `Result<UnknownPolicy> unknownPolicyFromName(name)`: accepts `incomparable`, `exclude` (alias), `pessimistic`; anything else `ranking.bad_options`.
- `kUnknownRule = "exclude: an unknown value is left out of its objective and counted, never imputed as 0"`; the pessimistic rule text says it sits below every known value.

### Conflict diagnostic (FR-001..FR-003)

- `KendallTau kendallTauB(x, y)` over two vectors of resolved values: uses indices where both are resolved; n < 2 -> reason `too_few`; either side constant over those indices -> reason `constant`; else tau-b = (C - D) / sqrt((n0 - n1)(n0 - n2)) with n0 = n(n-1)/2, n1/n2 the tied pairs in x/y.
- `ConflictDiagnostic` in `RankingResult::diagnostic`: pairs (i < j ascending), first-front size (`fronts[0].size()`, 0 for an empty pool), pool size, per-objective missingness (known, unknown, rate = unknown / n, 0 when n = 0), overall rate, policy, rule text. Computed in `rankCandidates` right after objective values are resolved and before dominance sorting; front size filled after sorting.
- `rankingJson` (`mg.ranking.v1`, used only by tests today; no MCP or CLI response emits it) gains an additive `diagnostic` object with the same shape as in `selectionJson`, so every ranking report carries it; all existing keys and their values stay unchanged.

### Rankers (FR-007..FR-010)

- `enum class RankerKind { Pareto, Composite, Chebyshev, Sweep }`, `rankerName`, `Result<RankerKind> rankerFromName` (`ranking.bad_options` on unknown names).
- `std::optional<double> chebyshevScore(resolved, weights)`: weights with w > 0 normalised to sum 1; score = max over objectives with w > 0 and a resolved value of w_k (1 - v_k); nullopt when none. Lower is better.
- `std::vector<std::vector<double>> simplexWeightGrid(m, steps)`: all compositions of `steps` into m nonnegative parts divided by steps, lexicographic order descending in the first component (deterministic); count C(steps + m - 1, m - 1).
- `SelectionOptions { RankingOptions ranking; RankerKind ranker = Pareto; std::size_t sweepSteps = 4; }`.
- `Result<SelectionReport> selectCandidates(candidates, options)`: calls `rankCandidates` (validation, fronts, diagnostic), then orders:
  - `pareto`: exactly `rankCandidates` order (FR-011).
  - `composite`: preference score desc, none last, id asc.
  - `chebyshev`: all weights 0 -> `ranking.bad_options`; score asc, none last, more resolved objectives first, id asc.
  - `sweep`: steps 0 or grid > 10000 -> `ranking.bad_options`; for each grid vector a Chebyshev order with the grid vector as weights; wins = times ranked first, meanRank = mean position over all vectors; `score` = meanRank, absent when the candidate has a Chebyshev score in no vector; order wins desc, meanRank asc, id asc. `sweepVectors` reported.
- `SelectedCandidate { index, id, rank, front, score (nullopt for pareto: preference score shown), resolvedObjectives, values (resolved), unknownObjectives, sweepWins, sweepMeanRank }`.
- `std::string selectionJson(report, options)`: schema `mg.selection.v1`, ranker, policy, rule, objectives, `diagnostic` {candidates, front_size, pairs[{a, b, metric_a, metric_b, n, tau|null, conflicting, reason}], missingness[{metric, known, unknown, rate}], missing_rate}, sweep_vectors, order[...]. `dump(1)`, deterministic.

### Files

- `include/midigenesis/analysis/ranking.h`, `src/analysis/ranking.cpp` (all logic).
- `docs/metrics/ranking.md`: new section "Unknown policy, conflict diagnostic and rankers (MG-647)" documenting the one policy.
- `tests/core_standalone/r6_objective_conflict_check.cpp`, `r6_chebyshev_check.cpp`, `r6_unknown_policy_check.cpp`; `tests/support/r6_ranking_pools.h` (synthetic pool builders shared by the three checks); `tests/CMakeLists.txt` registration (PASS_REGULAR_EXPRESSION `<name>: OK`).

## Data and fixtures

Synthetic pools built in the tests with known structure: identical order (tau 1, front 1), reversed order (tau -1, front 10), the tie example x = (0.1,0.2,0.2,0.3,0.4), y = (0.1,0.3,0.2,0.5,0.4) (tau-b = 7/sqrt(90)), constant and too-few pairs, a 20-candidate pool with 3 + 1 unknowns, the A/B/C Chebyshev pool, and a strict-best candidate for the sweep. Metric ids are registered metrics (`pitch.range_semitones`, `rhythm.syncopation`, `texture.polyphony_mean`) used as labels only. Evidence: the core test logs (test vectors printed by each check).

## Project Structure

### Documentation (this feature)

```text
specs/647-mg-647-objective-conflict-diagnostic-chebyshev-ranking/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/ranking-api.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/ranking.h
src/analysis/ranking.cpp
docs/metrics/ranking.md
tests/core_standalone/r6_objective_conflict_check.cpp
tests/core_standalone/r6_chebyshev_check.cpp
tests/core_standalone/r6_unknown_policy_check.cpp
tests/support/r6_ranking_pools.h
tests/CMakeLists.txt
```

**Structure Decision**: single library module change in mg_core `analysis`; tests in the Qt-free core runner so they run in every preset.

## Evidence

`.autonomy/evidence/MG-647/`: `tests-release.log` (named tests), `full-release.log` (full Release ctest after the final merge), `evidence.md` with command, exit code, log sha256 and revision per step. Core-release build and tests: skipped in the slot (B6, the lead's gate covers).

## Assumptions

- Kendall tau-b over pairwise-resolved candidates; conflicting means tau < 0 with no threshold.
- Sweep grid weights replace the objective weights (the sweep explores weights); objectives with weight 0 in a grid vector do not contribute.
- `rankingJson` gains only the additive `diagnostic` key (no MCP or CLI response uses it; the oracle and the MCP goldens compare other outputs); existing keys are unchanged.
- Pessimistic composite score changes (unknown contributes -1) to align with Pareto; no existing caller uses pessimistic composite scores (only the MCP `evolve.rank` option and the oracle, which compares fronts only).
- No CLI, MCP or Qt change; no exit codes added (library errors use the existing `ranking.bad_options`).

## Known issues

- The pessimistic composite score changes (an unknown contributes -1) to align with Pareto (FR-006); existing pessimistic tests assert fronts and dominance only, so SC-004 holds (analyze F2, LOW).
- In a sweep vector a candidate without a Chebyshev score takes its ordered position (after every scored candidate) for the mean rank (analyze U1, LOW).

- Chebyshev under the exclude rule scores a candidate on its resolved objectives only, which can favour candidates with fewer known objectives; mitigated by the tie-break (more resolved first), by reporting `resolved_objectives` and the missingness per candidate. E11 measures it.

## Complexity Tracking

None.
