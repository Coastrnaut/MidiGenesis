# Tasks: MG-632 Owner preference loop

**Input**: Design documents from `specs/632-mg-632-owner-preference-loop/` (plan.md, spec.md, research.md, data-model.md, contracts/listening-loop.md, quickstart.md)

**Tests**: Requested (constitution V, test-first): the red-phase log is recorded before implementation.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create the public headers with the contract API and empty implementations: include/midigenesis/analysis/preference_loop.h, src/analysis/preference_loop.cpp, include/midigenesis/orchestration/listening_import.h, src/orchestration/listening_import.cpp (stubs return `not_implemented` errors)
- [X] T002 [P] Create synthetic fixtures in tests/fixtures/listening_loop/: variants.json (4 variants `v1`..`v4`, tiny placeholder clips `clips/v1.mid`..`v4.mid` holding short original placeholder bytes written for this test (clips are copied, never parsed; no music, analysis C1)), key.json (`mg.listening.key/1`, 6 pairs + 2 repeats), sheet-blank.csv, sheet-synthetic.csv (provenance `synthetic-test`, hand-written choices with exactly 1 of 2 repeats consistent), sheet-bad-provenance.csv, sheet-other-package.csv, and README.md stating the ratings are synthetic and are not listening
- [X] T003 Register tests in tests/round5_listening.cmake (included once from tests/CMakeLists.txt) and the CLI source in src/CMakeLists.txt; dispatch `listen` in src/cli/main.cpp (one line each)

## Phase 2: Foundational (tests first)

- [X] T004 Write tests/core_standalone/preference_loop_check.cpp covering FR-001..FR-012 (planner balance for n = 2..32, adjacency, repeat gap, determinism, error table; key inside folder refusal writing nothing; folder contents; sheet parse/refusals/aliases; rank oracle vs independent fitBradleyTerry; weights sum to 1; consistency counts; synthetic labels; blank → no data; import refusals, code-path import, MG-506 order change, idempotency; read-only refusal; nothing musical changes)
- [X] T005 Build Release, run `ctest -R "preference_loop|listening_loop"` and save the failing output as .autonomy/evidence/MG-632/red-phase.log

## Phase 3: User Story 1 - Build a blind, balanced listening package (P1)

**Goal**: package folder + blank sheet + key outside the folder. **Independent test**: planner and file sections of T004; CLI `listen package` tests.

- [X] T006 [US1] Implement `planListeningPackage` in src/analysis/preference_loop.cpp: validation ("2..32 variants", "ids 1..128 bytes of [A-Za-z0-9._:@-]", unique, pairs distinct/known/no self, "pairs + repeats at most 200", "repeats <= pairs"), Euler orientation (|A-B| <= 1), seeded repeat choice with swapped sides, seeded shuffle with no adjacent same pair and repeat gap >= 2 (2000 re-draws, constructive fallback, else `pref.loop.repeats`), package id `lp-` + FNV-1a 64 hex
- [X] T007 [US1] Implement `loopKeyJson`/`parseLoopKey` (`mg.listening.key/1`, canonical; `pref.loop.key`) and `blankSheetCsv` in src/analysis/preference_loop.cpp
- [X] T008 [US1] Implement `writeListeningPackage` (key-inside check: absolute + weakly_canonical, element-wise case-insensitive comparison, tested with a mixed-case path, existing sheet/key refusal, clip checks "regular file 1 byte..512 MiB", copy with size verification, atomic key then sheet) in src/analysis/preference_loop.cpp
- [X] T009 [US1] Implement `midigenesis listen package` in src/cli/listen_cli.cpp (VARIANTS.json, relative clips resolved against its folder, exit codes 0/2/3/4/5)

## Phase 4: User Story 2 - Ratings entered in the sheet update the ranking (P1)

**Goal**: rank a filled sheet with weights, consistency and labels. **Independent test**: rank sections of T004; CLI blank vs synthetic sheet regex tests.

- [X] T010 [US2] Implement `parseListeningSheet` (BOM, CRLF, quotes, `#` lines, A/B/=/same case-insensitive, rows 1..N once, package id match, provenance `owner-run`|`synthetic-test` required when rated; `pref.loop.sheet`, `pref.loop.provenance`) and `syntheticSheetCsv` in src/analysis/preference_loop.cpp
- [X] T011 [US2] Implement `rankListeningSheet`, `loopResultJson` (`mg.listening.rank/1`) and `loopResultText` (consistency line always present, synthetic note, owner_listening yes/no) in src/analysis/preference_loop.cpp
- [X] T012 [US2] Implement `midigenesis listen rank` in src/cli/listen_cli.cpp

## Phase 5: User Story 3 - Owner ratings reach the variant ranking (P2)

**Goal**: owner-run sheet → MG-504 choices → MG-506 ranking. **Independent test**: import section of T004.

- [X] T013 [US3] Implement `importListeningSheet` in src/orchestration/listening_import.cpp (person actor, `owner-run` only, rated rows only, validate all candidates of one task before writing, reason `blind listening <id> trial <n>`, skip active duplicates, `orch.listening.*` errors)

## Phase 6: Polish & verification

- [X] T014 [P] Write docs/guides/listening-loop.md (workflow, sheet format, consistency meaning, key placement, synthetic rule, limits)
- [X] T015 Build Release and Qt-free core (windows-msvc-core-release, -j 16); /W4 /WX clean
- [X] T016 Run targeted tests (Release + core-release) and regressions (`core.preference`, `core.variant_ranking`, `core.pairwise_judge`, `cli.`, `album`, `workspace`, `^(governance|docs)\.`, `research`) with logs in .autonomy/evidence/MG-632/
- [X] T017 Record the CLI acceptance demonstration (blank vs synthetic sheet, package into the build tree, key-inside refusal) in .autonomy/evidence/MG-632/cli-demo.log and an evidence README.md with source revision

## Optional real validation (owner, not part of this feature's pass)

- The owner renders real variants, builds a package into `out/`, listens, fills the sheet with provenance `owner-run`, ranks it and (optionally) imports it into a song. Human-only; nothing here performs or simulates it.

## Requirement → test map

| Requirement | Test |
|---|---|
| FR-001, FR-002, SC-005, NFR-002 | T004 planner section; `cli.listen_package` |
| FR-003, SC-003, FR-012, NFR-004 | T004 files section; `cli.listen_package_key_inside` |
| FR-004, FR-005 | T004 sheet section; `cli.listen_rank_other_package`, `cli.listen_rank_bad_provenance` |
| FR-006, FR-007, SC-001, SC-002 | T004 rank oracle; `cli.listen_rank_blank`, `cli.listen_rank_synthetic`, `cli.listen_rank_json` |
| FR-008, SC-004, NFR-008 | T004 labels + import refusal; synthetic note regex |
| FR-009, NFR-005, NFR-006 | T004 import section |
| FR-010 | CLI tests |
| FR-011 | T016 regressions |
| NFR-001 | core-only build/test (no Qt, no network linked) |

## Dependencies & Execution Order

Setup (T001-T003) → T004-T005 red phase → US1 (T006-T009) → US2 (T010-T012, needs T007) → US3 (T013, needs T010)
→ Polish. T002 and T014 can run in parallel with code tasks.

## Implementation Strategy

MVP = US1 + US2 (the EP-11 acceptance); US3 connects to the song workspace.

## Phase 7: Convergence

- [X] T018 Assert in tests/core_standalone/preference_loop_check.cpp that ranking the in-memory owner-run code-path sheet reports ownerListening true, synthetic false, the "local user comparisons" data label and the owner note (never written to disk) per FR-008 (partial)
