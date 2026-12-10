# Tasks: Byte-equal release-folder manifest (MG-1012)

**Input**: `specs/1012-mg-1012-byte-equal-release-folder-manifest/` (plan.md, spec.md, research.md, data-model.md,
contracts/repro-manifest.md, quickstart.md)

**Tests**: requested (FR-008, constitution V): the planted test is written first and fails while the tool is missing.

## Phase 1: Setup

- [X] T001 Confirm TEMP C:\GIT\MidiGenesis-tmp\mg-1011-1014-buildci and that no path used by tests is under out/r6-evidence, out/r6-holdout or .claude/worktrees/freeze-mg769

## Phase 2: Foundational (test first)

- [X] T002 Write tests/cmake/repro_manifest_test.cmake with planted cases T1-T11 of contracts/repro-manifest.md (folders created under WORK only; T9 uses a path string under out/r6-evidence that is never created; T8 parses docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt), pass line `repro_manifest_test: OK`
- [X] T003 Register `build.repro_manifest` in tests/build.cmake (WORK under the binary dir, PASS_REGULAR_EXPRESSION "repro_manifest_test: OK", TIMEOUT 300)
- [X] T004 Run the test script directly before the tool exists and record that it fails (test-first evidence)

## Phase 3: User Story 1 - Two clean builds give the same manifest (P1)

- [X] T005 [US1] Create cmake/repro_manifest.cmake: argument checks, exit helper (0/1/2), custody refusal (DIR containing `out/r6-evidence`, `out/r6-holdout` or `.claude/worktrees/freeze-mg769` exits 2 before any read), file listing (GLOB_RECURSE, exclusions `*.pdb *.ilk *.exp *.lib *.iobj *.ipdb *.obj *.log *.map *.txt` and `Testing/`), entries "sha256 (64 lower-case hex)  size  path" sorted by path bytes, "\n" endings
- [X] T006 [US1] Implement MODE=write (refuse an empty folder) and MODE=compare (`EQUAL <n> files`, else `DIFF`/`ONLY_A`/`ONLY_B`/`HEADER` lines, exit 1) in cmake/repro_manifest.cmake

## Phase 4: User Story 2 - Folder checked against its recorded manifest (P1)

- [X] T007 [US2] Implement the Qt version reader (Qt6Core.dll, libQt6Core.so*, QtCore framework binary; "Qt X.Y.Z (" string; none/unknown) and the header `release_manifest qt <v> (sha256  size  path, sorted)` in cmake/repro_manifest.cmake
- [X] T008 [US2] Implement MODE=parse (release or bin-root header, `<n> entries, sorted`, `BAD LINE`, `NOT SORTED`) and MODE=check (`MATCH <n> files, qt <v>` or `CHANGED`/`MISSING`/`EXTRA <path>`, exit 1; qt compared for release manifests) in cmake/repro_manifest.cmake

## Phase 5: User Story 3 - Path leaks located (P2)

- [X] T009 [US3] Implement MODE=scan: for each root in ROOTS (split on "|"), both slash directions and either drive-letter case, regex-escaped, search each file with file(STRINGS REGEX) and with ENCODING UTF-16LE; print `LEAK <path> <utf-8|utf-16le> <root>` and `scan: <k> finding(s)`, exit 0, in cmake/repro_manifest.cmake

## Phase 6: User Story 4 - Reproducible-paths option (P2)

- [X] T010 [US4] Declare `option(MIDIGENESIS_REPRODUCIBLE_PATHS "..." OFF)` beside the other options in CMakeLists.txt
- [X] T011 [US4] In mg_apply_flags of cmake/MidiGenesisCompilerFlags.cmake add the guarded repro block: MSVC `/d1trimfile:` for CMAKE_SOURCE_DIR and CMAKE_BINARY_DIR (native separators) and `$<$<CONFIG:Debug,RelWithDebInfo>:/PDBALTPATH:%_PDB%>` for executables and shared/module libraries; GCC/Clang `-ffile-prefix-map=<src>=.` then `-ffile-prefix-map=<bin>=build`; no other flag
- [X] T012 [US1] Add to .github/workflows/windows-ci.yml the workflow_dispatch input `repro` (boolean, default false) and job `repro-release` (if manual and repro, windows-2022, timeout 240, no sccache, checkouts `a` and `repro-second-checkout-b`, Qt 6.8.3, MSVC env, Python 3.12, configure each with `--preset windows-msvc-ci-ninja -DMIDIGENESIS_SCCACHE=OFF -DMIDIGENESIS_REPRODUCIBLE_PATHS=ON`, build Release, write both manifests, scan both folders for both roots, compare, upload manifests and report)

## Phase 7: Polish & verification

- [X] T013 Run the test script directly (no build needed) until `repro_manifest_test: OK`; then rerun MG-1011's ci_signal_policy script (the new job must keep it green)
- [X] T014 Reconfigure the slot tree through the build token (CMakeLists.txt and tests/build.cmake changed) and run `^build\.(repro_manifest|ci_signal_policy)$`, `^(governance|docs)\.` and `^build\.` through the test token (-j 4, --timeout 900); only the 4 known round8/integ failures may fail
- [X] T015 Record in the feature report: evidence (FR-011), the FB-014 record-wiring follow-up for the tools/evidence owner after X06, and the WIN localisation step (SC-004)

## Dependencies & Execution Order

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 (one file, sequential); T010, T011 [after T004]
and T012 are independent files; T013-T015 last.

## Parallel Example

```text
T010 CMakeLists.txt | T012 windows-ci.yml   (while T005-T009 work in cmake/repro_manifest.cmake)
```

## Implementation Strategy

MVP = US1 + US2 (manifest write/compare/check with the Qt version): it serves FB-013 and FB-014 at once. US3 (scan)
and US4 (option) prepare the WIN localisation; the CI job is used after the paid window.

## Targeted test run (2026-12-09 ~21:18 EST, test token 2/3, log C:/GIT/MidiGenesis-tmp/mg-1011-1014-buildci/ctest-t2.log)

`ctest --preset agent-ninja-release -R "^(build|governance|docs)\." -j 4 --timeout 900`: 371/378 passed. build.ci_signal_policy,
build.repro_manifest, build.core_only, build.oracle_warnings, build.incremental_graph, build.option_split_fp,
governance.r7_fp_flags, governance.oracle_independence and governance.r8_dep_graph_* passed. Failures: the 4 known
round8/integ ones (r6_ledger_lint, r6_spec_frozen_at_gate, round6_migration, temp_leak); governance.r6_test_honesty and
governance.r6_tooling_portable (fixed in 91e809f31 and c32c68502, both re-run and passing); governance.r6_evidence_build_record
(EBR-007 "build input after freeze": every Round 8 branch that changes a build input fails it, including MG-1005/1008
commits from the census group; not fixable on a round8 branch without changing the freeze rule, reported to the lead).

## Phase 8: Convergence

- [X] T016 Record the justification for tests/cmake/fixtures/repro_manifest_u16_planted.bin, a committed planted UTF-16LE file outside the plan's file list (it replaced a PowerShell/printf call that governance.r6_tooling_portable refuses), and confirm it holds only the planted root string per plan: Project Structure (unrequested)

Convergence done: T016 the fixture is 76 bytes, UTF-16LE of `MZ C:\MG-Planted-Root\build\src\b.cpp ` (the planted root
only, no real path); it exists because CMake strings cannot hold zero bytes and governance.r6_tooling_portable refuses
host shell commands in test scripts. build.repro_manifest and governance.r6_tooling_portable pass with it.
