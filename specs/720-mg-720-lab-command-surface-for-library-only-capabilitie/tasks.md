# Tasks: Lab command surface for library-only capabilities (MG-720, R6-011)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/lab-commands.md](contracts/lab-commands.md), [quickstart.md](quickstart.md)

**Tests**: requested (test-first): `cli.r6_studio_lab_commands` (US1, US3) and `cli.r6_studio_lab_plant_detect_rank`
(US2).

Format: `- [ ] Tnnn [P] [USn] description with file path`.

## Phase 1: Setup

- [x] T001 Add `src/evolution/lab_commands.cpp` and `src/cli/studio_lab.cpp` to the source lists in src/CMakeLists.txt (mg_core and mg_studio_cli) and re-run `cmake --preset windows-msvc-ninja`
- [x] T002 [P] Add the test fixtures tests/cli/studio/lab/fixtures/mg286-report-template.json (MG-286 report shape: `cells` with two A0 cells, prompt ids of the tuning set, seeds, `midiSha256` placeholder `@A0_SHA@` in one cell and 64 zeros in the other) and tests/cli/studio/lab/fixtures/retry-script.json (`mg.mock_script` v1: authored replies plus a fault schedule with a retryable failure on call 1)

## Phase 2: Foundational (blocking)

- [x] T003 Declare the facade in include/midigenesis/evolution/lab_commands.h (namespace `mg::labcmd`): request structs and `runArm`, `replayA0`, `plant`, `detect`, `rank`, `criticAblation`, `critiqueLoop`, `qd`, `retry`, error codes `lab.arm`, `lab.report`, `lab.prompts`, `lab.motif`, `lab.pool`, `lab.script` (library codes passed through); no Qt, no I/O
- [x] T004 Expose the benchmark prompt compilation as `bench::constraintsForPrompt(const Prompt&)` in include/midigenesis/evolution/comparative_benchmark.h and src/evolution/comparative_benchmark.cpp (behaviour unchanged)
- [x] T005 Declare `addLabCommand(Registry&)` in src/cli/studio_core.h, call it after `addReproduceCommand` in src/cli/studio_commands.cpp, and whitelist the lab options (arm, prompt, prompt-id, tempo-hint, genre-hint, budget, replay, prompts, transform, level, song-id, compile-seed, labels-out, detector, labels, motif-track, motif-bar, motif-bars, pool, ranker, objectives, seeds, mode, rounds, method, evaluations, script, automatic, max) in src/cli/studio_core.cpp

## Phase 3: User Story 1 - offline benchmark arms (P1)

Independent test: `cli.r6_studio_lab_commands` arm part: A0-A3 twice identical; P-text/P-hint bytes equal `midigenesis generate`; replay match/drift/not_available; unknown arm exits 2.

- [x] T006 [US1] Write the test first: tests/cli/studio/lab/r6_studio_lab_commands.cmake (arm section): each of A0, A1, A2, A3 run twice with `--json` (fixed prompt, seed, `--budget 8`), outputs byte-identical and carrying `constraint_set`, `defaulted`, `midi_sha256`, `manifest.engine_version`; P-text and P-hint (`--tempo-hint 92 --genre-hint <a preset name>`) `--out` bytes equal `midigenesis generate --prompt --seed [--tempo --preset] --out`; replay: template filled with the A0 sha -> `match` cell and `drift` cell; missing report -> `not_available` exit 0; `--arm Z9` exits 2; register in tests/cli/CMakeLists.txt next to the analyze-seeds tests
- [x] T007 [US1] Implement `runArm` in src/evolution/lab_commands.cpp: A0-A3 via `bench::generateArm` (Prompt{id, text, genreHint, tempoHint}, `BenchConfig.critiqueBudget`), constraint set from `constraintsForPrompt`, grammar "round1"; P-text/P-hint via `ai::planWithFallback(nullptr, prompt, 1, seed)` -> `ai::requestFromPlan` -> preset override when the genre hint names a preset (sections, roles, strategy cleared; genre-profile metre) -> tempo override -> seed -> `gen::composeSong` -> SMF V3 bytes, constraint set from `ai::compilePrompt(prompt)`, grammar "current"; `defaulted` = unset genre/tempo/key/meter; manifest `engine_version` = `ws::kEngineVersion`
- [x] T008 [US1] Implement `replayA0` in src/evolution/lab_commands.cpp: cells with arm A0 and status ok, prompt by id (else `prompt_missing`), regenerate A0, per-cell status and counts; outcome `match` only when every cell matches
- [x] T009 [US1] Implement the `lab arm` row in src/cli/studio_lab.cpp: option checks (arm name, seed, budget 1..10000, tempo hint number) -> exit 2; `--out` written; `--replay` with missing file -> `not_available`; prompt set loaded with `bench::loadPromptSet(..., Development)` (holdout refused -> 5); summary starts "experimental research command"

## Phase 4: User Story 2 - plant, detect, rank (P1)

Independent test: `cli.r6_studio_lab_plant_detect_rank`.

- [x] T010 [US2] Write the test first: tests/cli/studio/lab/r6_studio_lab_plant_detect_rank.cmake: plant transpose L2 on tests/fixtures/r6/main/songs/main-01.mgl twice (JSON and `--out planted.mgproj` bytes identical, labels {type, track, bar, beat}); detect `--detector motif --labels` on the planted output finds a match on the labelled track at the labelled bar, twice identical; `--detector development` prints matches and threshold; rank a pool dir of three copied R6-004 songs with each of pareto, composite, chebyshev, sweep twice identical with `ranking` and `missing_objectives`; unknown transform, detector, ranker exit 2; level 9 exits 2; missing song exits 3; empty pool exits 5; register in tests/cli/CMakeLists.txt
- [x] T011 [US2] Implement `plant` in src/evolution/lab_commands.cpp: `analysis::plantTransform`, labels from the label document's occurrences, output song sha256
- [x] T012 [US2] Implement `detect` in src/evolution/lab_commands.cpp: motif from label `source.notes` or a track window's top voice (highest note per onset); `searchMotifAllVoices` (motif) or `detectDevelopments` (development); matches with score = matched / motif notes; threshold = `DevelopmentOptions` fields
- [x] T013 [US2] Implement `rank` in src/evolution/lab_commands.cpp: objectives default `bench::fitnessMetrics()` sense more weight 1 or parsed `id[:more|less][:weight]`; `computeSymbolicMetrics` per candidate; `selectCandidates`; `ranking` from `selectionJson`; `missing_objectives`
- [x] T014 [US2] Implement the `lab plant`, `lab detect`, `lab rank` rows in src/cli/studio_lab.cpp (songs read by extension .mgl/.mid/.mgproj, MGL compile seed 20261203 default, `.mgl` files of the pool in name order, `--out` `.mgproj` or `.mid` by extension, `--labels-out` JSON; summaries start "experimental research command")

## Phase 5: User Story 3 - critic ablation, critique loop, QD, retry (P2)

Independent test: `cli.r6_studio_lab_commands` capability part.

- [x] T015 [US3] Extend tests/cli/studio/lab/r6_studio_lab_commands.cmake: critic-ablation, critique-loop (`loop` and `a1`), qd and retry each run twice byte-identical; retry result `is_mock` true, `cost_usd` 0 and a `retry_now` step; unknown mode/method exits 2; invalid script exits 5
- [x] T016 [US3] Implement `criticAblation`, `critiqueLoop`, `qd`, `retry` in src/evolution/lab_commands.cpp (fitness = composite over `bench::fitnessMetrics()`; loop snapshot via `orch::CompositionState::create`, provider null; QD grid [0,1]^2 4x4; retry over `ScriptedModelProvider` + `FaultInjectionProvider`, in-memory store, one session and task, deterministic fields only)
- [x] T017 [US3] Implement the four rows in src/cli/studio_lab.cpp (summaries start "experimental research command", FR-010)

## Phase 6: Polish

- [x] T018 Add coverage-map entries for the 8 rows in tests/cli/studio/audit/coverage-map.json (`lab` R6-011) and regenerate the action audit (`studio_action_audit.cmake MODE=write`)
- [x] T019 Regenerate docs/lab/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs ... --write`) and any other generated studio catalog; confirm the toolsafety census is unchanged and no pins-manifest rule is needed
- [x] T020 Build Release, run `ctest -R "cli\.r6_studio_lab_|studio|catalog|audit"`, write local evidence .autonomy/evidence/MG-720/evidence.txt (FR-014), update quickstart.md if commands changed

## Dependencies

Setup -> Foundational -> US1, US2, US3 (independent of each other; all edit src/evolution/lab_commands.cpp and src/cli/studio_lab.cpp, so run in sequence) -> Polish.

## Parallel examples

T002 beside T001; within a story the test task (cmake script) and the facade task touch different files.

## Implementation strategy

MVP = US1 (arms, the most requested capability), then US2, then US3; Polish regenerates the catalog and audit once.

## Implementation notes

- T002: the retry tests reuse the provider mock scripts tests/cli/studio/provider/fixtures/ok.mock.json and ratelimited.mock.json instead of a new retry-script.json; the rate-limited run checks the retry steps carry `attempt_number` (the retry_now decision is in the step list).
- T004: `bench::offlineFitness` is exposed beside `constraintsForPrompt` (behaviour unchanged) so the lab fitness equals the benchmark fitness.
- T007/T008: A-arm `midi_sha256` is the benchmark cell hash (SMF V1 export, the MG-286 basis) so replay compares like with like; `smf_sha256` adds the V3 bytes hash and `midi_hash_basis` names the basis. P-arms use the V3 hash for both.
- T018: no coverage-map edit was needed; the action audit resolves the `studio lab ...` spans to the new rows (281 rows, 0 defects).
- T019: every array field in the lab output schemas carries an item schema (the catalog sufficiency check needs it); toolsafety census unchanged (no MCP tool added); no new hash-bearing committed file, so no pins-manifest rule.
- T020: evidence stays local in .autonomy/evidence/MG-720/evidence.txt (gitignored).
