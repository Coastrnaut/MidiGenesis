# Implementation Plan: MG-2309 Between-plan and between-seed distance in the seed variation report

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`studio analyze seeds` (MG-667) gains an opt-in `--compare PLAN2[,PLAN3...]`. With it, every plan is realised with
seeds 1..N, each song gets the existing transposition-tolerant invariant fingerprint, and a new Qt-free core function
reports between-seed and between-plan fingerprint distances, every pair, the groups and the difference of the pooled
means, under the result key `distance_comparison`. Without `--compare` nothing changes.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `cmdAnalyzeSeeds`, `seedCount`, `analyzeSeedsCatalog` and `addAnalyzeSeedsCommand` (`src/cli/studio/studio_analyze_seeds.cpp`, 114 lines; realisation through `ws::readLegacy(spec, ws::LegacyFormat::Mgl, seed)` lines 49-56); `seedVariance`/`seedVarianceToJson`, `kMaxSeedVarianceN` 100 (`include/midigenesis/analysis/registry_report.h` lines 22, 62-81); `invariantFingerprint(c, 4, FingerprintVoices::Top)` and `compareFingerprints` (`FingerprintComparison::known`, `distance` = 1 - Jaccard) in `include/midigenesis/analysis/diversity.h` lines 52-68; exit mapping `studio.usage.*` -> 2 (`src/cli/studio/studio_core.cpp` line 176) | **Storage**: none (reads plan files only)

**Testing**: CTest; new `tests/core_standalone/seed_plan_distance_check.cpp` registered in `tests/registry_report.cmake` beside `core.r6_seed_variance`; new `tests/cli/studio/analyze_seeds/seed_plan_distance.cmake` registered in `tests/cli/CMakeLists.txt` after `cli.r6_studio_analyze_seeds` (line 1052)

**Target Platform**: Windows x64 of record; Linux, macOS | **Project Type**: Qt-free core plus the studio CLI

**Performance Goals**: at most 64 songs, at most 2,016 pairs | **Constraints**: the seed variance block and every default output byte-identical; offline; no registry row; not a CHART input

**Scale/Scope**: about 2.5 h; no split

## Constitution Check

II (determinism) PASS: seeds 1..N, pair order fixed. V (tests with planted faults) PASS. Offline PASS: reads plan files only. Qt-free core PASS: the new core file links nothing new. Metrics: no registered metric changes, no registry row (decision 325). Post-design PASS.

## Design

- **Core** (`include/midigenesis/analysis/seed_plan_distance.h`, `src/analysis/seed_plan_distance.cpp`, new, picked up by the `GLOB_RECURSE` of `src/CMakeLists.txt` line 19):
  - `struct PlanSongs { std::string file; std::string sha256; std::vector<std::uint64_t> seeds; std::vector<Composition> songs; };`
  - `Result<Json> seedPlanDistanceJson(const std::vector<PlanSongs>& plans);` refuses fewer than 2 plans, unequal seed lists or more than 64 songs (`analysis.seeds.compare`).
  - Each song: `invariantFingerprint(song, 4, FingerprintVoices::Top)`. Each pair: `compareFingerprints`; `known` false gives `distance` null and counts as unknown.
  - Pairs in fixed order: plan i < plan j, then seed a, seed b; within a plan seed a < seed b.
  - Output `{distance: "invariant_fingerprint", version: "1", unit_steps: 4, voices: "top", statement, seeds, plans:[{file, sha256}], pairs:[{kind, plan_a, seed_a, plan_b, seed_b, distance}], between_seed:{pooled, per_plan:[{plan, pairs, unknown, mean, min, max}]}, between_plan:{pooled, per_pair:[{plans:[a,b], pairs, unknown, mean, min, max}]}, difference}`; `mean`/`min`/`max` null when no known pair; `difference` = pooled between-plan mean minus pooled between-seed mean, null when either is null.
  - `statement`: "Compares melodic material only (transposition-tolerant fingerprints of the top lines); says nothing about quality or about originality against other music."
- **CLI** (`src/cli/studio/studio_analyze_seeds.cpp`):
  - Param `compare` (string, comma-separated paths, 1..7 entries). Each must be an MGL plan (`studio.usage.spec_format`, as `--spec`); a path equal to `--spec` or to another entry is `studio.usage.compare`; plans times N over 64 is `studio.usage.compare`; all checked before any realisation.
  - The first plan's songs are kept from the existing `realise` lambda (it already reads `envelope.score`); the other plans use the same `readLegacy` call. A read error is returned unchanged (today's I/O exit).
  - `j["distance_comparison"]` is set only when `compare` was given, after `spec`; nothing else in `j` changes.
  - Catalog: add `compare` to the closed `params` schema and `distance_comparison` (optional) to the output schema; one example `--compare {song}` is not added because it needs a second fixture name (the CLI test covers it).

## Files

| File | Change |
|------|--------|
| `include/midigenesis/analysis/seed_plan_distance.h`, `src/analysis/seed_plan_distance.cpp` (new) | `PlanSongs`, `seedPlanDistanceJson` |
| `src/cli/studio/studio_analyze_seeds.cpp` | `compare` param, checks, realisation of the other plans, result key, catalog |
| `tests/core_standalone/seed_plan_distance_check.cpp` (new) | modes `ac01`, `planted` |
| `tests/registry_report.cmake` | the two core tests |
| `tests/cli/studio/analyze_seeds/seed_plan_distance.cmake` (new), `tests/cli/CMakeLists.txt` | the CLI test |
| `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `tests/cli/studio/parity/parity-map.json` | regenerated for the new param |
| `docs/cli/README.md` line 3201 | row text gains `[--compare PLAN,...]` |

## Tests and planted faults

- `backlog.r8_036.ac01` (core, mode `ac01`, PASS `seed_plan_distance_check ac01: OK`): planted songs built in code. Plan A seeds 1..3 share one 12-note melody with one note changed per seed; plan B seeds 1..3 use a melody with no shared 4-step unit with A. Counts: 3 between-seed pairs per plan, 9 between-plan; every between-plan distance 1; every mean equals the mean of its pairs to 1e-12; difference > 0. A song with 3 notes gives an unknown pair, left out of the mean and counted in `unknown`. One seed gives between-seed mean null and difference null.
- `backlog.r8_036.ac01_cli` (CLI, PASS `seed_plan_distance ac01_cli: OK`): `studio analyze seeds --spec tests/fixtures/mgl/genres/pop.mgl --n 3 --compare tests/fixtures/mgl/genres/rock.mgl --json` on `midigenesis_ws`: pair counts 3, 3, 9; pooled means equal the mean of the listed known pairs to 1e-9; the result without `distance_comparison` equals the same run without `--compare`; refusals exit 2 for `--compare` naming the spec, the same plan twice, 8 other plans, and `--n 40` with one other plan (80 songs); a missing plan file exits 3.
- `backlog.r8_036.ac01_planted` (core, mode `planted`, PASS `seed_plan_distance_check planted: OK [(]5 rejected[)]`): (1) the report without `distance_comparison`, the passed MG-085/MG-667 state; (2) a same-plan pair counted as between-plan; (3) an unknown pair counted as distance 0; (4) a pooled mean that is not the mean of its pairs; (5) the difference with its sign flipped.
- Regression: `^(core\.r6_seed_variance|cli\.r6_studio_analyze_seeds|core\.r6_studio_catalog_|governance\.r6_cli_parity|governance\.interface_index|core\.diversity_descriptor_rule)`.

## Proposed splits

None (about 2.5 h). A GUI view would be a studio window slot split if wanted.

## Complexity Tracking

None.
