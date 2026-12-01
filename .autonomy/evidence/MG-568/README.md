# MG-568 Accessibility usability test - evidence

Worktree agent run, 2026-12-01, on the branch based on 04673b17 (main after the MG-472..476 / MG-497..501 merges).
Release build and the Qt-free core in Release presets; no Debug build. Automated results only (offscreen platform,
pinned system preferences). The owner checks (KB1 keyboard-only pass on Windows, Narrator NR1..NR5, high contrast
HC1..HC3, FastPass tab stops FP1) are owner-only real validation: not performed, not claimed, all pending.

Built:
- `tests/gui/test_keyboard_journey.cpp` (RUN_SERIAL, TIMEOUT 400): the MG-315 W7 keyboard-only journey, steps
  KJ-01..KJ-21, in the classic window and the Studio 2.0 shell, key events only, application-wide pointer counter,
  soft per-step checks with "blocked by", JSON report (`MG_KEYBOARD_JOURNEY_REPORT`), verdict against the failure
  register in the document (fails on an unregistered failure and on an open row whose step passes).
- `docs/round3/evaluation/keyboard-journey.md`: run instructions, step catalogue, automated result, failure register
  (KJ-F1..KJ-F8), owner checks (pending), KB1 record form, automated evidence relied on (journey, MG-541 gate, MG-539,
  MG-540, the owner-approved Axe.Windows scan, all labelled automated), limitations, forbidden claims, evidence status.
- `scripts/keyboard_journey_check.py` (+ `--self-test`, 16 planted defect classes); CTest `governance.keyboard_journey`,
  `governance.keyboard_journey_negative`. Links from `protocol.md` (W7) and `records/README.md`.
- Product fix (found by the journey, register row KJ-F8 closed): in the Studio 2.0 shell, View > Composer workbench
  (also through the command palette) showed the AI composer dock without first bringing back a folded right panel
  area, so the automatic fit folded the dock away again and the workbench could not be reached by keyboard (timing
  dependent: it passed in some early runs and failed in every run once the test waited for queued panel updates).
  `src/gui/mainwindow.cpp` now calls `unfoldForPanel` first, exactly as View > Panels does (`showPanel`). The classic
  window is unchanged (no shell object).

Files:
- `red-phase.log`: the checker before the document existed (exit 2). The first journey runs (before the register was
  written) failed with every failing step unregistered; `red-phase-journey.txt` is the run before the product fix:
  studio2 KJ-12..KJ-17 unregistered failures (workbench folded away), exit 1.
- `test_keyboard_journey.txt` (Qt Test text log) and `keyboard-journey.json` (step report): classic 16/21 steps
  passed, failed KJ-07, KJ-08, KJ-18, KJ-20, KJ-21; studio2 19/21, failed KJ-18, KJ-20; 0 pointer events and 0 network
  objects in both shells; 0 unregistered failures, 0 stale rows; Qt Test 4/4 functions passed. Three consecutive runs
  gave the same step results.
- `ctest-release-targeted.log`: 23/23 (journey, both governance checks, composer workbench, professional mode,
  responsive layout at four scales, dock consolidation, keyboard action map, shell parity, focus traversal, command
  palette, MG-539/540/541 accessibility tests, evaluation-protocol and accessibility governance checks).
- `ctest-governance-docs.log`: `^(governance|docs)\.` suite, 56/56 (before MG-569 and MG-570).
- `build-release.log`: full Release build, 0 warnings and 0 errors.
- `core-configure.log`, `core-build-release.log`, `ctest-core-release.log`: Qt-free core in Release presets (no core
  source changed; proves the tree still builds and passes without Qt). The configure log's Python path had the user
  profile folder replaced by `%USERPROFILE%`. `ctest-core-release-first-run.log` is the first run (-j 16, host heavily
  loaded, final worktree state with the MG-570 sources): 402/405; `core.workspace_read_model_standalone` failed once and
  passed on rerun, and `research.review_gate` (+ negative) failed until S940..S942 were added to the Round 3 review
  inventory (MG-570 commit). `ctest-core-release.log` is the rerun at -j 6 (lead's memory limit): 405/405.

Open register rows (failures tracked, owner features): KJ-F1/KJ-F2 classic roll has no keyboard note cursor or track
switch (MG-530); KJ-F3/KJ-F4 no reachable Reject, approval inbox not in the window (MG-454); KJ-F5/KJ-F6 Down in the
keyboard reference search stays in the field (MG-538); KJ-F7 classic: focus does not return after the keyboard
reference closes (MG-538, offscreen observation, KB1 to confirm).

Observed but outside this feature: studio GUI tests (this one and `test_first_run_accessibility`) print nothing to a
piped stdout on this host although they run and set the exit code (output reaches a `-o file,txt` log), so CTest logs
show no test output for them. Text logs here were taken with `-o`.

Limitations: offscreen key routing is Qt widget behaviour, not Windows UI Automation or Narrator; harness activates
dialog windows the way a desktop does (listed in the document); one scripted path per shell; the host was shared with
other worktree builds (no timing claims).
