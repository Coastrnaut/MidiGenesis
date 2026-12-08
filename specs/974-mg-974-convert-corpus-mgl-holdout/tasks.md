---
description: "Tasks for MG-974: convert the corpus, MGL taxonomy, holdout and e13 harnesses to C++/CTest"
---

# Tasks: Convert the corpus, MGL taxonomy, holdout and e13 harnesses to C++/CTest

**Input**: Design documents from `specs/974-mg-974-convert-corpus-mgl-holdout/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md; MG-966 (HA) on the branch.

**Tests**: this feature converts tests; each converted program is itself the test. Verification is the old-vs-new
mutation run, the map lint and the property comparison per family (HA driver).

**Commit rule**: one commit per converted family holding the replacement, its evidence (map, case file, mutation log,
property snapshots), the deleted old harness, the honesty-reasons.json edit and the no_python_tooling.cpp edit (FR-013).
Work-in-progress commits of the new sources before that commit are allowed; the old harness is never deleted earlier.

**Waits**: Phases 3-5 (US1-US3) start their final commit only after MG-913 (G6) is on main; Phase 6 (US4) only after
MG-947 (M7) is on main. Sources may be written earlier against dev fixtures.

## Phase 1: Setup

- [X] T001 `git merge main` into feat/mg-974-corpus-harnesses and confirm MG-966's tests/harness/harness.cmake, mutation_driver.cmake and the `mgh` helpers are present on the branch
- [X] T002 Take the main property snapshot of the nine names with `cmake -DMODE=props-snapshot ... -P tests/harness/mutation_driver.cmake` into specs/974-mg-974-convert-corpus-mgl-holdout/evidence/properties-main.txt (regex in quickstart.md step 1; retake after every later `git merge main`, chore C31)

## Phase 2: Foundational

- [X] T003 Count the old assertion sites per file with the FR-009 rule (`self.assert*`, `self.fail`, `c.expect`, `c.check` call sites) and confirm the inventory (49, 27, 29, 38, 15, 25, 15, 20, 10 = 228); record each count in the header of its map stub specs/974-mg-974-convert-corpus-mgl-holdout/evidence/<stem>.assertion-map.md with its `guard:` line and subject (contracts/subjects.md)
- [X] T004 Read the merged MG-913 catalog entries (`studio corpus census|read|attributes|taxonomy|holdout-verify`) and the single-reader check entry point; note any spelling difference from contracts/subjects.md as a wording note in specs/974-mg-974-convert-corpus-mgl-holdout/research.md

## Phase 3: User Story 1 - Holdout tests, exact, stand-in only (Priority: P1) — waits on MG-913

**Goal**: governance.r6_holdout_unsealed and governance.r6_holdout_after_freeze in C++ with 25 and 15 exact rows.
**Independent Test**: both CTests pass with their OK lines; maps all `exact`; governance.r7_tests_no_holdout_names passes.

- [X] T005 [P] [US1] Write the test-only stand-in tests/r6/holdout/holdout_standin.h/.cpp: same files and bytes as standin.py `standin_files` (30 briefs, 30 sidecars, 12 songs, optional invalid song 5), `render_hash_file` format, planted git root (git config user/email/autocrlf as standin.py), freeze record, unseal (python -I scripts/experiments/corpus.py holdout unseal), verify (studio corpus holdout-verify --root), commit, holdout_files(); scratch folder only under the `--scratch` argument
- [X] T006 [US1] Write tests/r6/holdout/holdout_unsealed_check.cpp with the 25 conditions copied exactly from test_holdout_unsealed.py (ids HU-001..HU-025), including the repository-mode verify (`sealed` or `verified`) through studio corpus holdout-verify on the repository root; OK line `r6_holdout_unsealed: OK`
- [X] T007 [US1] Write tests/r6/holdout/holdout_after_freeze_check.cpp with the 15 conditions copied exactly from test_holdout_after_freeze.py (ids HF-001..HF-015): the planted dependants list with the expected `MG-9003 (R6-901, kind build)` string, the real ledger read through the test-only JSON reader, and the repository holdout state; OK line `r6_holdout_after_freeze: OK`
- [X] T008 [US1] Write the two assertion maps (all rows kind `exact`, subject split stated in the header) and specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_holdout_{unsealed,after_freeze}.mutation-cases.txt: baseline, every planted case, one inverted condition per acceptance block (the ledger block through a mirrored subtree copy, never editing .autonomy/ledger.json); run `-DMODE=run` and `-DMODE=map-lint`
- [X] T009 [US1] Swap the COMMAND of the foreach in tests/r6/experiments.cmake to the two programs (same names, LABELS, PASS_REGULAR_EXPRESSION, TIMEOUT, --scratch folder) and add `mg_r7_converted_test()` with SUBJECT none-linked, ALLOW_INCLUDES the folder headers, ALLOW_LINKS empty, FIXTURES tests/r6/holdout and tests/fixtures/r6/holdout/sealed.sha256 (read only through the verify command), OLD_HARNESS the two .py files, SUBPROCESS_SCRIPTS scripts/experiments/corpus.py
- [X] T010 [US1] Snapshot the branch, `-DMODE=props-compare` against properties-main.txt; in ONE commit add the programs, evidence, delete tests/r6/holdout/test_holdout_unsealed.py and test_holdout_after_freeze.py (standin.py stays for e43/e63), remove their `python-checks` keys from tests/r6/end_user_paths/honesty-reasons.json and update tools/repo_check/checks/no_python_tooling.cpp only if an entry becomes empty

## Phase 4: User Story 2 - Corpus loader, census and stored critique subset (Priority: P1) — waits on MG-913

**Goal**: governance.r6_corpus_loader, governance.r6_corpus_census and governance.r6_critique_stored_corpus in C++.
**Independent Test**: each passes (or skips with the old line) with 49, 27 and 29 mapped rows.

- [X] T011 [P] [US2] Write tests/r6/corpus/corpus_fixture_tree.h/.cpp: the make_tree fixture (run ev/MG-286/real-claude-20261201T2103Z, plans A and B, 4 cells, wire with 3 dispatches and 2 results, result.json, sources.json with fixture caps) and the planted variants (identical duplicate, conflicting duplicate, hash mismatch, unknown source, missing path, unlisted folder)
- [X] T012 [US2] Write tests/r6/corpus/corpus_loader_check.cpp (49 rows): records and census through `studio corpus read/census` subprocesses, refusals (exit, empty stdout, message fragment), sidecar counts from the committed sidecar files, attributes check and planted hand edit through `studio corpus attributes`, the holdout prompt hash through the attributes outcome, single reader through the MG-913 scan subprocess (repository and planted root); OK line `corpus loader: OK`
- [X] T013 [P] [US2] Write tests/r6/corpus/corpus_census_check.cpp (27 rows): test-side missing_local_sources rule with the byte-identical skip line, regenerated census through `studio corpus census --out` equal to the committed census (CRLF-normalised), X8 counts, A4 and output caps, privacy fields, planted evidence change on a temporary source copy; OK line `corpus census: OK`
- [X] T014 [P] [US2] Write the test-only builder tests/r6/corpus/critique_stored/stored_builder.h/.cpp (port of stored_subset.py over `studio corpus read` output and the committed source files; no product include) and tests/r6/corpus/critique_stored/critique_stored_check.cpp (29 rows; network scan of the builder sources with a planted network include; same skip line); OK line `critique stored corpus: OK`
- [X] T015 [US2] Write the three maps and case files under specs/974-mg-974-convert-corpus-mgl-holdout/evidence/ (census and critique cases on planted copies only; their baseline is the skip on both sides while the recorded corpus is absent, plan drift note), run `-DMODE=run` and `-DMODE=map-lint`
- [X] T016 [US2] Swap the three COMMANDs in tests/governance/CMakeLists.txt (same names, labels, pass and skip expressions, TIMEOUT 300) and add `mg_r7_converted_test()` for each; keep governance.r6_corpus_loader in the temp_leak list
- [X] T017 [US2] Props-compare; in ONE commit add the programs and evidence, delete test_corpus_loader.py, test_corpus_census.py and critique_stored/test_critique_stored_corpus.py (stored_subset.py stays: scripts/experiments/e48/analysis.py imports it), remove their `python-checks` keys, update no_python_tooling.cpp entries for tests/r6/corpus/ (keep the entry while stored_subset.py remains), and update the allow-list of tests/governance/r7/corpus_single_reader_test.cmake for the new sources that name the source list

## Phase 5: User Story 3 - MGL taxonomy and redaction guard (Priority: P2) — waits on MG-913

**Goal**: governance.r6_mgl_mine_diagnostics and governance.r6_mgl_mine_diagnostics_redaction in C++, exit-code judged.
**Independent Test**: both exit 0; 38 and 15 mapped rows; taxonomy.json byte-unchanged; other governance.r6_mgl_* unchanged.

- [X] T018 [P] [US3] Write tests/r6/mgl/taxonomy/taxonomy_fixture.h/.cpp (port of fixture.py: planted root, calls, canary placement in stage reason, cell error and P1 row, FREE_TEXT; the canary constant copied by hand from corpus.py CANARIES[0])
- [X] T019 [US3] Write tests/r6/mgl/taxonomy/mine_diagnostics_check.cpp (38 rows through `studio corpus taxonomy`; two roots byte-identical and equal to the committed taxonomy.json; `--check`; missing source exit 2 with nothing written; `--write` tool mode not run by CTest) and mine_diagnostics_redaction_check.cpp (15 rows; canary refusals, no free text, committed report and table clean, network scan of corpus.py text and the studio corpus sources); print `r6_mgl_mine_diagnostics[_redaction]: OK|FAILED`, exit non-zero on failure
- [X] T020 [US3] Write the two maps and case files, run `-DMODE=run` and `-DMODE=map-lint`
- [X] T021 [US3] Swap the foreach COMMAND in tests/governance/CMakeLists.txt (no pass expression, TIMEOUT 300) and add `mg_r7_converted_test()`; props-compare; in ONE commit add programs and evidence, delete test_mine_diagnostics.py, test_mine_diagnostics_redaction.py and fixture.py, update no_python_tooling.cpp (tests/r6/mgl/taxonomy/ entry dropped when no Python remains); no honesty-reasons key exists for these exit-code tests

## Phase 6: User Story 4 - E13 harness on the synthetic corpus (Priority: P2) — waits on MG-947

**Goal**: research.r6_e13 and research.r6_e13_loader_parity in C++ over the migrated E13.
**Independent Test**: both pass with their OK lines; 20 and 10 mapped rows; no real recorded source read.

- [X] T022 [US4] MG-947 is on main: confirm the re-pointed old tests (MG-947 FR-014, oracle export r7_oracle_wave7 with MG_R7_ORACLE) pass as the old side; the FIXTURES_REQUIRED and ENVIRONMENT properties added by tests/evidence/entries/m7/CMakeLists.txt stay on the converted names
- [X] T023 [P] [US4] Write tests/r6/e13/e13_corpus_fixture.h/.cpp (port of e13_fixture.py: sources fx-claude, fx-local, fx-song under ev/MG-286/real-claude-fixture, ev/MG-375/real-local-fixture, ev/MG-642/real-song-fixture; EXPECTED rows; CALL_CAP 3, CALL_WITH_RESULT 7; paper-figure variants) and the planted root through tests/r6/e13/e13_root.h/.cpp (no MG-970 helper on main; the real entry and Index row written by the test, frozen with `python -I scripts/experiments/freeze.py` as a subprocess, T4)
- [X] T024 [US4] Write tests/r6/e13/e13_check.cpp (20 rows; runner dry runs with and without binaries; outcome branches; audit export; privacy) with OK line `r6_e13: OK`
- [X] T025 [US4] Write tests/r6/e13/e13_loader_parity_check.cpp (10 rows; parity block; planted recorded `corpus read` copy dropping the first cap-hit call record with its listing sha256 updated, analysed by `mg_evidence entry analyze --entry E13`; source scan of scripts/experiments/e13/*.py for direct file reads and evidence paths with two planted reads; single-reader scan on the planted copy) with OK line `r6_e13_loader_parity: OK`
- [X] T026 [US4] Write the two maps and case files, run `-DMODE=run` and `-DMODE=map-lint`
- [X] T027 [US4] Swap the foreach COMMAND in tests/r6/experiments.cmake (same names, LABELS research, pass expressions, TIMEOUT 300) and add `mg_r7_converted_test()`; props-compare; in ONE commit add programs and evidence, delete test_e13.py and test_e13_loader_parity.py (e13_fixture.py stays: MG-947's test_e13_entry.py imports it), remove their `python-checks` keys, keep the no_python_tooling.cpp entry for tests/r6/e13/ (test_e13_entry.py and e13_fixture.py remain), and add the new E13 fixture sources to the single-reader allow-list

## Phase 7: Polish & Cross-Cutting

- [X] T028 Run through the build token the Release build and `ctest --preset agent-ninja-release -R` with the quickstart step 5 regex plus `governance.r7_test_oracle_allowlist|governance.r7_tests_no_holdout_names|governance.r6_test_honesty|governance.r6_no_python_tooling`
- [X] T029 Confirm the `ctest -N` list diff against main shows no removed name and FR-012 pinned files are byte-unchanged (`git diff main -- <files>` empty)
- [X] T030 `git merge main`, retake properties-main.txt and rerun props-compare (chore C31), then the full Release ctest through the build token; report per family

## Dependencies & Execution Order

- Setup (T001-T002) -> Foundational (T003-T004) -> US1, US2, US3 (independent; after MG-913 on main) and US4 (after
  MG-947 on main) -> Polish.
- Within each story: helper port -> programs -> evidence -> registration -> one replacement commit.

## Parallel Opportunities

- T005, T011, T013, T014, T018, T023 touch disjoint files and can be written in parallel.
- US1, US2 and US3 can proceed in parallel once MG-913 is on main; US4 is independent of them.

## Implementation Strategy

MVP: US1 (holdout, T3) first, then US2, US3; US4 when M7 lands. Each family is a complete, independently gated commit.

## Implementation notes (2026-12-08)

- Commit layout: the programs and their registrations landed in WIP commits first; the evidence (assertion maps,
  mutation cases and logs, property snapshots) followed, and each family's old Python files were deleted in one scoped
  commit per family after its mutation run (corpus, taxonomy, holdout, e13), never earlier. Some commit subjects name
  task ranges loosely; this list is authoritative.
- One evidence runner (evidence/mutation-run.cmake, STEM critique_stored|census|loader|taxonomy|holdout|e13) and one
  case file per family replace the per-file case files named in T008/T015/T020/T026; map-lint runs each map against
  its family's case file (evidence/map-lint.txt).
- Mirrors: inverted cases run old and new on mirrored subtrees under the work folder (spec Edge Cases). Where the
  subjects differ (corpus.py or the oracle analysis vs the studio CLI or mg_evidence), the same defect is planted in
  each: in the mirror's Python and through mg_cli_mutant standing in for the C++ program.
- Census: the recorded sources are lost, so only the skip baseline and one regeneration mutation are reachable; the
  other five groups are logged in evidence/census-unreachable.md and not counted as passed.
- Critique: the bodies run on synthetic mirrors; the C++ builder regenerates the manifest written by stored_subset.py
  byte for byte (case base-1 pass/pass).
- E13: one fixture pair tests/r6/e13/e13_corpus_fixture.h/.cpp holds both the corpus port and the planted-root
  planter (T023 named two pairs). The no-binaries row maps to not_run (the migrated analysis needs mg_evidence).
- T030's full Release ctest is replaced by the targeted tests of cycle-time rule 2 (owner 2026-12-07).

### T028-T030 outcome (2026-12-08)

- Targeted run on merge b01ebb15d (cycle-time rule 2: feature regex, `^(governance|docs)\.`, touched areas E43/E48/E50/E63,
  r7_equiv_e13, evidence.r7_entries_unit): 353/355 passed, census and critique skipped (recorded sources lost). Two
  failures: governance.r6_cli_reference_complete (main's, fixed by cfa92d174) and governance.r7_test_oracle_allowlist
  (a string literal `#include <` in mine_diagnostics_redaction_check.cpp read as an include; fixed in 0e62812a6).
- After `git merge origin/main` (9b55751a8), reconfigure and build: the feature regex plus the oracle allow-list,
  cli-reference, pin-manifest, no-holdout-names, test-honesty and no-python-tooling tests pass 20/20 (2 skipped).
- `ctest -N`: every converted test keeps its name; FR-012 pinned and registration files show no diff against
  origin/main. The full Release ctest is left to the batch gate (owner rule 2026-12-07, targeted agent tests).
