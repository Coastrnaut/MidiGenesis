# Tasks: Gate manifest binds compiler version and binary hashes (MG-3693)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ in specs/3693-mg-3693-gate-binary-manifest/
**Tests**: required by the spec (FR-010, SC-001..004), planted inputs only.

## Phase 1: Setup

- [x] T001 Register the planted test `governance.gate_build_manifest` (cmake -DROOT -DWORK -P) in tests/governance/CMakeLists.txt beside the MG-1202 gate tests

## Phase 2: Foundational

- [x] T002 Add `_gate_build_block(out)` to cmake/gate.cmake: compiler path from `build/<family>/CMakeFiles/*/CMakeCXXCompiler.cmake` (last folder by name), banner per research R2 ("cl"/"cl.exe" no arguments, first line containing `Version`; else `--version` first non-empty line; TIMEOUT 30; "unknown" never blank), Qt version per research R3, and the fields of data-model.md

## Phase 3: User Story 1 - The manifest says what was built (P1)

**Independent test**: planted repository with a planted `build/<family>/Release` (a.exe, b.exe, q.dll, notes.txt) and a planted cache and compiler record; one pass-probe run.

- [x] T003 [US1] Append the `build` key after `steps` (before `gate_worktree`) in `_gate_write_manifest` in cmake/gate.cmake, recomputed at each write (FR-001, FR-011); `binaries` sorted by name, only `.exe`/`.dll` directly in the folder (FR-005); `clean_tree` = not `worktree_dirty`, `commit` = `source_revision` (FR-006)
- [x] T004 [US1] Planted checks in tests/governance/gate_build_manifest_test.cmake: the binaries list and hashes, `preset`, `commit`, `clean_tree`, `output_dir`, `output_present`, the Qt version from a planted `Qt6ConfigVersionImpl.cmake`, the compiler line from a planted non-cl compiler (cmake itself, first `--version` line), and the key order
- [x] T005 [US1] Add "build" to the expected key lists in tests/governance/gate_preset_family_manifest_test.cmake (SC-004); tests/r6/gate_workflow/compare_manifests.cmake leaves the new block out when only the new manifest has it (the run-gates.ps1 shape check)

## Phase 4: User Story 2 - Unknown, never blank (P1)

- [x] T006 [US2] Planted checks in tests/governance/gate_build_manifest_test.cmake: compiler record naming a missing compiler gives `unknown`; a `cl.exe` that prints no Version line (a copy of cmake) gives `unknown`; no build folder gives `unknown` versions, `binaries` [] and `output_present` false

## Phase 5: User Story 3 - Drop match (P1)

- [x] T007 [US3] Write cmake/drop_match.cmake per contracts/drop-match.md: `-DDROP`, `-DCOMMIT` (7+ hex, else the folder name `build-proto-<sha>`), `-DEVIDENCE` (default `.autonomy/evidence` of the current folder); line forms `<64 hex> *<path>` and `<64 hex>  <path>`; passed manifests only (research R5); match on any manifest, else differs against the most recent (latest last-step `finished_utc`, then run id); exit 0/1/2/3; writes nothing
- [x] T008 [US3] Planted checks in tests/governance/gate_build_manifest_test.cmake: match (0), a changed DLL and a missing exe (differs, 1, both lines), another commit (no gate, 2), a failed run of the same commit not used, a malformed line / missing SHA256SUMS / no binaries / short commit (refused, 3), a subset drop matches

## Phase 6: Polish

- [x] T009 [P] Document the `build` block and `cmake/drop_match.cmake` in docs/cli/README.md (gate section)
- [x] T010 Build and run the targeted tests: governance.gate_build_manifest, governance.gate_preset_family_manifest, and the gate workflow tests that copy gate.cmake (tests/r6/gate_workflow)
- [x] T011 Do not push before 09:30 EST 2026-12-18; push the branch afterwards and report. Closed 2026-12-18 (reversible lead decision): feature branches are no longer pushed; the lead merges the local branch feat/mg-3693-gate-manifest-2 (rebuilt on 08098016e) and reports it

## Dependencies

T001, T002 → T003 → T004/T005/T006; T007 → T008 (independent of T003); T009 any time; T010 after all; T011 last.
Parallel: T007 with T003-T006 (different files). MVP: US1 + US2 (the record); US3 adds the match.
