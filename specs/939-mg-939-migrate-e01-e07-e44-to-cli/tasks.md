# Tasks: Migrate E01, E07 and E44 to the CLI with equivalence proofs (MG-939)

**Input**: Design documents from `specs/939-mg-939-migrate-e01-e07-e44-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md (K1-K7), data-model.md, contracts/entries-e01-e07-e44.md
**Gate before Phase 2**: MG-907, MG-909 and the M1 entry common code on main and merged (shared with MG-938 T001).
**Tests**: required by the spec (FR-012, FR-015, FR-017). Shares tests/evidence/entries/m3/ with MG-938 (J7).

## Phase 1: Setup

- [X] T001 Reuse MG-938 T001-T003 (merge, reconfigure, oracle sha, M3 test folder); note the oracle sha in docs/lab/engineering/rounds/round7/equivalence/e01.md, e07.md and e44.md
- [X] T002 Check whether a C++ corpus selection command (G6, MG-913) is on main; record the choice of research K5 in each step list's comment and in the e07/e44 reports

## Phase 2: Foundational

- [X] T003 Add e01.cpp, e07.cpp and e44.cpp to tools/evidence/CMakeLists.txt and one registration line each in tools/evidence/entries/entry.cpp
- [X] T004 Capture real studio outputs on D inputs for condition 9: `snapshot --out .mid` (output.sha256), `smf diff --what events` (identical and different), `reproduce` (build), `metrics --seeds`, `export --format package`, `smf diff --what notes --drop-report`, `validity matrix --engine-family` (each family) and without the option, with a sha256 manifest in tests/evidence/entries/m3/captures/

## Phase 3: User Story 1 - E01 (P1)

**Independent test**: `research.r7_equiv_e01`.

- [X] T005 [US1] Implement E01 constants and `describe` (ENGINE_DIRS, SONGS, SONG_IDS, N_SEEDS, COMMANDS, ARMS, DECISIVE, PERTURBATIONS; overridable ENGINE_DIRS, SONG_IDS, N_SEEDS) in tools/evidence/entries/e01.cpp
- [X] T006 [US1] Implement E01 analysis from steps.json and recorded files: realisation status rules (timeout, crash exit 1 or non-zero without envelope excluded; refused; observed), hash tables with build-label headers, mismatch rows from `smf diff` (engine = first_difference.track_name), rates, by-engine counts, RT-C20-1, metric identity, outcome and reason text, writing hashes-<config>.tsv and mismatches.json in tools/evidence/entries/e01.cpp
- [X] T007 [US1] Rewrite scripts/experiments/e01/analysis.py as a step list (binaries and catalog checks, labels, four arms, five perturbations with env/cwd/spaced copy, one `smf diff --what events` per compared pair, metrics calls, steps.json, `entry analyze --entry E01`)
- [X] T008 [US1] Point tests/r6/e01/test_e01.py at the exported oracle (load path only)
- [X] T009 [P] [US1] Tests in tests/evidence/entries/m3/test_m3.cpp: describe census, refusals, call-log extra and reordered call cases (FR-008, SC-003), overrides, snapshot output.sha256 equals the file sha256 (pinned), identity census across runs and configurations (pinned), key presence
- [X] T010 [US1] Equivalence step in tests/evidence/entries/m3/equiv_m3.cmake: D (one engine dir, 2 dev songs under main-NN names, 1 seed), P (planted core-release difference, crash), not_estimable (no core-release binaries), not_run (missing predecessor), class I (R6-004 snapshot hashes only); register `research.r7_equiv_e01`

## Phase 4: User Story 2 - E07 (P1)

**Independent test**: `research.r7_equiv_e07`.

- [X] T011 [US2] Implement E07 constants and `describe` (ENGINE_DIRS, SONGS, SONG_IDS, SEED, COMMANDS, X8, DEVIATIONS, RT_C19_2_REASON; overridable ENGINE_DIRS, SONG_IDS) in tools/evidence/entries/e07.cpp
- [X] T012 [US2] Implement E07 analysis: rows from recorded export/reimport status and `smf diff --what notes` fields, census, recorded-path rows from the steps.json selection, path counts per provider, X8 rows, decompile path from the catalog, RT-C08-2, RT-C19-2, MusicXML deviation, units.json, roundtrip-paths.json, outcome in tools/evidence/entries/e07.cpp
- [X] T013 [US2] Rewrite scripts/experiments/e07/analysis.py as a step list (catalog, per unit export package and snapshot re-import, `smf diff --what notes [--drop-report]`, recorded-plan selection per K5 into steps.json, `entry analyze --entry E07`)
- [X] T014 [US2] Point tests/r6/e07/test_e07.py at the exported oracle (load path only)
- [X] T015 [P] [US2] Tests: describe census, refusals, call-log extra and reordered call cases, overrides, export roundtrip census pinned, missing drop report counts all differences unreported, key presence in tests/evidence/entries/m3/test_m3.cpp
- [X] T016 [US2] Equivalence step for E07: D (2 dev songs, one engine dir), P (planted re-import losing a note with and without a covering drop-report item, crash), recorded sources absent (not_estimable path), not_run; register `research.r7_equiv_e07`

## Phase 5: User Story 3 - E44 (P1)

**Independent test**: `research.r7_equiv_e44`.

- [X] T017 [US3] Implement E44 constants and `describe` (SONGS, SEEDS, FAMILIES, FAMILY_COUNTS, COLLAPSED, DEDUP_LABEL, SEED, RESAMPLES, NULL_SHUFFLES, PLAN_SEED, CONTROL, TIMEOUT, DEVIATIONS; overridable SEEDS, RESAMPLES, NULL_SHUFFLES) in tools/evidence/entries/e44.cpp
- [X] T018 [US3] Implement E44 analysis: realisation rows, realisations.json, matrix.json, control and void branch, fast_ratio (summation order kept), cluster bootstrap, block (eigen profile, components 80/90 with 1e-12 slack, Kaiser, clusters, partners), shuffle null with RandomStream Fisher-Yates, stability and rand_index, recorded-plan stratum, family report, C19 census, dedup sensitivity, primary and outcome in tools/evidence/entries/e44.cpp
- [X] T019 [US3] Rewrite scripts/experiments/e44/analysis.py as a step list (binaries, catalog, per song/seed/family `validity matrix` with timeout 300, recorded plans per K5, steps.json, `entry analyze --entry E44`)
- [X] T020 [US3] Point tests/r6/e44/test_e44.py at the exported oracle (load path only)
- [X] T021 [P] [US3] Tests (T3 exact): four MG-897 families give 480 rows in 24 clusters on dev songs; default family byte-identical without the option; kept-declared cells counted; fast ratio equals the toolkit; describe, refusals, call-log extra and reordered call cases, overrides, key presence in tests/evidence/entries/m3/test_m3.cpp
- [X] T022 [US3] Equivalence step for E44: D (dev songs under the 24 names, RESAMPLES 200, NULL_SHUFFLES 50), P (void control, fewer than 2 songs, crash), class I (realisation hashes), not_run; register `research.r7_equiv_e44`

## Phase 6: User Story 4 - Evidence (P2)

- [X] T023 [US4] Write docs/lab/engineering/rounds/round7/equivalence/e01.md, e07.md, e44.md (oracle sha, inputs/classes, per-field verdicts, failure paths, constants census, code-identity fields, proposed path-map rows)
- [X] T024 [US4] `freeze --check` OK and frozen texts byte-unchanged

## Phase 7: Polish

- [X] T025 Source check: three scripts 50-120 lines with no SMF/statistics/census functions (planted case fails)
- [X] T026 Final merge of main, one full Release ctest through the token, governance/docs ctest, checklists 0 unchecked (shared with MG-938 T026)

## Dependencies

- Phase 1-2 after the predecessor gate; US1, US2 and US3 independent (separate .cpp files; test_m3.cpp edits serialize);
  US4 after them; Phase 7 last.

## Parallel examples

- T005-T006 (e01.cpp) alongside T011-T012 (e07.cpp) and T017-T018 (e44.cpp).

## Implementation strategy

- E44 first (largest, T3 assertions), then E01 and E07; commit after each task.

## Analysis (2026-12-07)

- /speckit-analyze: 17/17 FR and 5/5 SC covered after 1 medium fix (call-log extra/reordered cases added to T009,
  T015 and T021 for FR-008/SC-003); 0 critical/high; no constitution conflict.

## Added 2026-12-07 (lead rule, no silent defaults)

- [X] T027 Every studio key read in the entry .cpp files and step lists is required (no defaults, no dropped rows); a
  missing required key gives a technical failure with exit 5 naming key and file (fix-and-rerun in a run of record, never an
  exclusion); optional keys keep the old default exactly; one planted missing-key case per entry in
  tests/evidence/entries/m3/test_m3.cpp (FR-018)
- [X] T028 [US3] Port the C29-fixed E44 census and label behaviour once C29 is on main (FR-019), named in equivalence/e44.md
- [X] T029 Inventory every silent default in the old scripts of this feature (`.get(..., default)`, `or {}`, `or []`,
  `or None`); class each key from the product emitter (required: written on every path; optional: src file:line of the
  omitting path and condition); add optional keys with citations to the contract and list every default with its class
  in the equivalence reports (condition 10, FR-018)
- [X] T030 [US2] Reader parity for E07 (FR-020): run old smf.py and `studio smf dump` / `smf diff --what notes` on studio
  exports of D/S inputs and on planted malformed files (truncated track, bad running status, unmatched note-off, wrong
  chunk length) in tests/evidence/entries/m3/; table per file: old accepted?, old lost notes, new exit, new lost notes;
  equal counts required, any exit-5 refusal of an old-accepted file listed in equivalence/e07.md as a rule-driven
  difference awaiting research sign-off; a test fails if a counted-loss unit becomes unobserved without that listing
- [X] T031 Raise parity (FR-020, condition 5): for each old raise path of E07 (and E01/E44 where the old code raised),
  plant the input and compare the old record with the new exit-5 technical_failure record (crash stays crash, excluded
  stays excluded) in tests/evidence/entries/m3/; list the cases in the equivalence reports

## Implementation notes (2026-12-07, /speckit-implement)

- Done: E01 and E07 (T005-T016), the K5 choice (T002: no C++ corpus selection command on main; the E07 step list keeps
  the R6-220 loader and writes the selection into steps.json, recorded in the step list comment and equivalence/e07.md),
  T024 (`freeze --check` -> `frozen: OK`, registration files byte-unchanged), T001 (oracle
  dfef02cdba6669f8ec4c95bb63091f7e72e209f5 in equivalence/e01.md and e07.md).
- Results: `r7_equiv_e01: OK (81 checks)`, `r7_equiv_e07: OK (79 checks)`; old tests on the oracle export
  `r6_e01: OK (29 checks)`, `r6_e07: OK (32 checks)` (direct runs on the slot build).
- Partly done, left open: T003 and T004 (E01/E07 sources, registrations and captures done; e44.cpp and the
  `validity matrix` captures not), T023 (e01.md and e07.md written; e44.md not), T025 (two of three scripts in range and
  source-checked), T027 (E01/E07 required keys and planted missing-key cases done; E44 not).
- Open (not started in this branch): E44, T017-T022 and T028; T030 reader parity on planted malformed SMFs; T031 raise
  parity. Proposed to the lead as a split (cycle-time rule 7): the branch already ran past the 4-6 h group size, and E44
  (cluster bootstrap, shuffle null, census C19/C29, dedup) needs its own 3+ h slot.
- Divergences: the tests are the Python harness tests/evidence/entries/m3/equiv_m3.py (E59 model) instead of
  test_m3.cpp; E01 refusals are planted on a unit's snapshot call (call 7) because a refused catalog, `reproduce` or
  `metrics` read refuses the whole analysis (exit 7); PERTURBATION_ORDER added (not overridable) because mg::Json
  objects are sorted maps.

## Phase 8: Convergence

- [X] T032 Add the fifth recorded-input refusal case (`recorded.unlisted`) to the shared planted cases in tests/evidence/entries/m3/equiv_m3.py for E01 and E07 per SC-003 (partial)
- [X] T033 Implement E44 (e44.cpp constants/describe/analysis, the step list, oracle pointer for tests/r6/e44, captures of `validity matrix`, `research.r7_equiv_e44`, equivalence/e44.md) per FR-001, FR-006, FR-007, FR-014, FR-017, US3 (missing; open tasks T003, T004, T017-T023, T025, T027)
- [X] T034 Port the C29-fixed E44 census and labels once C29 is on main per FR-019 (missing; T028)
- [X] T035 Add E07 reader parity on planted malformed SMFs (truncated track, bad running status, unmatched note-off, wrong chunk length) with the per-file table in equivalence/e07.md per FR-020 (missing; T030)
- [X] T036 Add raise parity cases for E07 and E01 (old raise path vs new exit-5 technical-failure record) listed in the equivalence reports per FR-020 / condition 5 (missing; T031)
- [X] T037 Run the final targeted tests after `git merge main` per T026 and the lead's targeted-test rule (partial)

- Converge follow-up (2026-12-07): `recorded.unlisted` case added; harness runs on the slot build: r7_equiv_e03 OK (91 checks), r7_equiv_e64 OK (83), r7_equiv_e01 OK (82), r7_equiv_e07 OK (80).

## Implementation notes, second pass (2026-12-07, lead decision: no split)

- E44 done: tools/evidence/entries/e44.cpp (constants, describe, analysis, the `gate` step in m3step.cpp), the step list
  scripts/experiments/e44/analysis.py (88 lines), tests/r6/e44/test_e44.py on the oracle export, captures
  tests/evidence/entries/m3/real/validity_matrix*.json (the plain capture from the slot build, the four family
  captures from tests/r6/e44/fixtures), `research.r7_equiv_e44` OK (148 checks) on the slot build, equivalence/e44.md.
- T028: the oracle (dfef02cdb) already holds chore C29 (strict keys, "kept declared (no own-engine pick)"), so the port
  carries it; planted missing own_engine/fallbacks/notes_sha256 give exit 5 (old: KeyError, not_run).
- T030/T031: reader parity on four planted malformed SMFs and raise parity cases in equiv_m3.py (`e07_reader_parity`),
  tables in equivalence/e07.md; two rule-driven differences (wrong chunk length, bad running status: old accepted, new
  exit 5) are listed there for research sign-off. `r7_equiv_e07: OK (151 checks)`.
- T029: the silent-default inventories are in equivalence/e01.md, e07.md and e44.md.
- Divergence: E44's void-control branch is reachable only with a broken control path; it is ported and kept as the old
  test's assertion on the oracle, not planted in the new harness.

- Final tests (2026-12-07, after the merge of main at 0c9fdf56a and the harness split f0b876384; slot build rc=0, test
  pool, --timeout 1200): (a) `^(research\.r7_equiv_e(03|64|01|07|44)|evidence\.r7_oracle_e(03|64|01|07|44)|research\.r6_e(03|64|01|07|44))$`
  15/15 passed; (b) `^(governance|docs)\.` 339/340, the one failure governance.r6_pin_manifest (the m3/real captures are
  unlisted; the lead regenerates the pins manifest at merge); (c) `^evidence\.|^research\.r7_` 35/35 passed.
  Checklists 0 unchecked. Lead decision: the harness follows the M1/M2 layout (tests/r6/<entry>/test_<entry>_entry.py,
  shared helpers in tests/r6/runner/entry_m3.py; equiv_m3.py removed); a full Release ctest is replaced by the targeted
  tests (cycle-time rule 2). The merge unified `entry step`: the MG-931 shared command hands E64 and E44 to m3step.cpp.
