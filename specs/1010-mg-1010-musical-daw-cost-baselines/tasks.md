# Tasks: Musical, DAW and cost baselines (MG-1010)

**Input**: `specs/1010-mg-1010-musical-daw-cost-baselines/` (spec.md, plan.md, research.md, data-model.md,
contracts/musical-baseline-cli.md, quickstart.md)
**Tests**: requested (FR-011): a C++ self-test with planted dumps and a CTest driver over the five cases.

## Phase 1: Setup

- [X] T001 Create `tests/governance/r8/musical_baseline/cases.tsv` (`# schema mg.musical_cases/1`, header `case	preset	tempo	key`, rows lofi_hiphop 82 A:minor, pop 104 C:major, rnb 92 D:dorian, rock 128 E:minor, trap 140 F#:minor)
- [X] T002 [P] Create `tests/governance/r8/musical_baseline/status.tsv` (`# schema mg.f06b_status/1`, header `acceptance	status	detail	needs_review`; R8F06-AC04 measured musical_baseline.tsv; AC05 not evaluated (after the paid window, owner session with a real host); AC06 not evaluated (after X06 closeout; authorized RC1 spend and attempt summaries only); needs_review `yes` on every row, FR-014)

## Phase 2: User Story 1 - Musical baseline (P1) MVP

**Goal**: R8F06-AC04 record on development input. **Independent test**: self-test plus the five-case driver.

- [X] T003 [US1] Write planted self-test cases first in `tools/repo_check/checks/musical_baseline.cpp` (TempTree dumps): 100 BPM with 8 of 10 in scale vs 120 C:major → -16.667 and 0.800 with two named off-scale classes; drums on channel index 9 excluded and counted; no tempo event → `default (no tempo event)`; no pitched notes → `n/a`; two tempo events → tempo_changes 1; velocity-0 note-on ignored; unsupported mode → exit 2; duplicate case → exit 2; missing dump → `failed (unreadable dump)` and exit 1; no score column and the listener scope line present; byte-identical rerun
- [X] T004 [US1] Implement `musical-baseline` in `tools/repo_check/checks/musical_baseline.cpp` per contracts/musical-baseline-cli.md: case table parse (case unique, tempo > 0, `NOTE:mode` from the eight modes of FR-005, flat and sharp spellings), dump parse (meta 81 tempo, note_on vel > 0, ch 9 drums), never read meta 89 or text events (FR-013), record `mg.musical_baseline/1` with the FR-004 columns and header lines (build, binary_sha256, listener_scope), exits 0/1/2
- [X] T005 [US1] Write `tests/governance/r8/musical_baseline.cmake` (MODE record/test): remove stale outputs, generate each case with `generate --preset P --seed 2026 --tempo T --key K --out`, dump with `mg_oracle_smf --dump` into `<case>.json`, write identity (`--version --json`, file SHA-256), run the check; MODE=test records twice and compares bytes, checks five `measured` rows, no score/rank/grade header, listener scope line, status.tsv rows (AC05/AC06 `not evaluated`, all `needs_review yes`) and no checkout/work path
- [X] T006 [US1] Append to `tests/repo_check/batches/r8-g2.cmake`: `governance.r8_musical_baseline_selftest` (mg_add_repo_check, PASS regex `musical-baseline self-test: OK`) and `governance.r8_musical_baseline` (driver, TIMEOUT 900, LABELS governance); add the parity entry and MG-1010 to `tests/repo_check/parity/r8-g2.json`

## Phase 3: User Story 2 - DAW baseline staged (P2)

- [X] T007 [US2] Covered by T002's AC05 row and the T005 status check; no host run, no simulation (FR-009)

## Phase 4: User Story 3 - Cost baseline staged (P3)

- [X] T008 [US3] Covered by T002's AC06 row and the T005 status check; no RC1 or holdout read (FR-010)

## Phase 5: Polish

- [X] T009 Build through the build token; run the self-test from a copied binary; run `^governance\.r8_musical_baseline` and `^(governance|docs)\.` through the test token (no timing recorded); fix and tick

## Dependencies

T001, T002 → T005; T003 → T004 → T006 → T009. US2/US3 depend only on T002/T005.

## Parallel

T001 and T002 in parallel; T003/T004 (C++) in parallel with T005 (CMake) once the contract is fixed.

## Strategy

MVP is US1 (AC04). AC05 and AC06 stay `not evaluated` until their sessions; their tooling is a later feature.

## Phase 6: Convergence

- [X] T010 Record a missing dump as `failed (no dump: generation or reading failed)` distinct from `failed (unreadable dump)` in tools/repo_check/checks/musical_baseline.cpp, with self-test expectations updated, per US1/AC5 (partial)
