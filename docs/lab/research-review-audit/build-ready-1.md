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

## MG-1059 Regeneration stays inside the approved scope — built on main; one small follow-up

- `regenerateRegion`, `checkScopedResult` and `proposeRegeneration` in `src/generators/edit.cpp`, plus
  `src/workspace/scoped_accept.cpp`, do this. Tests: `tests/regen_scope.cmake`, `regen_scope_check.cpp`. 30 of 31 tasks are
  ticked; T031 only needs a targeted test run.
- Left to build (small): the experiment kit still reports its positive control as `not_run needs_MG-1059`, because no
  operation named `scoped_regeneration` version 1 is registered. Add it beside `regen_arms.cpp` and list it in
  `tools/evidence/kit/ops/registry.cpp:26-32`. The expected name is in `tools/evidence/kit/controls/controls.h:25`.
- In the same change update `tests/evidence/kit/controls.cmake` lines 244 and 346, which expect the "needs" text.
- Must not change: existing operation versions, kit goldens and engine output hashes.
- Edge cases for the operation: a note crossing the region edge, a locked note inside it, a provider engine (refuse), an
  empty region.
- Added asks in the ledger about what the window shows (preview lists controller, tempo and chord changes; undo names the
  track) are new interface work, not part of this spec. Note that `MainWindow::regenerateSelection`
  (`src/gui/mainwindow.cpp:1770`) applies at once, without a preview. MG-3318 holds related asks; keep them there.
- Order: after `integ/build-1000`, which also changes `tests/evidence/kit`. Same files as MG-1085. Size: small.

## MG-1073 Audition panels — already built on main

- All 18 tasks are ticked. Code: `src/gui/ab_audition_controller.*`, `ab_audition_panel.*`, `compare_dock.*`,
  `candidate_decisions_panel.cpp`, `variant_generation_panel.*`. Tests: `test_ab_audition`, `test_variant_generation_panel`,
  `test_candidate_decisions_panel`.
- Asks added later that the code does not meet: a test that rendered audio is really silent after stop (today only
  note-off messages are checked), a cue to the changed section, and loudness-matched playback with a peak warning (the
  audition files contain no gain or peak code). These are features, not cleanup; MG-3349 holds related asks.
- Builder work: none here; gate and record with MG-1072. Size: none. Clash if the extras are built: MG-1614.

## MG-1084 Build and tests run without Python — blocked

- Started on `integ/build-1000`: the check (`tools/repo_check/checks/python_policy.cpp`), its self-test and the exceptions
  list. Open there: T001, T005b and T007 to T012.
- Blocked by MG-1083 and MG-1085: that branch counts 170 Python census rows still pending. Removing Python first would
  break the tests that still call it.
- When unblocked: remove `find_package(Python3)` from `tests/core`, `tests/governance` and `tests/mcp`, the
  `PYTHONDONTWRITEBYTECODE` setting in the root `CMakeLists.txt`, and `setup-python` in the CI files.
- Must not change: the allowed exceptions (experiment scripts, independent theory reference, `citations.py`, the statistics
  oracle until parity is complete, the parked documentation tools).
- Text conflict: the spec names `tests/governance/r8/`; the files are now in `tests/governance/repo_structure/`.
- Edge case: configure with no Python on PATH must work and must not silently drop a test. Order: last of the Python
  items. Size: large.

## MG-1085 Retire experiment entries, six kit operations — blocked

- 14 tasks, none done. Blocked by two things in `tests/evidence/entries/crosswalk/entries.tsv`: every row still says
  approval `pending` (FR-001 allows retirement only for `approved` rows), and E47, E48 and E50 say `research-decides`.
  Also wait for `closeout/records` to merge and for the Linux reproduction, which runs this code.
- What a builder can do before that: the six operations in `tools/evidence/kit/ops/` (E03, E07, E26, E32, E59, E65) with
  their hand-copied expected values, and the kill-and-recover test in `tests/evidence/recovery/`. They remove nothing.
- What waits: the files under `scripts/experiments/eNN/`, `tools/evidence/entries/`, `tests/r6/eNN/`.
- Text conflict: the ledger scope names `frozen.json` rows; spec FR-008 and T014 forbid changing that file. Follow the spec.
- Must not change: registration paths (`tools/ledger/repath.cpp`), recorded evidence, helpers shared with a kept entry.
- Edge cases: shallow clone reports "not verified", never a pass; an entry listed as `invariant-tests` (E41, for example)
  stays although the research note R1 does not list all of them.
- Decision (research): approve or refuse each `retire` row. Recommended: approve the `retire` and `kit-operation` rows
  after the reproduction. Clash: MG-1059 (`registry.cpp`), MG-1084. Size: large.

## MG-1087 Retire duplicate checks, relabel — already built on main

- 13 of 13 tasks. `tests/governance/retirement.json` with `mg_repo_check retirement` and `governance.r8_retirement`.
- The title suggests checks were retired. They were not: the file's lists are empty on purpose, and its own note says real
  retirements wait for the experiment closeout and a named decision on 12 undecided rows in
  `tests/governance/dispositions.json`.
- Builder work: none; gate and record after MG-1021, MG-1036 and MG-1086. The 12 rows need their own item if wanted.
  Size: none.

## MG-1099 Documentation count and consolidation plan — built; ticks missing

- The count record, disposition list, spec-folder list and amendments exist in the spec folder on main;
  `integ/build-1000` adds the tree map, the theme map and amendment 003. All 19 tasks are still unticked, so the ledger
  refuses a pass.
- Work: check each task against the files and tick it. No code.
- Must not change: the recorded count for commit `597bcf918`; it is a dated record. A fresh count belongs to a later item.
- Edge case: the list marks 20 lab songs "keep until readers move"; MG-2143 depends on that. Order: after
  `integ/build-1000`. Size: small.

## MG-1125 Delete and merge documents in waves — blocked; owner decision

- Not started: 0 of its new tools exist on main (`wave-rows`, `tests/fixtures/r8_waves/`).
- Blocked by: MG-1100 (20 open tasks), the reader moves MG-1112 and MG-1113 (in work on branch
  `feat/mg-1112-1122-docs-moves`, not merged), and the experiment closeout.
- Acceptance asks for owner approval per path. Decision: may the owner approve one whole list per wave? Recommended: yes,
  one list of at most 50 rows (the spec's limit), research confirming its own rows.
- Safe part to build first: the read-only wave check with planted cases (a path still read by a test, a protected path, a
  row without approval, 51 rows). It deletes nothing.
- Must not change: frozen and registered files, hold-list rows, sealed folders. Order: last. Size: large.

## MG-1160 Section duplicate, move and delete with one undo — not cleanup; owner decision

- Duplicate and move exist (`SectionOp` in `include/midigenesis/arrange/section_edit.h`, `src/arrange/section_edit.cpp`,
  `src/gui/section_edit_panel.*`). Delete does not. `plan.md` is still the empty template and there is no `tasks.md`.
- To build: a `Delete` operation, its button and refusals, and one undo step for the whole edit. Delete must remove the
  tempo and meter marks inside the bars, but `TimeMap` (`include/midigenesis/core/time.h`) has only set functions, so a
  remove function is needed in core.
- The spec is wrong in three places: it says the command line and MCP use an existing section-edit command (only the window
  does; `studio_edit.cpp` only locks sections); it calls delete the "fourth" operation (Split exists, so it is the fifth);
  and the added asks want meter to travel with a moved section while FR-011 keeps the refusal.
- Decision: move meter and tempo with a section, or keep refusing? Recommended: keep the refusal (`section_edit.cpp:388`)
  and leave the command-line and MCP route out; make both separate items.
- Must not change: results of today's four operations, locks (lines 402 to 405), stable ids of notes that only shift.
- Edge cases: last remaining section, note crossing either edge, locked note inside, theme reused in another section,
  pickup bar, undo then redo gives the same bytes. Tests: `section_edit_check.cpp`, `test_section_edit_panel.cpp`, new
  `workspace.section_ops_undo`. Related: MG-2803 (insert bars). Size: medium, large with the extra routes.

## MG-1180 Protected catalog, retired-spec resolver, tag policy — parked; owner decision

- 18 tasks, none done; none of its files exist (`tools/ledger/spec_archive.*`, `tools/ledger/data/`). The ledger note parks
  it until after the next release candidate and after MG-1086.
- Conflict: the owner since allowed old spec folders to be removed after the experiment closeout, and those removals need
  a way to look up a removed folder. `tools/ledger/spec_history.cpp` (MG-1003, built) already reads old spec files from Git.
- Decision: build the catalog and resolver now and leave the tag part parked? Recommended: yes; it deletes nothing.
- Must not change: `repath.cpp` (read its path list only), ledger format, existing `spec-history` output.
- Edge cases: renamed and changed file fails closed; commit reachable only from a deleted branch is reported; shallow
  clone is "not verified"; catalog rows may only be appended. Order: after MG-1003, before any removal. Size: medium to
  large.

## MG-1186 Plain names for top-level test files — already built on main

- 13 of 13 tasks. No `tests/*.cmake` file carries a round or r6 name (checked); old and new paths are in
  `docs/lab/history-words/engineering-path-map.tsv`.
- Test names themselves still contain such words on purpose; that is MG-1165. Builder work: none; gate and record after
  MG-1033. Size: none.

## MG-1187 Plain names for test fixture folders — ready

- 15 tasks, none done. `git mv` under `tests/fixtures/`: the eight `r7/*` folders; `r8/mg1074` to `professional_surface`;
  `round5/mg620` to `repair_variants`; `round5/pre-repair` to `pre_repair`; the `r6_*` folders and `r6_campaign_guard.json`
  without the prefix (`r6_export` becomes `export_bundle`); `round5_journeys` to `journeys`. All target names are free.
- `tests/fixtures/r6/` stays: it is a registered path.
- Repoint in the same commit: `tests/fixtures/pins-manifest.json`, `.gitattributes` (line-ending rules for four of the
  folders must move too, or checked-out bytes change), `tests/core/`, `tests/cli/`, `tests/qt/` and `tests/journeys/`
  build files, `cmake/goldens_update.cmake`, `tests/governance/repo_structure/test_paths.cmake`, the path map.
- Must not change: any file byte. Old paths written inside moved files stay as they are.
- Edge cases: `r6_style_bands` and `round5/mg620` have readers that build the path from parts, so search the bare name;
  `r7/corpus` contains stand-in folders named like the sealed set, so move whole folders and do not list or open them.
- Acceptance: every blob hash is equal before and after; no old path left outside the map; all fixture readers pass.
- Order: after `integ/build-1000` and `feat/mg-1112-1122-docs-moves`. Clash: MG-1188, MG-2143 (`.gitattributes`, path map,
  pins). Size: medium.

## MG-1188 Plain names for test sub-folders — ready (two tasks left)

- The move to `tests/governance/repo_structure/` is on main, but later merges put 57 new files into
  `tests/governance/r8/`: `extended_tier.cmake`, `serial_locks_b.cmake`, `test_audit.cmake` and `test_audit/`. Tasks T018 and
  T019 on `integ/build-1000` (commit 46f2b95e8) describe the rest.
- Change: `git mv` those files; repoint `tests/governance/CMakeLists.txt` (near lines 981 and 987),
  `tests/repo_check/batches/r8-mg1163.cmake:9`, `tests/governance/dispositions.json`, `.gitattributes:200`; add path-map
  rows; lower the allowed-name count.
- Must stay: `README.md` and the three files whose hashes are registered by path (`mg965_reconciliation.tsv`,
  `recorded_history.cmake`, `resources_digests.cmake`).
- Conflict: acceptance says no `tests/r5` to `tests/r8` folder is left. `tests/r6`, `tests/r7` and `tests/r8` exist on main, and
  parts of `tests/r6` are registered paths. Recommended: limit this item to the 57 files and give the rest its own item.
- Edge case: `test_audit` rows hold file and line numbers, so regenerate the audit after the move.
- Order: before MG-1187. Clash: MG-1187, and any item adding tests. Size: small.

## MG-1516 Storage cleanup reports space and keeps marked items — not cleanup; partly built

- A product feature; its title names the experiment runner, but the text is about the studio's storage window.
- Built: `src/gui/storage_dialog.cpp:233` reports how much was freed. Missing: the space now available, and any "keep for
  reuse" mark. No such mark exists in the code; the nearest is the candidate favourite
  (`candidate_annotations.h`, `favorite`).
- Decision: does "marked for reuse" mean favourite? Recommended: yes.
- Then: add a "favourite" reason beside the others in `evaluate()` of `src/workspace/storage_budget.cpp`, its text in
  `storage_dialog.cpp`, and the free space after removal (`fs::space`, as in `src/cli_ws/studio_host.cpp:97`).
- Must not change: existing keep reasons, the rule that removal needs a press, stored file format. The workspace module
  must not include an orchestration header; read the annotation event by its kind.
- Edge cases: favourite later cleared (removable again), damaged annotation (keep), free space unknown (say so).
- Tests: `workspace_storage_budget_check.cpp`, `test_studio_storage.cpp`. Size: small to medium.

## MG-1614 Mark duplicate takes, offer another seed — ready; not cleanup; half built

- Built with MG-1073: `src/gui/variant_generation_panel.cpp:65-69` shows "duplicate of variant N". Missing: the action.
- Change: an action on a duplicate row that starts one new variant with a seed not used in this job, then compares again.
  Files: `variant_generation_panel.*`, `tests/gui/test_variant_generation_panel.cpp`.
- Must not change: existing variants, their seeds, the duplicate rule (`distinctAs` in `variant_jobs.cpp`).
- Edge cases: an engine that ignores the seed can never differ, so say that instead of retrying; stop after a fixed number
  of tries; a provider engine costs money, so use the normal consent and budget path; disabled when read-only or busy.
- "Take" also means a recorded MIDI take in this code (`take_review_dialog`); this item means generated variants.
- Order: after MG-1072 and MG-1073. Size: small to medium.

## MG-1623 Warn when the harmony changed under a prepared part — ready; not cleanup; core built

- Built (MG-1238, passed): `checkProposalContext` and `acceptWithContext` in `src/workspace/stale_proposal.cpp` refuse with
  `ws.proposal.context_stale` and name the bars. Nothing in `src/` calls them, so the person never sees it.
- Change: use them in `src/gui/develop_idea_panel.cpp` (`acceptProposal`, near line 182) and show the bars. Today it
  compares revision tokens and gives one general message for any change.
- `StudioDocument::approve` (`src/gui/document.cpp`) is the shared gate; `composer_session.cpp:483` and
  `register_planner_dialog.cpp:117` use it too. Do all three or name the ones left out.
- Must not change: the `ws.service.stale` refusal, error codes, the stored format.
- Edge cases: chord changed outside the part's bars (no harmony warning, still stale), key change only, chord changed and
  changed back, project without a workspace, read-only.
- Acceptance: a part over a changed chord warns, names the bars, commits nothing. Order: before MG-1633. Size: medium.

## MG-1633 Offer to re-apply a stale edit — ready; not cleanup; core built

- Built (MG-1239, passed): `acceptIfDisjoint` and `placeOnHead` in `src/workspace/stale_proposal.cpp`; no caller in `src/`.
- Trap: `acceptIfDisjoint` commits at once, but this item says nothing may be applied without approval. Use `placeOnHead`
  to prepare the result, show it with a report, and commit only on approval with a fresh base token.
- Change: `src/gui/develop_idea_panel.cpp` (`staleMessage`, the out-of-date state) and the approve path in
  `src/gui/document.cpp`.
- Must not change: the stale refusal itself, locks, stored history format. History must link both revisions.
- Edge cases: overlapping edits get no offer; song changes again while the offer is open; locked track; undo after approval.
- AC-6 was merged into AC-4; there is nothing separate to build. Order: after MG-1623 (same files). Size: medium.

## MG-1740 Clean-tree check covers the corpus folders — owner decision; text conflicts with the code

- The check is `kInputClassPaths` in `tools/evidence/runner_checks.h:42`, used by `ignoredTreeStatus` in `runner_checks.cpp`. It
  refuses a registered run if Git lists any untracked or ignored file there.
- Conflict: `.autonomy/evidence/` is ignored by Git (`.gitignore:86`) and the corpus folders in
  `scripts/experiments/corpus_sources.json` are inside it. Adding them as written would refuse every run on a machine that
  has the corpus.
- Decision: compare the corpus files with recorded hashes instead of requiring an empty list? Recommended: yes; unknown,
  missing or changed files are refused.
- Must not change: the frozen runner build, today's rule for `scripts` and `tests/fixtures`. Sealed folders are skipped by
  name before any listing.
- Edge cases: corpus absent, extra file, one changed byte, link inside the folder, sealed folder name in other case.
- Clash: MG-1187 and MG-2143 move files under a checked path. Size: small to medium.

## MG-1909 Say what the benchmark's "accepted" counts — ready

- It counts accepted refinement proposals: `Cell::accepted` in `include/midigenesis/evolution/comparative_benchmark.h:103`,
  written at `src/evolution/comparative_benchmark.cpp:850`, read back at line 1071. The same word at line 878 means "this
  plan answer was accepted".
- The item allows renaming or documenting. Document it: a rename breaks the reading of recorded reports such as
  `docs/lab/engineering/benchmarks/round2-comparative-tuning.json`.
- Change: a comment at both fields and one sentence in the Markdown report text, then regenerate that report's `.md`
  (checked by `benchmark.comparative_report`). Add test `docs.bench_field_name`, which looks for the sentence.
- Must not change: JSON key names, report version, recorded reports.
- Not this file: `mg.bench.v1` in `rounds/round6/bench/` is a different, speed-only report.
- The ledger's "owner decision" note is about a rerun from the same source list, not about this field. Size: small.

## MG-2009 Remove the arrange and analysis include loop — ready; real cleanup

- `analysis` needs `arrange` only in `src/analysis/findings.cpp` (line 14), for `isPitchedTrack`, `roleWindow` and `bandText` from
  `register_planner.h`. The other direction has two files (`src/arrange/energy_curve.cpp`,
  `include/midigenesis/arrange/song_from_source.h`) and may stay.
- Change: move those three functions and `RegisterBand` to a lower module both already use, and keep the old names
  available through `register_planner.h` so other callers still compile.
- In `tests/governance/repo_structure/module-edges.tsv` delete the analysis-to-arrange row and clear the loop mark on the
  arrange-to-analysis row. A stale row only prints a warning, so it must be removed by hand.
- Text conflict: the item names the test `governance.r8_dep_graph_fixture`; the check that covers this is
  `governance.r8_module_edges`.
- Must not change: finding texts, register-plan output, public names.
- Edge cases: the move must not add a core-to-theory include (`bandText` prints note names); `src/mgl/register_plan.cpp`
  also uses these. Size: small.

## MG-2142 Near-duplicate strategies — ready; mostly built

- Built: the 0.20 limit (`kNearDuplicateDistance` in `include/midigenesis/generators/semantic_diversity.h:21`) and the
  failing check in `tests/tools/catalog_tool.cpp:574`, with a planted pair at line 774.
- Missing: a list of pairs below 0.40. Today there are three: `vl_shortest_path` with `vl_assignment_motion` (0.281),
  `pad_voice_led` with `vl_assignment_motion` (0.307), and `pad_voice_led` with `vl_shortest_path` (0.375).
- Change: add the 0.40 review limit and a "Pairs to review" table to the report written by `catalog_tool.cpp`; regenerate.
- Conflict: the text also wants the pairs "differentiated" while fixture hashes stay. Changing what a strategy writes
  changes hashes. Recommended: list only; real differentiation is a separate, versioned item.
- Edge cases: exactly 0.40 is not listed; order is stable; an empty list prints "none".
- Order: after `feat/mg-1112-1122-docs-moves`, which moves the report to `tests/resources/generated/catalog/`. Size: small.

## MG-2143 Move hashed song inputs under tests/fixtures — blocked; owner decision

- The item names no files. Its source row does: the 20 `.mgl` files in `docs/lab/songs/`, `docs/lab/songs2/` and
  `docs/lab/ep-pilot/`, read by `tests/cmake/x1_census.cmake:40` with hashes in `tests/fixtures/x1_census/hashes_v2.tsv`.
- Conflict: `docs/lab/paper/preregistration.json` (frozen) names these three folders, and the hash table uses the old path
  as its row key. A move needs a new table version or a separate label for the key.
- Decision: move now, or after the paper's reproduction? Recommended: after it. Then `git mv`, keep the old path as the row
  label, and add path-map rows; do not keep two copies.
- If moved: take the `.gitattributes` rules (lines 48 to 50, LF) along. `tests/fixtures/mgl/**` forces CRLF, so do not put
  them there. Change no byte and no output hash.
- Same files as MG-1118, which changes the same script and its negative test and whose copy-root case uses the old folders.
  Order: after MG-1118 and MG-1187. Size: small to medium.

## Same files: build these in order

- `.gitattributes`, path map, pinned-file list: MG-1188, then MG-1187, then MG-2143.
- `develop_idea_panel.cpp` and `document.cpp`: MG-1623, then MG-1633.
- `tools/evidence/kit/ops/registry.cpp`: MG-1059, then MG-1085. Python removal: MG-1085, then MG-1084.
- Any item touching generated documents waits for `feat/mg-1112-1122-docs-moves`.

## Decisions needed, with the recommended answer

1. MG-792: close on the recorded "not run" plus the corrected re-analysis? Yes.
2. MG-795: close on its two named tests and leave the real run to MG-3408? Yes.
3. MG-1125: one approval per list of at most 50 paths? Yes.
4. MG-1160: keep refusing to move sections across meter changes? Yes, for now.
5. MG-1180: build the catalog and lookup now, without tags? Yes.
6. MG-1516: does "marked for reuse" mean favourite? Yes.
7. MG-1740: compare corpus hashes instead of requiring an empty list? Yes.
8. MG-2143: move the songs only after the reproduction? Yes.

Research, not the owner, decides the MG-1085 rows.
