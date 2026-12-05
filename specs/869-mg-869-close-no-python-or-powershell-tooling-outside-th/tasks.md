# Tasks: Close: no Python or PowerShell tooling outside the allowed places (reduced MG-869)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md in
`specs/869-mg-869-close-no-python-or-powershell-tooling-outside-th/`
**Tests**: required (test-first). Named tests: `governance.r6_no_python_tooling`, `governance.r6_no_python_tooling_selftest`.
Existing suites kept green: `governance.workspace_adr`, `governance.workspace_adr_negative`,
`governance.r6_repo_check_batch_parity`, `governance.r6_agent_slot_refusals`, `governance.r6_premerge_freshness`,
`governance.r6_test_lists_per_area`, `governance.r6_tooling_portable`.

## Phase 1: Setup

- [X] T001 Configure the slot (`cmake --preset windows-msvc`) and build `mg_repo_check` and `mg_ledger` (Release, below normal, -j 8) in build/windows-msvc
- [X] T002 Record the inventory of tracked Python/PowerShell files at the base commit (git ls-files) in .autonomy/evidence/MG-869/inventory-base.txt

## Phase 2: Foundational

- [X] T003 Register the four tests of batch R6-293 in tests/repo_check/batches/r6-293.cmake (`governance.r6_no_python_tooling`, `governance.r6_no_python_tooling_selftest`, and, once the port exists, `governance.workspace_adr`, `governance.workspace_adr_negative`) and add tests/repo_check/parity/r6-293.json

## Phase 3: User Story 1 - new Python/PowerShell outside the allowed places fails (P1)

**Independent test**: planted not-allowed cases of `governance.r6_no_python_tooling_selftest`.

- [X] T004 [US1] Write the self-test cases first in tools/repo_check/checks/no_python_tooling.cpp: planted `scripts/new_check.py`, `tests/foo/bar.ps1`, `tools/x/Run.PS1`, `tests/x/helper.psm1`, `scripts/ledger2.py` beside a pending file entry, `docs/labx/a.py` each expect exit 1 with a `[not-allowed]` DEFECT naming the file; run them against a stub run function and see them fail
- [X] T005 [US1] Implement file classification (extensions .py .pyw .ps1 .psm1 .psd1, any letter case) and whole-component folder matching in tools/repo_check/checks/no_python_tooling.cpp; the US1 cases pass

## Phase 4: User Story 2 - the current tree and the allowed places pass (P1)

**Independent test**: `governance.r6_no_python_tooling` on the repository; allowed cases of the self-test.

- [X] T006 [US2] Add self-test cases first: each permanent place (`docs/lab/x/tool.py`, `scripts/r6/x.py`, `.specify/scripts/python/x.py`, `scripts/daw/ableton/x/__init__.py`, `scripts/owner/hyperv-clean-vm.ps1`, `tests/r6/runner/x.py`, `specs/rp-001-x/y.py`) passes with an ALLOWED line; `tests/r6/hardening/x.py` passes with `PENDING MG-866`; an empty temporary entry prints RESOLVED; a missing hyperv file fails with `stale allowlist entry`; `.pyc` and `.md` files are ignored
- [X] T007 [US2] Implement the allowlist (permanent; MG-866 folders; MG-869b files; MG-869c (port) files, each with reason) and the output contract (contracts/no-python-tooling.md) in tools/repo_check/checks/no_python_tooling.cpp
- [X] T008 [US2] Run `governance.r6_no_python_tooling` on the tree; every file outside a permanent place is PENDING with its successor (0 unexplained)

## Phase 5: User Story 4 - workspace ADR check in C++ (P2)

**Independent test**: `governance.workspace_adr`, `governance.workspace_adr_negative`, subcommand self-test, parity record.

- [X] T009 [US4] Write the self-test cases first in tools/repo_check/checks/workspace_adr.cpp (real ADR passes; negative fixture fails; planted missing section, second decision line, source outside S360..S379 fail with their ERROR lines; missing ADR exits 2)
- [X] T010 [US4] Port scripts/workspace_adr_check.py to tools/repo_check/checks/workspace_adr.cpp (options --adr/--sources, same lines and exit codes; register read with helpers/source_register.h)
- [X] T011 [US4] Run both programs on the current tree, the negative fixture and the planted cases; write .autonomy/evidence/MG-869/parity.md and tests/repo_check/parity/r6-293.json (exit, defects, digest)
- [X] T012 [US4] In one commit: move the two registrations from tests/governance/CMakeLists.txt to tests/repo_check/batches/r6-293.cmake (same names) and delete scripts/workspace_adr_check.py

## Phase 6: User Story 5 - slots and gates without the wrappers (P2)

**Independent test**: `governance.r6_agent_slot_refusals`, `governance.r6_premerge_freshness`.

- [X] T013 [US5] Change tests/r6/agent_slot/slot_refusals_test.cmake first: default pre-merge case runs with `MG_LEDGER` (no Python, no copied script) and a new "no mg_ledger found" refusal case; update its registration in tests/governance/CMakeLists.txt to pass `MG_LEDGER=$<TARGET_FILE:mg_ledger>`
- [X] T014 [US5] Switch the default pre-merge command of cmake/agent_slot.cmake to `mg_ledger premerge` (MG_LEDGER variable/env, repository Release build, PATH; refusal message otherwise); update its header comment
- [X] T015 [US5] Retire `governance.run_gates_worktree`: run it once on the base, store the redacted output under .autonomy/evidence/MG-869/retired/, record the row in docs/lab/engineering/rounds/round6/retired-checks-mg869.md; remove its registration in tests/governance/CMakeLists.txt, tests/scripts/test_run_gates_worktree.py and its name in tests/r6/process/test-names-before-split.txt
- [X] T016 [US5] Delete scripts/run-gates.ps1, scripts/preflight.ps1, scripts/check-repro.ps1, scripts/agent_slot.ps1; update comments that point at them as live (tests/governance/CMakeLists.txt, tests/r6/process/premerge_freshness.cmake)
- [X] T017 [US5] Move scripts/repo_files.py to tests/r6/holdout_sealed/repo_files.py and point check_holdout_sealed.py at it; delete scripts/source_register.py and scripts/register_layout_measure.py; update comments in tests/repo_check/batches/r6-274.cmake, r6-278.cmake, tools/repo_check/repo_check.h, helpers/files.cpp, helpers/selftest.cpp, helpers/source_register.h

## Phase 7: User Story 3 - docs name the successors (P1)

**Independent test**: docs rule of `governance.r6_no_python_tooling` and its self-test cases.

- [X] T018 [US3] Add self-test cases first: a planted `docs/guides/x.md` and `CLAUDE.md` line naming `scripts/run-gates.ps1` / `agent_slot.ps1` fail with `[deleted-script-in-docs]`; `cmake/agent_slot.cmake` does not; missing scripts/README.md fails; a README that omits a remaining file fails; an unreadable file list exits 2 with an input error
- [X] T019 [US3] Implement the docs rule and the README rule in tools/repo_check/checks/no_python_tooling.cpp
- [X] T020 [US3] Write scripts/README.md (what is left and why; each remaining file or folder with its allowlist reason or pending successor)
- [X] T021 [US3] Switch CLAUDE.md engineering sections (gate rule, cycle-time rule 1, warm slots, throughput rule 1 sentence on MG-869 pulled forward 2026-12-05), CONTRIBUTING.md, README.md, docs/guides/build.md, docs/guides/troubleshooting.md, docs/guides/developer-architecture.md, docs/process/speckit.md, docs/architecture/portability.md and docs/lab/engineering/process/regression-and-ci.md to the successor commands

## Phase 8: Polish and evidence

- [X] T022 Re-run `cmake --preset windows-msvc`, build Release, test-count check `ctest --preset windows-msvc-release -N -R "^(governance\.r6_no_python_tooling|governance\.r6_no_python_tooling_selftest)"` = 2
- [X] T023 Run the named tests and the kept suites (regex in quickstart.md) in windows-msvc-release; core-release skipped (B6, the gate covers it); record the guard's wall time (FR-012, under 5 s) from the ctest log
- [X] T024 Write .autonomy/evidence/MG-869/allowlist.md (guard output, allowlist with reasons, pending files with successors, docs/lab references to deleted scripts; command, exit code, log sha256, revision; no home paths)
- [X] T025 Merge main (committed at once), Release build and full Release ctest -j 8 (below normal, --timeout 900); rerun load timeouts alone; record counts in the evidence
- [X] T026 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), slot clean, final report (P9)

## Dependencies

- Phase 2 before 3-7. US1 → US2 (same file). US4 independent of US1/2 (different file). US5 independent. US3 after US2 (same file) and after T016/T017 (README content).
- Parallel: T009-T011 [US4] can run beside T004-T008; T013-T014 beside both.

## Implementation strategy

MVP = US1 + US2 (the guard). Then US4 (port), US5 (deletions), US3 (docs), polish.

## Phase 9: Owner request (Divergence 3)

- [X] T027 [US2] Move scripts/daw and scripts/owner tools to docs/lab/engineering/owner-tools/ with git mv; switch cmake/owner/ableton_import.cmake, cmake/owner/reaper_import.cmake, tools/repo_check/checks/{owner_scripts,release_docs,tooling_portable,daw_reports,no_python_tooling}.cpp (with planted cases), docs/lab/engineering/release/packaging.md, docs/lab/owner/owner-validation.md and scripts/README.md per FR-014
- [X] T028 [US2] Run governance.owner_scripts, governance.release_docs, governance.r6_tooling_portable (each with _selftest), governance.r6_owner_tools_cmake and the no-python-tooling tests in windows-msvc-release per SC-006
