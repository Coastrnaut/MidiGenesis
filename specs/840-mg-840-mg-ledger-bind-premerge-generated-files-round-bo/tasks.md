# Tasks: mg_ledger bind, premerge, generated files, round bootstrap and the cutover (MG-840, R6-264)

**Input**: spec.md, plan.md, contracts/cli.md, data-model.md, research.md, quickstart.md
**Tests**: required (preamble S5): each acceptance scenario has a test task that fails before the code it guards.
Paths are relative to the slot `C:\GIT\MidiGenesis\.claude\worktrees\slot-7`.

## Phase 1: Setup

- [X] T001 Record the Release test name list before any change: `ctest --preset windows-msvc-release -N` > .autonomy/evidence/MG-840/ctest-names-before.txt
- [X] T002 Add the command dispatch scaffold tools/ledger/part4_cli.{h,cpp} (bind, premerge, generated-files, round, amend-round6 routed to stub functions returning usage 2), hook it into tools/ledger/main.cpp, list the new sources in tools/ledger/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Generalise process start in tools/ledger/process.{h,cpp}: run any program (argument list, working directory, optional stdin) through the existing popen helper, returning exit code and stdout; no OS headers
- [X] T004 Add the Python `json.dumps(indent=2)` writer with ensure_ascii escaping for ordered values if not already in pyjson.{h,cpp} (shared by bind, round and premerge --json)

## Phase 3: User Story 1 - bind (P1)

**Goal**: `mg_ledger bind MG-NNN` equal to speckit_feature.py. **Independent test**: governance.r6_ledger_cpp_bind_diff.

- [X] T005 [US1] Write tests/ledger_cpp/bind_diff.cmake (cases ledger_hit, plan_fallback, unknown_id, started_kept on scratch repository layouts with a copy of .specify/; compares exit code, stdout, stderr and every written file of both tools; step cutover_docs) and register governance.r6_ledger_cpp_bind_diff in tests/ledger_cpp/CMakeLists.txt; run it red (stub)
- [X] T006 [US1] Implement tools/ledger/bind.{h,cpp}: ledger lookup (MG_LEDGER_PATH), plan fallback (same heading and dependency regexes, plan file order), Spec Kit script starts with MG_PYTHON or python, feature.json and started.json writers, MG_LEDGER_NOW for tests
- [X] T007 [US1] Switch BindingTest in tests/scripts/test_ledger_extend.py to run `mg_ledger bind` (path from the MG_LEDGER environment set by its CTest registration in tests/governance/CMakeLists.txt); governance.ledger_extend_negative green

## Phase 4: User Story 2 - premerge (P1)

**Goal**: `mg_ledger premerge check|order|frozen` equal to premerge_check.py; hook arguments accepted.
**Independent test**: governance.r6_premerge_freshness, governance.r6_merge_order, governance.r6_spec_frozen_at_gate.

- [X] T008 [US2] Write tests/r6/process/planted.cmake (shared helpers: scratch repo, write, commit, ledger, spec, feature records) and tests/r6/process/premerge_freshness.cmake (every case of test_premerge_freshness.py incl. replay, < 10 s timing, usage errors, slot release refusal through cmake/agent_slot.cmake with PREMERGE_COMMAND=<mg_ledger>;premerge; Python comparison of stdout with seconds masked when PYTHON is set); switch the governance.r6_premerge_freshness registration in tests/governance/CMakeLists.txt; run red
- [X] T009 [P] [US2] Write tests/r6/process/merge_order.cmake and tests/r6/process/spec_frozen.cmake (cases of test_merge_order.py and test_spec_frozen.py, both tools); switch governance.r6_merge_order and governance.r6_spec_frozen_at_gate; run red
- [X] T010 [US2] Implement tools/ledger/premerge.{h,cpp}: argparse surface, ledger from --ledger-ref/--ledger, check (one cat-file batch, merge-result rule, wording notes, UNTICKED owners), order (golden, generated), frozen (reuse frozenFindings of commands.cpp with --all/--from), --json output, elapsed seconds, `premerge_check: ERROR` exit 2
- [X] T011 [US2] Run the three tests green; time `mg_ledger premerge check --branch HEAD --base main` on the slot (< 10 s)

## Phase 5: User Story 3 - generated files (P2)

**Goal**: `mg_ledger generated-files list|check`. **Independent test**: governance.r6_generated_files_regenerated.

- [X] T012 [US3] Write tests/r6/process/generated_files.cmake (OK on the repository, hand-edited copy drift exit 1, missing file exit 2, list names mg_ledger commands, render equal to `ux_inventory.render_md` via Python when present); switch the registration; run red
- [X] T013 [US3] Implement tools/ledger/ux_render.{h,cpp} (port of render_md) and tools/ledger/generated.{h,cpp} (list, check, --root, --all with the in-process evidence/owner-review checks)
- [X] T014 [US3] Write tests/r6/process/ledger_lint.cmake (cases of test_ledger_lint.py on `mg_ledger lint`), switch governance.r6_ledger_lint; green

## Phase 6: User Story 4 - round bootstrap and amend (P2)

**Goal**: `mg_ledger round bootstrap|amend ...` and `amend-round6` equal to the Python tools. **Independent test**: governance.round6_bootstrap.

- [X] T015 [US4] Write tests/ledger_cpp/round_diff.cmake (map both orders, plan-section, dry-run, amend-map, amend-section, amend-apply on pre-amendment copies from git history, refusals: second apply, unknown, out of order, later predecessor, gap; amend-dry-run; written files compared) and switch governance.round6_bootstrap; run red
- [X] T016 [US4] Implement tools/ledger/round.{h,cpp}: proposal mapping and checks, entries and plan-section rendering, AMENDMENTS data, resolve/applied/frozen/assign/order, apply with index rows, amended id map writer, dry runs in process (cmdExtend machinery; validate)
- [X] T017 [US4] Implement `mg_ledger amend-round6 [--manifest P] [--amendment NAME]` equal to `ledger.py amend-round6` (tools/ledger/round.cpp), used by `round amend dry-run`
- [X] T018 [US4] governance.round6_bootstrap green

## Phase 7: User Story 5 - cutover (P3)

- [X] T019 [US5] Record parity in .autonomy/evidence/MG-840/parity.md: both tools' verdicts (exit code, defect lines) per planted case and on the real tree for premerge, generated-files, bind, round; kept files and reasons (plan A1-A3)
- [X] T020 [US5] Cutover commit: delete scripts/generated_files.py and the folded harnesses (tests/r6/process/test_premerge_freshness.py, test_merge_order.py, test_spec_frozen.py, test_ledger_lint.py, test_generated_files.py, tests/scripts/test_round6_bootstrap.py, planted.py when unused) in the commit that switches their registrations; change CLAUDE.md lines (validate, evidence, owner-review, binding), CONTRIBUTING.md and docs/guides/build.md to mg_ledger commands, plus any docs.* check asserting them
- [X] T021 [US5] Write .autonomy/evidence/MG-840/switch.md: the lead's steps to retire speckit_feature.py and premerge_check.py (brief, prompts.md note to research, agent_slot hook) and later ledger.py/round6_bootstrap.py

## Phase 8: Polish

- [X] T022 Portability scan of the new code and CMake (windows.h, objbase.h, comdef.h, powershell, cmd, WIN32) recorded in parity.md
- [X] T023 Test-count check: `ctest --preset windows-msvc-release -N -R "<named regex>"` gives Total Tests: 7; record ctest-names-after.txt and the diff (only governance.r6_ledger_cpp_bind_diff added)
- [X] T024 Run the 7 named tests in windows-msvc-release (below normal, -j 8); core-release build and tests skipped (B6, gate covers)
- [X] T025 Write .autonomy/evidence/MG-840/ledger-diff.md and test logs (command, exit code, log sha256, revision)
- [X] T026 Merge main (commit at once), Release build, full Release ctest; rerun load timeouts alone; checklists 0 unchecked; P9 report

## Dependencies

Phase 1-2 before all stories. US1 and US2 independent; US3 independent; US4 needs T003/T004; US5 needs US1-US4.
Within each story the test task comes first and fails before the implementation.

## Parallel examples

US1 (bind.cpp), US2 (premerge.cpp), US3 (generated.cpp, ux_render.cpp) and US4 (round.cpp) touch disjoint files after
T002, so they can be developed in parallel; registrations in tests/governance/CMakeLists.txt are edited one at a time.

## Implementation strategy

MVP: US2 (premerge, the hook the lead asked for) and US1 (bind); then US3, US4; cutover last.
