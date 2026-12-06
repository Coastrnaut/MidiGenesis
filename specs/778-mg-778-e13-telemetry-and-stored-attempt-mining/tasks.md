---
description: "Task list for MG-778 E13 telemetry and stored-attempt mining"
---

# Tasks: E13 telemetry and stored-attempt mining

**Input**: specs/778-mg-778-e13-telemetry-and-stored-attempt-mining/ (plan.md, spec.md, research.md, data-model.md,
contracts/e13-result.md, quickstart.md)
**Tests**: requested (test-first): `research.r6_e13`, `research.r6_e13_loader_parity`.
**Experiment order**: freeze check of E13 (runner), dry run on planted roots now, registered run on the evidence build
after MG-769 (T012).

## Phase 1: Setup

- [X] T001 Register `research.r6_e13` and `research.r6_e13_loader_parity` (TIMEOUT 300, PASS_REGULAR_EXPRESSION "r6_e13: OK" / "r6_e13_loader_parity: OK", LABELS research, bins `--midigenesis`, `--studio-core`) in tests/r6/experiments.cmake
- [X] T002 [P] Commit the transcript-free mock audit tests/fixtures/r6/e13/mock-session-audit.json (copy of the MG-677 check's in-process mock audit with `transcript` removed, `transcript_included` false, tool names and request ids replaced)

## Phase 2: Foundational

- [X] T003 Write tests/r6/e13/e13_fixture.py: a planted root holding the real E13 entry verbatim (Index row and section from docs/lab/round6/experiments-r6.md, frozen with scripts/experiments/freeze.py), the analysis copied from scripts/experiments/e13/analysis.py, tests/fixtures/r6/manifest.json, the mock audit fixture, and a synthetic recorded corpus (an mg286_run source with cells and wire calls including cap stops, a refusal, a failed cell and a call without a result; a wire_tree source for the local provider; an mg642_song source with an unusable stage) listed in scripts/experiments/corpus_sources.json of that root, with the expected counts; helpers to run the runner (`--dev-bin`)

## Phase 3: User Story 1 - The census answers E13's question (P1)

**Independent test**: `research.r6_e13`.

- [X] T004 [US1] Write tests/r6/e13/test_e13.py (failing first): AC1 outcome support and every class row equals the planted counts (calls, with_result, cap_stops, refusals, malformed, stop reasons, usage incomplete), primary estimate = pooled cap share, mde "not_applicable: census of a frozen set", no interval and no p; cost table; RT-C12-1 from the census; AC2 audit export completeness over 6 exported calls through the studio CLI; AC3 a root without the recorded sources gives not_estimable with one coverage row per absent source; AC4 a class under 5 calls is in `too_few`; AC5 a corpus without results gives null; a provided paper_figures.json that differs gives contrary; the result holds no prompt text and no request id
- [X] T005 [US1] Implement scripts/experiments/e13/analysis.py `analyze(ctx)`: loader records (`corpus.load(ctx.root)`), FR-009 classification per provider and class, cost table per provider and arm, usage completeness, RT-C12-1 from `census()["output_caps"]`, `too_few` (< 5 calls), audit export arm through `ctx.studio(..., "--dry-run")`, paper figures comparison when scripts/experiments/e13/paper_figures.json exists beside the analysis, FR-011 outcome rule

## Phase 4: User Story 2 - One record set, read only through the loader (P1)

**Independent test**: `research.r6_e13_loader_parity`.

- [X] T006 [US2] Write tests/r6/e13/test_e13_loader_parity.py (failing first): AC1 per-source, per-kind counts in the result equal the loader census (`census_parity.ok` true); AC2 a classification that drops one record (the analysis' `classify` called on a record list missing one) makes `parity` name the source and kind and the outcome contrary; AC3 an AST scan of scripts/experiments/e13/*.py finds no `open`, `read_text`, `read_bytes`, `glob`, `rglob`, `iterdir`, `os.listdir`, `os.walk` or `json.load` call and no `.autonomy` text; a planted copy with a file read is reported
- [X] T007 [US2] Implement the parity function and expose `classify(records)`/`parity(rows, census)` in scripts/experiments/e13/analysis.py

## Phase 5: Polish

- [X] T008 [P] Add the e13 row to scripts/experiments/README.md
- [X] T009 Dry run on this checkout `python -I scripts/experiments/run_experiment.py E13 --dev-bin build/windows-msvc-ninja/Release` (out/r6-dry, never of record); record the outcome in the dev evidence
- [X] T010 Reconfigure, build and run `ctest -R "^research\.r6_e13"` through the build token; dev evidence .autonomy/evidence/MG-778/dev/
- [X] T011 Check the governance single-reader test (governance.r6_corpus_loader) still passes with the new e13 folder
- [ ] T012 After MG-769 (not in this pre-build): registered run `--bin-root {main}/out/r6-evidence/<commit>` and result docs/lab/engineering/rounds/round6/results/E-13/result.md

## Dependencies

T001, T002 -> T003 -> US1 (T004 -> T005) -> US2 (T006 -> T007) -> T008..T011; T012 waits on MG-769.
Parallel: T002 with T001; T008 with T009.

## Implementation strategy

MVP is US1 on the planted corpus; US2 adds parity and the single-reader scan; T012 is the run of record.

## Phase 6: Convergence

- [X] T013 Align contracts/e13-result.md with the result keys the analysis writes (`refusals_and_malformed_by_provider`, `cost_by_provider_class`, stop reasons per class row, `usage_incomplete` as [incomplete, calls] per provider|class, `records_total`, `basis`) per plan: contracts (partial)
