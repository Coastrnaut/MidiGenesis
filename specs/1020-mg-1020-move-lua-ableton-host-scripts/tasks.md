---
description: "Task list for MG-1020 DAW host scripts to tools/daw; installed tree without a checkout"
---

# Tasks: DAW host scripts to tools/daw; installed tree without a checkout (MG-1020)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/install-tree-test.md
**Tests**: requested (SC-001..004).

## Phase 1: Setup

- [X] T001 `git mv docs/lab/engineering/owner-tools/daw/reaper_import_check.lua tools/daw/reaper_import_check.lua` and `git mv docs/lab/engineering/owner-tools/daw/ableton/MidiGenesisCheck/__init__.py tools/daw/ableton/MidiGenesisCheck/__init__.py` (bytes unchanged)

## Phase 2: User Story 1 - owner runs the DAW checks from tools/daw (P1)

- [X] T002 [US1] cmake/owner/reaper_import.cmake: header comment, script path, dry-run message name `tools/daw/reaper_import_check.lua`
- [X] T003 [P] [US1] cmake/owner/ableton_import.cmake: header comment and stage copy from `tools/daw/ableton/MidiGenesisCheck/__init__.py`
- [X] T004 [P] [US1] tools/repo_check/checks/no_python_tooling.cpp: allow-list entry `tools/daw/ableton/` (same reason "Ableton Live Remote Script (Live runs Python)") replaces the old folder entry; self-test path `tools/daw/ableton/x/__init__.py`
- [X] T005 [P] [US1] tools/repo_check/checks/daw_reports.cpp comment and scripts/README.md paths

## Phase 3: User Story 2 - installed tree without a checkout (P1)

- [X] T006 [US2] tests/r8/install/install_tree.cmake: SC-001 digests of the two moved scripts (LF-folded; lua b712500c012c739a89973c453a503ca010c6c9f5b255bcaeef93fe3b7922264a, py 2eec7c9325b51b1b0ce98ecd73e9c1e69bb17f5c8442d0f94c790998027bbddb); `cmake --install <BUILD> --prefix "<WORK>/mg install tree"` (failure: exit code and log end, stop); manifest `<WORK>/installed-manifest.txt` lines `<relative path>\t<size>\t<sha256>` sorted; build-tree `generate --preset techno --seed 7`; installed generate and `midi-export` from `<WORK>/elsewhere` with PATH = OS folders only; SMF byte equality
- [X] T007 [US2] Register `cli.r8_install_tree_offline` in tests/cli/CMakeLists.txt (TIMEOUT 900, pass line per contracts/install-tree-test.md)

## Phase 4: User Story 3 - docs dependencies caught (P2)

- [X] T008 [US3] In install_tree.cmake: docs-absence rule ("exit 0 and neither stdout nor stderr contains `docs/` or `docs\`") applied to generate and midi-export; planted run `midigenesis validate docs/planted.mid` from `<WORK>/elsewhere` must be flagged

## Phase 5: Polish

- [X] T009 Build and run cli.r8_install_tree_offline, the owner-tools repo_check test, the no-Python-tooling test and `^(governance|docs)\.`; record results here
  Result (2026-12-09, slot-1, build agent-ninja-release): feature and touched-area tests 61/62 (build/r8-test1.log; the one failure, cli.r8_install_tree_offline, fixed and passing in r8-test4/r8-test7); `^(governance|docs)\.` 373/380 (r8-test5.log). The 7 failures: known governance.r6_evidence_build_record, r6_spec_frozen_at_gate, temp_leak (listed, not fixed), and four caused by this group, fixed in a7f06d7c9 and 37dc93209 (r6_pin_manifest: moved-file digests classified as determinism pins; cmake_script_policy: cmake_minimum_required in cmake/MidiGenesisResources.cmake; r6_test_honesty: reasons for the four G5 drivers; r6_studio_catalog_docs: command catalog regenerated). Re-run after the fixes: 14/14 passed (r8-test7.log).
- [X] T010 git grep: no code, cmake or test file names the old script paths (history files excluded)

## Dependencies

T001 → T002..T005; T006 → T007, T008. US2 and US1 are independent after T001. Parallel: T003, T004, T005.

## Phase 6: Convergence

- [X] T011 Reconcile the install path requirement with the test: tests/r8/install/install_tree.cmake installs into a prefix with spaces only, while FR-005 and US2 require spaces and non-ASCII characters; amend FR-005/US2/SC-002 wording to the spaces-only prefix with the non-ASCII part handed to the lead as finding F-1020-1 (Qt attribution step, `mg_repo_check qt-attribution generate`, fails on a non-ASCII prefix; R8F07-AC05 unicode part open), in specs/1020-mg-1020-move-lua-ableton-host-scripts/spec.md per FR-005 (contradicts)

## Phase 7: Convergence

- [X] T012 Fix finding F-1020-1 in cmake/qt_attribution.cmake: start `mg_repo_check qt-attribution generate` inside the install prefix and pass the prefix as `--package .`, so a prefix with characters outside the Windows ANSI code page never goes through the program's narrow command line; same page bytes as before, every refusal kept, per US2 and R8F07-AC05 (partial)
- [X] T013 Extend tests/r8/install/install_tree.cmake and its registration in tests/cli/CMakeLists.txt: keep the spaces-only install `<WORK>/mg install tree` and add a second install into a prefix with spaces and non-ASCII characters on Windows; both installs hold the same files and both run generate, midi-export and the planted docs run, per FR-005 and SC-002 (partial)
- [X] T014 Restore the spaces and non-ASCII wording that T011 narrowed (Clarifications, US2, FR-005, SC-002, SC-003) in spec.md, contracts/install-tree-test.md and plan.md, per FR-005 (contradicts)
  Check (2026-12-12, no build, no ctest): install_tree.cmake run with plain `cmake -P` against a copied install script and
  programs built on 2026-12-08, with the real Qt deployment step: OK line with 84 files, 2/2 prefixes, 2/2 equal, 4/4
  docs-free, 2/2 planted. The same run with the old qt_attribution.cmake installs the spaces prefix and fails on the
  non-ASCII prefix. The registered test cli.r8_install_tree_offline runs in the gate.
