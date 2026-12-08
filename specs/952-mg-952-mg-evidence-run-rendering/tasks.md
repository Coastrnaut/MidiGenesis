---

description: "Task list for MG-952: mg_evidence run rendering (result.md, wording guard, deviations.md, manifest)"

---

# Tasks: `mg_evidence run` rendering: result.md, the wording guard, the deviation report and the manifest (MG-952)

**Input**: Design documents from `specs/952-mg-952-mg-evidence-run-rendering/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/finish.md, quickstart.md
**Tests**: required by the spec (FR-009, FR-010, SC-001..SC-004): one CTest `evidence.r7_run_rendering`.
**Pipelined**: implement only after MG-951 is implemented on this branch and MG-915 (G6) is on main.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Add tools/evidence/run_render.h and tools/evidence/run_render.cpp to the mg_evidence_lib sources in tools/evidence/CMakeLists.txt (Qt-free, no network library; the configure-time link check stays green)
- [X] T002 [P] Extend docs/cli/schema/evidence-run.schema.json with the runner-run.json object (command, exit_code, outcome, files_sha256 over the five run files, revision) and the manifest field raw_tables (`{"raw.json": sha256}` | `{"not_representable": reason}` | absent)

## Phase 2: Foundational

- [X] T003 Add an order-preserving read of the analysis report (document order kept, keys never sorted) as a small ordered value type used for rendering only, in tools/evidence/canonjson.h and tools/evidence/canonjson.cpp
- [X] T004 Implement Python text forms over the ordered value in tools/evidence/run_render.cpp: `fmt` (`.6g` for floats via std::format, Python str otherwise) and repr (single-quoted strings with Python escapes, None, True, False, shortest float repr, lists, objects in insertion order); planted values 1e-05, 0.1, 123456789.0, -0.0, inf, nested lists and objects
- [X] T005 Write tests/evidence/run/render_oracle.py (python -I, brief): imports scripts/experiments/run_experiment.py and prints render_md, wording_problems, render_section and merge_section outputs for planted inputs given as files; never reads registered inputs, the R6-004 songs or out/r6-holdout

**Checkpoint**: text forms match the oracle on the planted values.

## Phase 3: User Story 1 - The same result page and deviation file for every run (P1) MVP

**Goal**: result.md, deviations.md, manifest.json, `--evidence-dir` and the outcome line equal run_experiment.py's.
**Independent Test**: planted results for the 5 outcome branches and the MG-951 dry runs on the planted root give byte-identical result.md and deviations.md, and manifests differing only in the declared 5.3 field.

- [X] T006 [US1] Port render_md in tools/evidence/run_render.cpp: header, entry sha256, weight/family/moves, support predicate, not_run block (never worded as null), not_estimable with coverage table (rows as objects) or list (plain values), estimate block (interval or `none (census or check)`, raw p, MDE with unit, margin or `margin: not declared`, TOST line, quoted paper consequence), exclusions line; LF line ends, "ending with exactly one newline"
- [X] T007 [US1] Condition 10 key handling in tools/evidence/run_render.cpp: required entry, entry_sha256, mode, outcome (exit 5 `technical_failure: missing_key <k> in result.json`); required-nullable weight, family, moves, support_rule, exclusions, paper_consequence, margin keep render_md's null text; optional reason, coverage, primary.*, equivalence.* keep render_md's `.get` defaults exactly
- [X] T008 [US1] Implement the finish steps after MG-951's result.json in tools/evidence/run_render.cpp: deviations.md (`# Deviations Exx`, lines or `none`, `## Notes`, MG-915 deviation report section merged with merge_section's rule between the begin/end markers, D6 "not checked" without git), raw_tables, manifest.json in write_json form after deviations.md, `--evidence-dir` copy of the five run files plus runner-run.json, then `outcome: <o>[: reason]` on stdout (reason only for not_run and not_estimable; invalid-result diagnostics on stderr first)
- [X] T009 [US1] Condition 5 mappings in tools/evidence/run_render.cpp: unwritable output or evidence folder gives io exit 3 naming the path relative to the root (partial evidence-dir copy left, declared); a non-finite number gives exit 5 naming the field (declared allow_nan difference)
- [X] T010 [US1] Call the finish from tools/evidence/run.cpp (MG-951) right after result.json and the manifest document are built
- [X] T011 [US1] Write tests/evidence/run/run_rendering.cmake part 1: planted result documents for all 5 outcome branches, both coverage forms, a census result without primary, CRLF input, float edge values; compare result.md and deviations.md with render_oracle.py through `mg_evidence equiv` (0 differences); planted run folders (attempts, manifest, declared.json, an existing generated section) for the deviation report; a planted missing required key (expects exit 5 naming the key) and a planted unwritable evidence dir (expects exit 3)
- [X] T012 [US1] Extend tests/evidence/run/run_rendering.cmake part 2: MG-951 dry runs of the wave 1 entries on the planted root with synthetic songs, both runners; compare result.md and deviations.md byte for byte and manifest.json and runner-run.json with only runner-run.json `command` declared; scan every written file for home-directory paths; log the finish time per run against the plan's under-1-s goal

**Checkpoint**: US1 comparisons identical.

## Phase 4: User Story 2 - The null-result wording guard catches the same sentences (P1)

**Goal**: the in-run guard gives wording_problems' findings and deviation lines, never changing outcome or exit.
**Independent Test**: at least 7 planted banned sentences plus the exemption and a clean text give the same findings in both runners.

- [X] T013 [US2] Run the MG-915 wording library over the rendered text in tools/evidence/run_render.cpp (CRLF to LF first) and add `wording guard: result.md line N rule (text)` per finding, sorted by line; outcome and exit code unchanged
- [X] T014 [US2] Extend tests/evidence/run/run_rendering.cmake part 3: planted sentences for `no effect`, `no difference`, `did not change`, `same as`, `significant` (with `non-significant` and `significantly`), null_without_margin and null_without_mde; the quoted-consequence exemption and a clean text (no finding); compare findings (line, rule, text) and deviation lines with render_oracle.py
- [X] T015 [US2] Extend tests/evidence/run/run_rendering.cmake part 4 (row O5): run the in-run guard and MG-915 `mg_evidence result wording` over the committed result.md files as text only (git ls-files listing, out/ never walked, no outcome computed) and require the same findings in the same order

## Phase 5: Polish & Cross-Cutting

- [X] T016 Add the OK-line rule to tests/evidence/run/run_rendering.cmake: print `r7_run_rendering: OK` only when every comparison is identical and each planted failing verdict (a deliberately altered result.md byte expected to fail the equiv verdict) failed as expected; set PASS_REGULAR_EXPRESSION `r7_run_rendering: OK` and FAIL_REGULAR_EXPRESSION `r7_run_rendering: FAIL` on the test
- [X] T017 Register `evidence.r7_run_rendering` in tests/evidence/CMakeLists.txt inside `if(Python3_EXECUTABLE AND TARGET midigenesis_ws)` (the core build lacks the studio CLI)
- [X] T018 [P] Add the path-map rows (render_md, wording guard call, finish, manifest write, evidence-dir copy) in docs/lab/round6/experiments-path-map.md, with the declared 5.3 field runner-run.json `command`
- [X] T019 [P] Write specs/952-mg-952-mg-evidence-run-rendering/equivalence.md and the rendering part of docs/lab/engineering/rounds/round7/equivalence/orchestration.md: inputs used (D/S/P only), comparison commands and logs, every old silent default with its class, the condition 5 mappings and the declared differences
- [X] T020 Build Release through the build token, run `ctest -R "^(evidence\.r7_run_rendering)$"`, then the full Release ctest after the final `git merge main`; confirm scripts/experiments/run_experiment.py is unchanged (FR-011)

## Dependencies & Execution Order

- MG-951 implemented on this branch, MG-915 on main: before any task.
- Phase 1 then Phase 2 (T003 before T004; T005 independent).
- US1 (T006-T012) before US2's T013 (the guard reads the rendered text); T014-T015 after T013.
- Polish after both stories; T018 and T019 in parallel.

## Parallel Example

```text
T002 (schema) with T001; T005 (oracle) with T003/T004; T018 (path map) with T019 (equivalence notes)
```

## Implementation Strategy

MVP is US1 (rendering and finish byte-identical). Then US2 (guard), then polish and registration. Commit after each task.

## Implementation notes (MG-952 implement, lead-reversible decisions)

- T001/T003: the finish and the ordered value live in tools/evidence/run_render.cpp with their declarations in
  tools/evidence/run.h (no separate run_render.h or canonjson change; the Python JSON forms were already in canonjson).
- T005/T011/T012/T014-T016: the rendering cases run end to end through both runners
  (tests/r6/r7/run_rendering_check.py, registered as evidence.r7_run_rendering) instead of render_oracle.py plus a
  CMake script, so run_experiment.py's own finish is the oracle; see equivalence.md.
- T020: run_experiment.py's runner path is unchanged; its only change is MG-951's `analysis-step` subcommand.

## Phase 6: Convergence

- [X] T021 Add two planted cases to evidence.r7_run_rendering: an analysis that writes raw.json (manifest raw_tables `{"raw.json": sha256}`) and one that declares RAW_TABLE_NOT_REPRESENTABLE (`{"not_representable": reason}`), both runners byte-identical per FR-004 (partial)
- T021 (convergence): the rendering stand-in writes raw.json when planted_raw.json exists, and a second stand-in
  declares RAW_TABLE_NOT_REPRESENTABLE; both manifests compare byte for byte old vs new.
- Targeted tests after the final `git merge main` (owner rule 2026-12-07, no full Release ctest): the feature tests, ^governance\., ^docs\., ^evidence\. and ^research\.r7_ through the test token; governance.r7_corpus_single_reader failed on main's merged entry harnesses and is fixed on main by 28f745004 (picked up at the lead's merge); evidence.r7_endpoint_poller's bound-only sweep misses under below-normal load (passes run directly; its self-test path is unchanged).
