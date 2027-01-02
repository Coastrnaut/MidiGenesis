# Tasks: MG-4111 Every program names the commit it was built from

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder
**Tests**: required (FR-007: planted faults)
**CTest regex**: `^(cli\.(version|r6_version_json|commit_free_exports)|governance\.drop_commit(_selftest)?)$` (5 tests; `ctest -N -R` must list 5)
**Planted faults**: PF-1 a second commit after the last header write (US1 3), PF-2 no repository (US1 4), PF-3 a changed tree (US1 2), PF-4 a drop of another commit (US3 2), PF-5 `-dirty` and `unknown` in a drop (US3 3), PF-6 a folder without a commit and a drop with no program (US3 4), PF-7 the commit in an exported MIDI file (US4 2)

## Phase 1: Foundational (the build-time commit)

- [x] T001 cmake/MidiGenesisBuildProvenance.cmake: script mode `-DMG_COMMIT_HEADER=<file>` (with `-DMG_PROVENANCE_DIR`) writes `#define MG_BUILD_SOURCE_COMMIT "<value>"` and rewrites the file only when its bytes differ; remove the define from build_provenance_config.h; header comment (FR-001, FR-004)
- [x] T002 src/CMakeLists.txt: run the header mode once at configure, add the custom target `mg_build_commit` with the header as BYPRODUCTS, `add_dependencies(mg_core mg_build_commit)`; comment at lines 109-111 says the commit is taken at every build
- [x] T003 src/core/build_provenance.cpp and include/midigenesis/core/build_provenance.h: include `midigenesis/build_commit.h`; `BuildProvenance::commitText()` gives `commit <10>`, `commit <10> with changes` or `commit unknown`

## Phase 2: User Story 1 - a program says which commit it is (P1)

- [x] T004 [US1] src/cli/version_cli.cpp: text form `midigenesis <version> <commitText>` (FR-002)
- [x] T005 [US1] tools/evidence/cli.cpp: text form `<kToolVersion> <commitText>`, JSON result adds `sourceCommit`; kToolVersion unchanged (FR-003)
- [x] T006 [US1] tests/scripts/r6_version_json_check.cpp: the header mode on the temporary repository (clean, PF-3 changed, PF-1 a second commit, a second run keeps the bytes, PF-2 outside git gives unknown); the text form of midigenesis (and mg_evidence when given) matches its JSON; tests/playback/CMakeLists.txt passes mg_evidence to cli.r6_version_json

- [x] T013 [US1] src/cli_ws/ws_cli.cpp and src/cli_ws/mcp_main.cpp: the text forms end with the commit; cli.r6_version_json checks both when they are given (FR-002a)

## Phase 3: User Story 3 - a drop names its commit (P2)

- [x] T007 [US3] cmake/drop_commit.cmake: `-DDROP`, `-DCOMMIT`, the four programs, `drop_commit_compare`, exit 0/1/3 with the messages of plan item 5, `-DSELFTEST=ON` (FR-006)
- [x] T008 [US3] tests/governance/drop_commit_test.cmake and its registration (governance.drop_commit, governance.drop_commit_selftest) in tests/governance/CMakeLists.txt; both names on MG_GATE_GOVERNANCE in tests/gate_scope.cmake; honesty reasons for drop_commit.cmake and drop_commit_test.cmake in tests/r6/end_user_paths/honesty-reasons.json (PF-4, PF-5, PF-6)

## Phase 4: User Story 4 - outputs without the commit (P1)

- [x] T009 [US4] tests/cli/commit_free_exports.cmake and its registration cli.commit_free_exports (tests/cli/CMakeLists.txt); honesty reason (PF-7, FR-005)

## Phase 5: Polish

- [x] T010 [P] docs/guides/quickstart.md:168-169 and 497-498: the checked examples (`mg-verify`, matched by docs.check through tools/repo_check/checks/docs_check.cpp:281-297) show `midigenesis 0.1.0 commit ...`; the drop step in the resume rules is the lead's to add (named in the report, not edited here)
- [x] T011 (open again 2026-12-31: taken over to a newer main; needs a run there) After the shared build: run the CTest regex through the test pool; US2 by hand from the Ninja log (no compile on a second build, one after a commit); `cmake -DDROP=C:/GIT/MidiGenesis-tmp/build-proto-1996e5c352 -P cmake/drop_commit.cmake` ends with exit 1 naming 6322d454fc (SC-003); converge table (FR/SC to code line and assertion)
  Result 2026-12-23 (build of ff2a35c085, logs in C:/GIT/MidiGenesis-tmp/spec6-logs):
  - CTest (ctest-1.log): cli.version, cli.r6_version_json, governance.drop_commit, governance.drop_commit_selftest passed; cli.commit_free_exports failed because the test took manifest.json (the hash list) for the export manifest. Fixed in 4436ce7635: the export manifest is generation_settings.json (schema midigenesis.reproducibility); its `build` object and the toolchain record's `environment.toolchain.sourceCommit` are removed before the search; then it passed (ctest-4111-cfe.log, 5/5 with the first run). The toolchain record also carries the commit; that is our reading of "the manifest's build object" in FR-005 and is named for the lead.
  - Drop check (drop-commit-4111.log): `cmake -DDROP=C:/GIT/MidiGenesis-tmp/build-proto-1996e5c352 -P cmake/drop_commit.cmake` exits 1, "drop-commit: differs", midigenesis, midigenesis_ws and midigenesis_ws_mcp name 6322d454fcd43ccd4c460dda033c3e022799d299 against folder 1996e5c352; mg_evidence of that old drop names no commit (it predates FR-003).
  - US2: a second build of `midigenesis` with no change ran only the commit step and compiled 0 files (build-us2-a.log); the build after commits (HEAD 695f413911) compiled exactly 1 file, src/core/build_provenance.cpp, then linked mg_core and midigenesis (build-us2-b.log, MG_SOURCE_COMMIT=695f413911...-dirty; -dirty from the untracked RESUME.md and the local .specify/feature.json).

  | Item | Code | Assertion |
  |------|------|-----------|
  | FR-001 | cmake/MidiGenesisBuildProvenance.cmake:7-43 (taken in script mode, header rewritten only on change; `unknown` without git), src/CMakeLists.txt:112-125 (target mg_build_commit) | tests/scripts/r6_version_json_check.cpp VJ-017 (outside git), VJ-019 and VJ-030/031 (header mode on a planted repository) |
  | FR-002 | src/core/build_provenance.cpp:72-79 (`commitText`), src/cli/version_cli.cpp:15 | cli.version; VJ-013 |
  | FR-003 | tools/evidence/cli.cpp:152 | cli.r6_version_json (VJ-007 on each program's JSON) |
  | FR-004 | the header is rewritten only when its bytes change (MidiGenesisBuildProvenance.cmake:43) | by hand: build-us2-a.log (0 compiled), build-us2-b.log |
  | FR-005 | no product change; export writes the build provenance only in generation_settings.json (src/export/package.cpp:918) | cli.commit_free_exports (tests/cli/commit_free_exports.cmake, planted MIDI copy caught) |
  | FR-006 | cmake/drop_commit.cmake | tests/governance/drop_commit_test.cmake:51-93 (4 cases), drop-commit-4111.log |
  | FR-007 | the plants above | each check names its plant |
  | SC-001 | as FR-001/FR-002 | VJ-013..VJ-031 |
  | SC-002 | as FR-004 | build-us2-a.log, build-us2-b.log |
  | SC-003 | as FR-006 | governance.drop_commit "4 cases" and the 1996e5c352 drop refused |
  | SC-004 | as FR-005 | cli.commit_free_exports passed after 4436ce7635 |

## Dependencies

T001 → T002 → T003 → T004, T005 → T006; T007 → T008; T009 after T003; T011 last. US2 has no code task of its own: T001-T002 carry it, T011 measures it.

## State (2026-12-23 01:30 EST)

Code for T001-T010 is written and committed, never compiled or run; every box stays open for the run and an
independent reader. Next: the second shared round builds this branch (new configure needed: src/CMakeLists.txt and
tests changed), then T011 runs the CTest regex above and the by-hand checks, and the converge table is written.

## Phase 6: Convergence

A reader found on 2026-12-23 that the row SC-004 of T011's table says too much: cli.commit_free_exports searched no MGL text, no `.mgproj` and not every metric. The test now does; it has no log on a build of this branch yet.

- [x] T012 Run cli.commit_free_exports on a build of this branch with a saved log: the exported files, the MGL text, the saved `.mgproj` and `analyze --all` hold no commit, and 3 of 3 planted copies are caught; then read docs.check's log for the two examples of docs/guides/quickstart.md per FR-005, FR-007, SC-004, US4/AC4 (partial)
