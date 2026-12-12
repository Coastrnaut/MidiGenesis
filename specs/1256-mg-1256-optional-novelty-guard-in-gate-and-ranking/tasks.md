# Tasks: Optional novelty guard in gate and ranking (MG-1256)

**Input**: Design documents from `specs/1256-mg-1256-optional-novelty-guard-in-gate-and-ranking/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/novelty-guard.md

**Tests**: requested (AC names the studio result; planted pool and guard-off planted failure).

## Phase 1: Setup

- [ ] T001 Register `core.r8_auto_novelty_guard` (tests/r6/autonomy/select/novelty_guard_check.cpp, pass `r8_auto_novelty_guard_check: OK`) in tests/core/CMakeLists.txt and `cli.r8_auto_novelty_guard` (cmake -P tests/r6/autonomy/cli/auto_novelty_guard.cmake, pass `r8_auto_novelty_guard: OK`) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add `bool noveltyGuard = false` to `ArchiveSettings` (JSON key `novelty_guard` only when true) and `std::optional<double> novelty; bool noveltyDecided = false;` to `ArchiveEntry` (JSON keys `novelty`, `novelty_decided` only when the guard is on) in include/midigenesis/orchestration/autonomy_select.h and src/orchestration/autonomy/autonomy_select.cpp

## Phase 3: User Story 1 - Novelty breaks a tie between equally satisfying candidates (P1)

**Goal**: guard on stages the novel equal-objective candidate (`better_novelty`); guard off keeps the current song.
**Independent test**: `core.r8_auto_novelty_guard`.

- [ ] T003 [US1] In src/orchestration/autonomy/autonomy_select.cpp compute novelty per candidate (cached by revision) from `analysis::computeDevelopmentDescriptors(score)` id `development.novelty_ratio` (unknown -> nullopt) when the guard is on; insert "novelty desc, known first" after `compareObjective` and before the incumbent tie-break; set `noveltyDecided` per FR-004 (an equal-objective candidate ordered behind with a different novelty)
- [ ] T004 [US1] In `ArchiveSelector::select` (same file) with the guard on, stage the archive best when it is a pool candidate with an equal loop objective and strictly higher known novelty than the current song (current unknown counts lower), reason `better_novelty`; header comment in include/midigenesis/orchestration/autonomy_select.h
- [ ] T005 [US1] tests/r6/autonomy/select/novelty_guard_check.cpp: from select_common.h build the current song and a pool candidate with equal hand-set checks (same satisfied/total/distance), the pool one with higher `development.novelty_ratio` (planted: current song's melody made repetitive), assert guard-on pick 0 with reason `better_novelty`, entry novelty values present and the staged entry `novelty_decided` true; planted failure: the guard-off run keeps the current song (`not_better`) with no novelty keys in the archive JSON (detected); a pool candidate with one more satisfied check but lower novelty still wins with reason `better` (novelty never outranks checks)

## Phase 4: User Story 2 - The studio auto result lists novelty per kept candidate (P1)

**Goal**: `studio auto run --novelty-guard on|off` reports `archive`, `novelty_guard`, `selection_decided_by_novelty`.
**Independent test**: `cli.r8_auto_novelty_guard`.

- [ ] T006 [US2] In src/cli/studio/studio_auto.cpp parse `novelty_guard` ("on" | "off", else exit 2 `studio.usage.novelty_guard` before anything is written), construct the archive selector with `ArchiveSettings{noveltyGuard}`, and when the flag is given add `novelty_guard`, `archive` (rows: revision, satisfied, hard_total, chebyshev, novelty|null, novelty_decided from `archive.lastReport().entries`; empty for other arms) and `selection_decided_by_novelty` (a select step with reason `better_novelty`) to the result; add the param to kRunParams and the keys to kRunOutput
- [ ] T007 [US2] tests/r6/autonomy/cli/auto_novelty_guard.cmake: offline frozen song `${FIXTURES}/r6/main/songs/main-01.mgl`, `--novelty-guard on` (exit 0, archive rows with `novelty` key and boolean `novelty_decided`, `novelty_guard` on), absent (no archive key), `maybe` (exit 2 `studio.usage.novelty_guard`)

## Phase 5: Polish

- [ ] T008 Build Release (build token) and run `core.r8_auto_novelty_guard`, `cli.r8_auto_novelty_guard`, `core.r6_auto_select_*`, `cli.r6_auto_*`, `core.r6_auto_loop*`; record in specs/1256-mg-1256-optional-novelty-guard-in-gate-and-ranking/evidence.md

## Dependencies

T001; T002 -> T003 -> T004 -> T005; T006 needs T002..T004; T007 needs T006; T008 last.

## Parallel opportunities

T006/T007 (CLI files) can be written beside T005 (core check) once T004 is done.

## Implementation strategy

MVP = US1 (library guard); US2 exposes it in the studio result.
