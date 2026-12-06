# Implementation Plan: Lab command surface for library-only capabilities

**Branch**: `feat/mg-695-743-album-dedup-lab` (MG-720, R6-011) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/720-mg-720-lab-command-surface-for-library-only-capabilitie/spec.md`

## Summary

Make eight library-only capabilities reachable from the studio CLI as experimental research commands
`midigenesis_ws studio lab <capability>`: `arm`, `plant`, `detect`, `rank`, `critic-ablation`, `critique-loop`, `qd`
and `retry`. A Qt-free mg_core facade (`include/midigenesis/evolution/lab_commands.h`,
`src/evolution/lab_commands.cpp`, namespace `mg::labcmd`; the name avoids the existing `evolution/lab.h`) turns each
request into the deterministic result JSON by calling the existing libraries only. A studio command file
(`src/cli/studio_lab.cpp`, mg_studio_cli) reads files, checks option values (usage errors exit 2), calls the facade,
maps its errors to the studio exit codes and writes `--out` files. No engine, metric or ranker changes.

## Technical Context

**Language/Version**: C++20; facade in mg_core (Qt-free), command rows in mg_studio_cli

**Primary Dependencies**: `evolution/comparative_benchmark.h` (MG-286 `generateArm`, `loadPromptSet`), `ai/ai.h`
(`compilePrompt`, `planWithFallback`, `requestFromPlan`), `generators` (`composeSong`, `findPreset`,
`findGenreProfile`, `profileRequest`), `midi` (`compositionToSmf` V3, `writeSmf`), `analysis/transform_suite.h`
(R6-018 `plantTransform`), `analysis/development_detector.h` (R6-016), `analysis/motif_search.h` (R6-019),
`analysis/ranking.h` (R6-010 `selectCandidates`), `evolution/critic_guided.h` (MG-281 `runCriticAblation`,
`critiqueGuidedSearch`), `orchestration/critique_iteration.h` (`iterateCritique`), `evolution/diversity_search.h`
(`diversitySearchCompositions`), `workspace/retry_policy.h` + `ai/fault_injection_provider.h` (retry runner over the
scripted fault-injection mock), studio registry (`cli/studio_core.h`)

**Storage**: none; files only where the person names them (`--out`, `--labels-out`)

**Testing**: two CLI CTest scripts `tests/cli/studio/lab/r6_studio_lab_commands.cmake` (`cli.r6_studio_lab_commands`)
and `tests/cli/studio/lab/r6_studio_lab_plant_detect_rank.cmake` (`cli.r6_studio_lab_plant_detect_rank`), registered
in `tests/cli/CMakeLists.txt` beside the analyze-seeds tests; plus the existing studio catalog, action-audit and
coverage-map governance tests after regeneration

**Target Platform**: Windows x64 Release (the CLI tests need the studio executables, so they are not in the core-only
build)

**Project Type**: CLI over library

**Performance Goals**: each test invocation under 10 s with the test budgets (critique budget 8, QD 24 evaluations)

**Constraints**: offline (zero outbound connections, no provider except the in-process scripted mock), 0 USD,
deterministic JSON (no wall time, no generated ids, no absolute paths in results), experimental (help text says
"experimental research command"), no `midigenesis` alias, no user-guide entry

**Scale/Scope**: 8 command rows; pool directories up to 200 candidate songs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: C++/CMake only, tests are CMake scripts |
| II Offline deterministic core | Pass: facade is pure mg_core code; the retry runner uses the in-process mock only; seeds explicit |
| III Modular | Pass: every capability is the existing library call; the CLI layer only parses and maps |
| IV MIDI correctness | Pass: SMF written through the shared V3 exporter, identical to `midigenesis generate` (SC-002) |
| V Test-first | Pass: the two named CLI tests are written before the rows |
| VI Honest measurement | Pass: `not_available` / `drift` instead of a pass; `missing_objectives` listed, never scored |
| VII Provenance | Pass: fixtures are the frozen R6-004 songs and a hand-written report-shaped fixture |

Post-design re-check: Pass.

## Design (contract: [contracts/lab-commands.md](contracts/lab-commands.md))

- **Facade** `mg::labcmd` (all functions return `Result<Json>` or a struct with the result JSON; error codes
  `lab.*`, listed in the contract):
  - `runArm(ArmRequest)`: A0-A3 through `bench::generateArm` with a `bench::Prompt{id, text, genreHint, tempoHint}`
    and `BenchConfig.critiqueBudget`; constraint set = the benchmark's own prompt compilation (exposed as
    `bench::constraintsForPrompt`, Round 1 grammars as the MG-286 report). P-text = the `midigenesis generate --prompt
    --seed` path: `ai::planWithFallback(nullptr, prompt, 1, seed)`, `ai::requestFromPlan`, `seed` set, `composeSong`,
    `compositionToSmf(V3)`; constraint set = `ai::compilePrompt(prompt)` (current grammars). P-hint = P-text plus
    `--tempo` = tempo hint and, when the genre hint names a preset (`gen::findPreset`), `--preset` = genre hint with
    the generate path's preset handling (sections, roles, strategy cleared; genre-profile metre). Result: constraint
    set, `midi_sha256`, `defaulted` (constraint fields the compiler left unset), the manifest with
    `engine_version` = `ws::kEngineVersion` (`midigenesis <MIDIGENESIS_VERSION>`) and the SMF bytes.
  - `replayA0(reportJson, promptSet, budget)`: every `A0` cell with status ok of an MG-286 report is regenerated
    with its prompt and seed; per cell `match` / `drift` (both sha256 named) / `prompt_missing`; outcome `match`
    when all match, else `drift`. A missing report file is decided in the CLI: outcome `not_available`, exit 0.
    The prompt set is loaded with `bench::loadPromptSet` in development mode, so a holdout set is refused (exit 5).
  - `plant(song, PlantRequest)`: `analysis::plantTransform`; result = simplified labels
    `[{type, track, bar, beat}]` from the label's occurrences plus the full label document.
  - `detect(song, detector, motif)`: motif = the `source.notes` of a planted-label document, or the top-voice notes
    of a track window (`--motif-track`, `--motif-bar`, `--motif-bars`); `development` = `detectDevelopments`, `motif`
    = `searchMotifAllVoices`; matches `[{track, voice, type, bar, beat, bar_last, span_ticks, score}]` with score =
    matched notes / motif notes, `threshold` = the fixed detector options, and the library report.
  - `rank(candidates, ranker, objectives)`: metrics by `analysis::computeSymbolicMetrics`; default objectives =
    `bench::fitnessMetrics()` with sense `more`, weight 1; `selectCandidates` with the ranker; result `ranking`
    (from `selectionJson`) and `missing_objectives` `[{id, objectives}]`.
  - `criticAblation(song, seed, budget, seeds)`: `runCriticAblation(song, offlineCritique(song), cfg, fitness)`,
    fitness = composite of `bench::fitnessMetrics()` over `computeSymbolicMetrics` (as the MG-286 refinement);
    `ablationToJson`.
  - `critiqueLoop(project, options, mode)`: `mode loop` = `orch::iterateCritique` on a snapshot built with
    `orch::CompositionState::create` (provider null) and `iterationResultToJson`; `mode a1` = the MG-281 A1
    refinement `critiqueGuidedSearch(c, critiqueToOperators(offlineCritique(c), c), budget, seed, fitness)` with the
    search-run summary (no composition).
  - `qd(song, method, evaluations, seed, grid)`: `diversitySearchCompositions` with the default descriptor metrics
    and grid [0,1]x[0,1] 4x4 unless given; `report.toJson()` without timing.
  - `retry(scriptJson, limits)`: the mock script format `mg.mock_script` v1 (the one `studio provider select mock:`
    reads): `ScriptedModelProvider` wrapped by `FaultInjectionProvider`; an in-memory workspace store, one session and
    task, `RequestJournal`, `RetryPolicy(limits)`, `runWithRetryPolicy`; result = per step {attempt_number,
    failure_class, action}, `requests_sent`, outcome `succeeded` | `exhausted` | `stopped`, `is_mock` true,
    `cost_usd` 0; attempt ids and times are never printed.
- **Studio rows** (`src/cli/studio_lab.cpp`, `addLabCommand(Registry&)` declared in `studio_core.h`, called after
  `addReproduceCommand`): `lab arm`, `lab plant`, `lab detect`, `lab rank`, `lab critic-ablation`,
  `lab critique-loop`, `lab qd`, `lab retry`; each summary starts with "experimental research command"; options added
  to the whitelist in `studio_core.cpp run()`; songs read with `ws::readLegacy(path, LegacyFormat::Mgl, compileSeed)`
  for `.mgl` (default compile seed 20261203, the R6-004 freeze), the legacy reader by extension for `.mid` and
  `.mgproj`; `lab plant --out` writes `.mgproj` (lossless, `saveProject` bytes) or `.mid` (SMF V3) by extension;
  every row's summary starts "experimental research command". Exit codes: unknown
  arm/transform/detector/ranker/method/mode or bad number -> `studio.usage.*` (2); unreadable file -> `studio.io.*`
  (3); song that does not parse/compile, refused planting, empty pool, invalid script -> `studio.validation.*` (5).
- **Catalog and audit**: coverage map `tests/cli/studio/audit/coverage-map.json` entry `lab` (R6-011) for each row;
  regenerate the action audit and `docs/lab/reference/cli/command-catalog.md`; the toolsafety census counts MCP tools
  and is unchanged (no MCP tool is added).

## Project Structure

```text
include/midigenesis/evolution/lab_commands.h        new (facade)
src/evolution/lab_commands.cpp                      new
include/midigenesis/evolution/comparative_benchmark.h  + constraintsForPrompt
src/evolution/comparative_benchmark.cpp             constraintsFor exposed (unchanged behaviour)
src/cli/studio_lab.cpp                              new (8 rows)
src/cli/studio_core.h / studio_core.cpp             addLabCommand declaration, option whitelist
src/cli/studio_commands.cpp                         addLabCommand call
src/CMakeLists.txt                                  new sources
tests/cli/studio/lab/r6_studio_lab_commands.cmake   new
tests/cli/studio/lab/r6_studio_lab_plant_detect_rank.cmake  new
tests/cli/studio/lab/fixtures/                      mg286-report-template.json, retry-script.json
tests/cli/CMakeLists.txt                            registration
tests/cli/studio/audit/coverage-map.json, audit golden, docs/lab/reference/cli/command-catalog.md  regenerated
```

## Complexity Tracking

None.
