# Tasks: E07 MIDI roundtrip with two comparison methods (MG-774, R6-028)

**Input**: spec.md, plan.md, data-model.md, contracts/e07-census.md

## Phase 1: Setup

- [X] T001 Freeze check: E07 entry sha256 `79f8a9bc…2c54c2c` in scripts/experiments/frozen.json; registry entry (feature MG-774, runner E07) in scripts/experiments/evidence_registry.json

## Phase 2: User Story 1 - export, re-import and compare the census (P1)

**Independent test**: `research.r6_e07`

- [X] T002 [US1] Write research.r6_e07 test-first in tests/r6/e07/test_e07.py: simulated studio CLI writing package folders (SMF + export_report.json) and re-imported SMF; no difference -> support, estimate 1.0; a lost note covered by an SMF drop item -> reported, support; a lost note, a tempo change and a metre change with no SMF item (a MusicXML item only) -> unreported, contrary; missing export command -> not_estimable; crash -> excluded, not_estimable; RT-C08-2 upheld on a planted duration-only difference; DEVIATIONS names RP-169 U1; no p, no interval; no process/socket import; bounded dry run of the real entry (skip line plus OK line without midigenesis_ws.exe); register in tests/r6/experiments.cmake, honesty-reasons.json and the no_python_tooling allow-list
- [X] T003 [US1] Implement scripts/experiments/e07/analysis.py census part (catalog, units as E01, package export to a temporary folder, re-import, method 1 and method 2 with smf.py, drop-report coverage, primary, outcome, units.json)
- [X] T004 [US1] Run `ctest -R "^research\.r6_e07$"` through the build token; fix until green

## Phase 3: User Story 2 - recorded plans and R6-004 songs through both paths (P2)

- [X] T005 [US2] Extend tests/r6/e07/test_e07.py with a synthetic recorded corpus (two accepted plans incl. the X8 identity local-llm-tools P012 seed 2026, one failed cell, one sha256-mismatched plan): X8 plan listed first, failed cell counted not scored, mismatched plan excluded; no corpus -> recorded part not_estimable with the sources; no decompile command -> decompile path not_estimable, outcome unaffected
- [X] T006 [US2] Implement the secondary paths in scripts/experiments/e07/analysis.py (corpus.load, accepted plans with cell seed, export path per item, decompile discovery, roundtrip-paths.json, RT-C19-2 not_estimable)

## Phase 4: Polish

- [X] T007 Add the E07 row to scripts/experiments/README.md
- [X] T008 Test-count check `ctest -N -R "^(research\.r6_e07)$"` gives 1; full Release ctest after merging main (count check done: 1 test; full Release ctest 1561/1561 after merging main)
- [X] T009 Evidence of the dev test run under .autonomy/evidence/MG-774/ (command, exit code, log sha256, revision; local only)
- [X] T010 RUN OF RECORD (open until MG-769): `python -I scripts/experiments/run_experiment.py E07 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree; result.md, units.json, roundtrip-paths.json, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-07/ (done: the registered run of record exists, recorded by 4a638e5a2a on 2026-12-12 after MG-769 passed: of_record true, mock false, mode registered, exit 0, driving commit 3b30d4a9b2 clean, evidence source 3190b5597e, fixture set e274c2e7; outcome support, estimate 1; the frozen `mg_evidence results write` stores result.md, result.json, manifest.json and deviations.md there, units and roundtrip paths inside result.json coverage/secondary; not rerun, no holdout or sealed input touched)

## Dependencies

T001 first; T002 before T003; T005 before T006; T003 before T006 (same file); T010 waits on MG-769. MVP: Phase 2.

## Phase 5: Convergence

- [X] T011 Resolve the evidence layout of the recorded E07 run per FR-009 (partial): the committed registry record (4a638e5a2a, frozen `mg_evidence results write`) holds result.md, result.json (coverage per unit, secondary paths and drop report), manifest.json and deviations.md, but no separate units.json (per-unit counts of both methods) or roundtrip-paths.json; the frozen record is not rewritten by an agent, so the lead either records a wording note that FR-009's files are the registry's result.json sections, or copies the two files from the run folder of record if it still holds them (lead or owner decision) -- Lead decision 2026-12-22 (reversible, owner decision 322): the frozen record is never rewritten or split; FR-009 now names the result.json fields that hold the data and states that per-unit counts per method are not recorded (Clarifications, Session 2026-12-22).

## Phase 6: Convergence

- [X] T012 Name the exact result.json path of the method 2 counts (`secondary.paths.export.r6_songs`) in FR-009 of spec.md per FR-009 (partial)
