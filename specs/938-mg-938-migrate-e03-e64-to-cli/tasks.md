# Tasks: Migrate E03 and E64 to the CLI with equivalence proofs (MG-938)

**Input**: Design documents from `specs/938-mg-938-migrate-e03-e64-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md (J1-J7), data-model.md, contracts/entry-e03.md, contracts/entry-e64.md
**Gate before Phase 2**: MG-907, MG-909 and the M1 entry common code (tools/evidence/entries/entry.cpp, recorded.cpp)
are on main and merged into the branch (`git log main --oneline`, then `git merge main` in one go and reconfigure).
**Tests**: required by the spec (FR-012, FR-015, FR-017).

## Phase 1: Setup

- [X] T001 Merge main into feat/mg-938-939-migration-wave3 once MG-907/MG-909 and the M1 entry files are on main; reconfigure `cmake --preset windows-msvc-ninja` and build `agent-ninja-release` through the build token
- [X] T002 Record the oracle: the merge-base sha before the first script rewrite; export it with `mg_evidence equiv export --old-rev <sha> --out <build>/oracle --path scripts/experiments` and note the sha in docs/lab/engineering/rounds/round7/equivalence/e03.md and e64.md
- [X] T003 Create tests/evidence/entries/m3/ (CMakeLists include equiv_m3.cmake, test_m3.cpp skeleton shared with MG-939) and one include line in the tests CMake that registers M3 tests (research J7)

## Phase 2: Foundational

- [X] T004 Add e03.cpp and e64.cpp to tools/evidence/CMakeLists.txt and one registration line each in the entry table of tools/evidence/entries/entry.cpp
- [X] T005 Add a Python-compatible `round(x, ndigits)` helper (decimal-correct, half-even on the exact binary value) to the entry common code if no shared one exists, with tests against Python values for ndigits 6 and 9 in tests/evidence/entries/m3/test_m3.cpp
- [X] T006 Capture real studio outputs on D/S inputs for the condition-9 fixtures: `plan set` (swing, velocity with and without drums, tension cross), `export --format mid`, `smf dump --notes`, `metrics card --all`, `analyze --all`, `export --format mgproj`, `smf write --like`, `lab perturb` (each kind), with a sha256 manifest in tests/evidence/entries/m3/captures/

## Phase 3: User Story 1 - E03 step list and analysis (P1)

**Goal**: E03 runs as a step list; the C++ analysis gives the old record. **Independent test**: `research.r7_equiv_e03`.

- [X] T007 [US1] Implement E03 constants table and `describe` (SONGS, SEEDS, SONG_DIR, GRID, PARAMS, CROSS, THRESHOLD, ALPHA, DEAD_ZONE_UPHELD, SWING_PROBE, DRUM_PROBE, DRUM_CHANNEL, RAW_TABLE_NOT_REPRESENTABLE; overridable SONGS, SEEDS, PARAMS, CROSS) in tools/evidence/entries/e03.cpp
- [X] T008 [US1] Implement E03 cell reconstruction from steps.json and recorded files (catalog, plan_set `probe_track`, export status, smf dump notes/ppq/track names/input.sha256) with the recorded-input refusals in tools/evidence/entries/e03.cpp
- [X] T009 [US1] Implement E03 measures (density, energy, velocity on channel 9, swing on E03_SWING, TENSION components and the MG-673 index) in tools/evidence/entries/e03.cpp
- [X] T010 [US1] Implement unit rows (Spearman, round 9, undefined, dead zones, pairs), per-song.json, coverage and not_estimable forms, decide() (Wilcoxon or sign test under fallback, intersection-union p, bootstrap median rows, permutation secondaries, MDE search cached per n with bound 5.0 and its note, RT-C16-2, interaction coefficient, outcome and reason texts) in tools/evidence/entries/e03.cpp
- [X] T011 [US1] Rewrite scripts/experiments/e03/analysis.py as a 50-120 line step list: catalog, per song/param/level `plan set --probe`, per seed the old export call, `smf dump --notes` for observed cells, keep_song, steps.json, `mg_evidence entry analyze --entry E03`
- [X] T012 [US1] Point tests/r6/e03/test_e03.py at the exported oracle (load path only, no assertion change)
- [X] T013 [P] [US1] New tests in tests/evidence/entries/m3/test_m3.cpp: describe census, refusals (5 reasons), call-log extra and reordered call cases (FR-008, SC-003), overrides refused in registered mode and rejected by the result check, ENERGY on non-R6-004 fixtures pinned test, measures and probe flag from captures, key presence for the contract keys
- [X] T014 [US1] Equivalence step in tests/evidence/entries/m3/equiv_m3.cmake: old (bounded planted copy of the oracle) vs new on D (MG-894 ENERGY fixture, 2 dev genre plans) and S (seed 7 synthetic plans), 2 non-registered seeds, 3 levels, comparing every plan.mgl from `plan set` byte for byte with the old edit (FR-002); plus planted crash (technical failure), no export (not_estimable) and missing predecessor (not_run); register `research.r7_equiv_e03`

## Phase 4: User Story 2 - E64 step list and analysis (P1)

**Goal**: E64 runs as a step list; the C++ analysis gives the old record. **Independent test**: `research.r7_equiv_e64`.

- [X] T015 [US2] Implement E64 constants and `describe` (SONGS, SEED, SONG_DIR, DRUM_CHANNEL, CARD_INPUT, KINDS; overridable SONGS, KINDS) in tools/evidence/entries/e64.cpp
- [X] T016 [US2] Implement `entry step --entry E64 --step perturbations` (card inputs with the CARD_INPUT regex over formula, scope, unknown_when; perturbations.json byte-identical; prints sha256) and `--step writer --song S` in tools/evidence/entries/e64.cpp
- [X] T017 [US2] Implement E64 analysis (null cells, moved per crossing, format loss, writer movers, perturbation cells with notes_changed and changes, graded rows, unexpected movers, cells.json, primary, coverage, outcome) in tools/evidence/entries/e64.cpp
- [X] T018 [US2] Rewrite scripts/experiments/e64/analysis.py as a step list: catalog, cards, perturbations step, per song the old chain, identity via `smf dump --notes` + `smf write --like`, writer step, nine `lab perturb` cells with old file names, analyze calls, steps.json, `entry analyze --entry E64`
- [X] T019 [US2] Point tests/r6/e64/test_e64.py at the exported oracle (load path only)
- [X] T020 [P] [US2] New tests in tests/evidence/entries/m3/test_m3.cpp: describe census, refusals, call-log extra and reordered call cases, overrides, card-input rule written before the arms (pinned), not_applicable perturbation on a drum-only song, no analyze/export coverage, key presence
- [X] T021 [US2] Equivalence step for E64 on S (synthetic plans from seeds 7 and 11, 2 songs) and P (planted SMF-to-SMF move, writer move, crash), comparing the identity and perturbation files byte for byte (FR-005); register `research.r7_equiv_e64`

## Phase 5: User Story 3 - Evidence for research (P2)

- [X] T022 [US3] Write docs/lab/engineering/rounds/round7/equivalence/e03.md: oracle sha, inputs and classes, per-field verdicts from `mg_evidence equiv`, failure-path records, constants census, code-identity fields, proposed path-map rows (no S estimates)
- [X] T023 [US3] Write docs/lab/engineering/rounds/round7/equivalence/e64.md with the same sections
- [X] T024 [US3] Run `freeze --check` and confirm entry text, claim-table rules, registry, decision rules and pre-run rows are byte-unchanged

## Phase 6: Polish

- [X] T025 Source check: both scripts 50-120 lines, no statistics/MIDI/plan-edit functions (planted case fails the check) in tests/evidence/entries/m3/
- [X] T026 `git merge main`, one full Release ctest through the token (-j 8 --timeout 900), `ctest -R "^(governance|docs)\."`, checklists 0 unchecked

## Dependencies

- T001-T003 after the predecessor gate; T004-T006 before stories; US1 and US2 independent after Phase 2 (both edit
  test_m3.cpp, so T013 and T020 serialize); US3 after US1 and US2; Phase 6 last.

## Parallel examples

- T013 alongside T011-T012 (different files); T015-T017 alongside T007-T010 (e64.cpp vs e03.cpp).

## Implementation strategy

- MVP: US1 (E03, a primary). Then US2, then the reports. Commit after each task.

## Analysis (2026-12-07)

- /speckit-analyze: 17/17 FR and 5/5 SC covered after 2 medium fixes (call-log extra/reordered cases added to T013
  and T020 for FR-008/SC-003; byte comparison of edited plans and written SMFs added to T014 and T021 for FR-002/FR-005);
  0 critical/high; no constitution conflict.

## Added 2026-12-07 (lead rule, no silent defaults)

- [X] T027 Every studio key read in the entry .cpp files and step lists is required (no defaults, no dropped rows); a
  missing required key gives a technical failure with exit 5 naming key and file (fix-and-rerun in a run of record, never an
  exclusion); optional keys keep the old default exactly; one planted missing-key case per entry in
  tests/evidence/entries/m3/test_m3.cpp (FR-018)
- [X] T029 Inventory every silent default in the old scripts of this feature (`.get(..., default)`, `or {}`, `or []`,
  `or None`); class each key from the product emitter (required: written on every path; optional: src file:line of the
  omitting path and condition); add optional keys with citations to the contract and list every default with its class
  in the equivalence reports (condition 10, FR-018)

## Implementation notes (2026-12-07, /speckit-implement)

- Oracle: dfef02cdba6669f8ec4c95bb63091f7e72e209f5 (merge-base before the rewrite), exported by the CTest fixtures
  `evidence.r7_oracle_e03` / `evidence.r7_oracle_e64` (tests/evidence/entries/m3/CMakeLists.txt).
- T003/T013/T020 divergence: the M3 tests are one Python harness, tests/evidence/entries/m3/equiv_m3.py (`--entry EXX`,
  the E59 model), registered from tests/evidence/entries/m3/CMakeLists.txt, instead of equiv_m3.cmake plus test_m3.cpp;
  it holds the census, refusals, call-log, overrides, key-presence and planted missing-key cases listed for test_m3.cpp.
- T005: the shared Python-compatible helpers of the entry common code (pyRound, pyDumps) are reused; byte-identical
  per-song.json on S covers rounding to 9 digits.
- T006: captures live in tests/evidence/entries/m3/real/ with manifest.json (`-text` in .gitattributes).
- T014: the not_run path for a missing predecessor is the runner's, unchanged by this feature (runner tests).
- T016: `entry step` is implemented in tools/evidence/entries/m3step.cpp (dispatching to e64.cpp), so entry.cpp gets one
  registration line; common readers in m3common.cpp.
- T011 lead decision (reversible): plan.mgl is saved from the `plan set` output with write_text (CRLF on Windows) as the
  old edit was, so export argv and kept plans stay identical.
- Order constants PARAM_ORDER and KIND_ORDER added (not overridable) because mg::Json objects are sorted maps.
- T024: `python -I scripts/experiments/freeze.py --check` -> `frozen: OK`; registration files byte-unchanged
  (`git diff main...HEAD` empty for frozen.json, multiplicity_registry.json, experiments-r6.md, paper/deviations.md).
- Results: `r7_equiv_e03: OK (69 checks)`, `r7_equiv_e64: OK (61 checks)` (direct runs on the slot build).

## Phase 7: Convergence

- [X] T030 Add the fifth recorded-input refusal case (`recorded.unlisted`: file present, listing row removed) to the shared planted cases in tests/evidence/entries/m3/equiv_m3.py per SC-003 (partial)
- [X] T031 Run the final targeted tests after `git merge main` (feature tests, `^(governance|docs)\.`, the touched tests/evidence and tests/r6 areas) per T026 and the lead's targeted-test rule (cycle-time rule 2) (partial)

- Converge follow-up (2026-12-07): `recorded.unlisted` case added; harness runs on the slot build: r7_equiv_e03 OK (91 checks), r7_equiv_e64 OK (83), r7_equiv_e01 OK (82), r7_equiv_e07 OK (80).

- Final tests (2026-12-07, after the merge of main at 0c9fdf56a and the harness split f0b876384; slot build rc=0, test
  pool, --timeout 1200): (a) `^(research\.r7_equiv_e(03|64|01|07|44)|evidence\.r7_oracle_e(03|64|01|07|44)|research\.r6_e(03|64|01|07|44))$`
  15/15 passed; (b) `^(governance|docs)\.` 339/340, the one failure governance.r6_pin_manifest (the m3/real captures are
  unlisted; the lead regenerates the pins manifest at merge); (c) `^evidence\.|^research\.r7_` 35/35 passed.
  Checklists 0 unchecked. Lead decision: the harness follows the M1/M2 layout (tests/r6/<entry>/test_<entry>_entry.py,
  shared helpers in tests/r6/runner/entry_m3.py; equiv_m3.py removed); a full Release ctest is replaced by the targeted
  tests (cycle-time rule 2). The merge unified `entry step`: the MG-931 shared command hands E64 and E44 to m3step.cpp.
