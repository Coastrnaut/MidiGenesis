# Build-ready notes, part 1: 28 pending items whose names mention cleanup

Checked against `origin/main` 826bc4f96 (2026-12-12 14:50 EST) and, where work has already moved on, the local branch
`integ/build-1000` (317750933). Nothing was built or run: "built" means the code, the tests and the ticked tasks are
there, not that a gate has passed. The ledger state of all 28 is `pending`.

How to read it: many of these items are already written and wait only for a gate and a ledger record. A builder should
not implement them again. The tables in `build-ready-1.tsv` give the same verdicts in one line each.

## MG-792 E32 near-duplicate guard calibration — needs an owner decision (code built)

- Not cleanup; it is an experiment. The code is on main: `tools/evidence/entries/e32.cpp`, `tests/r6/e32/test_e32.cpp`,
  test `research.r6_e32` (`tests/r6/experiments.cmake:1602-1612`). Open tasks are only T015, T016 and T018 (dry run,
  registered run, evidence log).
- The registered run happened and ended `not_run` (`analysis_error: RuntimeError`, MidiGenesis-out `rc1/offline/E32-r2`).
  The corrected re-analysis is in `E32-r3-analysis` (docs/lab/paper/deviations.md item 46). Part 2 (album loop) is
  declared not run (item 29); MG-1111 (pass) has since fixed the album route.
- The result files are on branch `closeout/records` (`docs/lab/engineering/rounds/round6/results/E-32/`), not on main.
- Conflict: the item's own acceptance says "not_run is a blocker", so the recorded outcome cannot pass it as written.
- Decision: may MG-792 close on the recorded `not_run` plus the corrected re-analysis? Recommended: yes, with the rerun
  on the fixed album route kept as a separate later item (MG-3289 already holds the residue).
- Builder work: none. Must not change: `tests/fixtures/r6/`, the entry's frozen hash, the recorded run folders.
- Order: merge `closeout/records` first. Size: small (records only).

## MG-795 Clean-room rebuild check — needs an owner decision (code built)

- Built: `tools/evidence/cleanroom.cpp`; tests `governance.r6_cleanroom_compare`, `governance.r6_cleanroom_planted_diff`
  (`tests/r6/experiments.cmake:381-414`) and `evidence.r7_cleanroom` (`tests/evidence/CMakeLists.txt:216`).
  `scripts/experiments/evidence.py cleanroom` is now a thin call to `mg_evidence cleanroom`.
- Only T012 is open: the real clean-room run inside E26 (MG-825). Deviations item 54 records E26 as not run, because its
  frozen step list would re-run sealed entries. T012 therefore cannot be completed as written.
- The proposal names `scripts/r6/pipeline/cleanroom.py`; that path no longer exists (renamed and ported). Do not recreate it.
- Decision: may MG-795 close on the two named tests, leaving the real run to MG-3408? Recommended: yes; the acceptance
  text itself asks only for the synthetic comparator and the two tests.
- Predecessors MG-791 and MG-789 are still pending and need recording first. Size: small (records only).

## MG-816 E60 stale-base refusal — built and run; waits for a merge and a record

- Not cleanup; it is an experiment. Built: `research.r6_e60` (`tests/r6/experiments.cmake:989-1007`),
  `tests/r6/e60/test_e60.cpp`, cases in `scripts/experiments/e60/cases.json`. Only T010 (run of record) is open.
- The run exists: MidiGenesis-out `rc1/offline/E60-r2`, status `ran`, outcome `support`. Its four result files and the
  rebuilt registry are on `closeout/records`; main's `results/registry.md` still says `not_run`.
- To do: merge `closeout/records`, tick T010 with the path and the manifest hash, record the item.
- Check after the merge: `governance.r6_results_registry` passes, and the counts per class are in
  `results/E-60/result.json`. T010 lists `cases-result.json` and a copy of `cases.json`; the branch carries four files
  for E-60, so say in the tick where the other two are (the run folder).
- Must not change: the case file, the entry hash, any result file byte. Size: small.

## MG-1020 Move the Lua and Ableton scripts to tools/daw — built; one small addition

- The move is on main: `tools/daw/reaper_import_check.lua`, `tools/daw/ableton/MidiGenesisCheck/__init__.py`,
  `cmake/owner/reaper_import.cmake:47`, `cmake/owner/ableton_import.cmake:180`, test `cli.r8_install_tree_offline`.
- The non-ASCII install prefix (finding F-1020-1, `cmake/qt_attribution.cmake`) is fixed only on `integ/build-1000`
  (6607aa236, db2971f9c). Do not fix it twice.
- Left from the added acceptance: in `tests/r8/install/install_tree.cmake` the installed `midi-export` is judged only by
  "at least one .mid written" (after the `judged(midi-export …)` call). Compare the exported notes with the source
  song through `mg_oracle_smf --tuples` (the separate reader that `RegenScopeOracle.cmake` uses), and fail when the
  tool is absent rather than skipping.
- Edge cases: the export is one or several files; the installed run must keep the bare search path; a planted changed
  note must fail. The acceptance also says "scoped" export, but `midi-export` has no bar or track scope
  (`src/cli/main.cpp:65`: dir, name, articulations, lanes, exclude-muted). Use `--exclude-muted` as the scope and say so.
- Must not change: the first digest in each script's digest list (line 28-29), the script bytes, the owner command names.
- Order: after `integ/build-1000`. Size: small.

## MG-1021 Critical checks read typed data — already built on main

- `tools/repo_check/checks/ia_catalogue.cpp` takes the allowed ids from `.autonomy/ledger.json`; the plan path (`kPlan`,
  line 40) is used only to write planted inputs (lines 763-764). The view check is a separate test,
  `docs.ia_catalogue_view` (`tests/repo_check/batches/r6-268.cmake:15`). All 11 tasks are ticked.
- One thing to know: the ledger title says "checks" in the plural, but the spec covers this one check. The same check
  still reads `docs/lab/engineering/rounds/round3/ux/inventory.json` (`kInventory`, line 37), so that file must be moved
  with its reader before any documentation removal (MG-1125).
- Builder work: none; gate and record. Predecessor MG-1018 is built and unrecorded too. Size: none.

## MG-1022 Explicit research inputs — already built on main

- All 15 tasks are ticked. The seven reader files listed in `tools/repo_check/checks/docs_reads.cpp:19-21` hold no
  `"docs/` literal (checked), and `governance.r8_reader_docs_reads` guards that.
- The backlog table still says "Windows-held" and "(not created yet)"; that text is out of date.
- Files outside the seven still name `docs/` paths (for example `src/cli/studio/studio_catalog.cpp`,
  `src/theory/fixtures_v1.cpp`, `src/analysis/metric_registry.cpp`). They are out of this item's scope; check them before
  the documentation removal, not here.
- Builder work: none; gate and record. Size: none.

## MG-1028 Dead-code removal and neutral names in repo_check — already built on main

- All 24 tasks are ticked. No file under `tools/repo_check/checks/` starts with `r<digits>_` or `round`, and no
  namespace or `MG_REPO_CHECK(` name does (checked by search). Guards: `governance.r8_repo_check_round_names` and
  `governance.r8_repo_check_subcommands`, with self-tests.
- For builders of other items: a new subcommand must be added to
  `tests/governance/repo_structure/repo_check_subcommands.txt` in the same change, or the list check fails.
- Builder work: none; gate and record after MG-1023..1026. Size: none.
