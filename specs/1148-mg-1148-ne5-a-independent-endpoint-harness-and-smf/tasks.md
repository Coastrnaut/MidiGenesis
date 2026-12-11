# Tasks: NE5' a, independent endpoint harness and SMF multiset (MG-1148)

**Input**: Design documents from `specs/1148-mg-1148-ne5-a-independent-endpoint-harness-and-smf/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ne5-cli.md, contracts/ne5-reports.md,
quickstart.md

**Tests**: requested by the spec (FR-002, FR-007, SC-001..SC-005). Hand-written expected files and planted cases are
written before the endpoint code (Constitution V). Builds and tests run only through the build and test tokens at
below-normal priority, never in a quiet window, never on study data, and never read or write the frozen bin-root, the
freeze worktree, the reserve-build binaries or MidiGenesis-out folders.

**Organization**: by user story. US1 = independent endpoint and identity (E1); US2 = SMF multiset (E2).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create the folders `tests/oracles/ne5/`, `tests/oracles/ne5/contract/{hex,mid,songs,expected}/`,
  `tests/oracles/ne5/link_planted/{clean,link_core,include_product}/` and `tests/oracles/planted/ne5_link/`
- [X] T002 [P] Write `tests/oracles/ne5/PROTOCOL.md`: Author, Date, Sources read (q10-rule-v2 §4 at research/paper,
  SMF 1.0 structure, the MG-1037 oracle sources reused), Not read (product src/midi reader and writer, src/core), and
  the independence statement of FR-001
- [X] T003 [P] Write `tests/oracles/ne5/contract/README.md`: how fixtures are hand-typed, re-derived with
  `mg_oracle_smf --hex2mid` and pinned in `manifest.sha256`, and how to add a case

---

## Phase 2: Foundational (blocking)

- [X] T004 Write `tests/oracles/ne5/IndependenceCheck.cmake` defining `mg_ne5_assert_independent(<target>)`: walk the
  link closure (LINK_LIBRARIES, INTERFACE_LINK_LIBRARIES, `$<LINK_ONLY:...>`, aliases, transitively) and the
  INCLUDE_DIRECTORIES and INTERFACE_INCLUDE_DIRECTORIES; `message(FATAL_ERROR "ne5 independence: <target>: links
  product library <name>")` for any item matching `mg_*` other than `mg_oracle_*` or `Qt*`/`Qt6::*`, and
  `"ne5 independence: <target>: product include directory <dir>"` for a directory equal to or under
  `<source root>/include` or `<source root>/src` (research R2)
- [X] T005 Write `tests/oracles/ne5/HashSources.cmake` (script mode, `-DSOURCES=<;-list> -DROOT=<source root>
  -DOUT=<file>`): write one LF line `<sha256>  <path relative to ROOT>` per source, sorted by relative path, to OUT
  (data-model "Endpoint identity")

**Checkpoint**: shared CMake pieces exist; story work can start.

---

## Phase 3: User Story 1 - An independent endpoint that cannot link product code (P1) MVP

**Goal**: `mg_oracle_ne5` exists, links and includes no product code, is refused at configure time if it ever does,
is covered by `governance.oracle_independence`, and reports its identity.

**Independent Test**: `ctest -R "^(ne5\.link_check|governance\.oracle_independence)$"` passes (2 of 2 planted projects
fail naming the item, clean project configures; 8/8 planted oracle cases); `mg_oracle_ne5 --identity` prints the same
three lines twice.

### Tests for User Story 1 (write first)

- [X] T006 [P] [US1] Write the three planted projects `tests/oracles/ne5/link_planted/clean/CMakeLists.txt`,
  `link_core/CMakeLists.txt` and `include_product/CMakeLists.txt` (`project(... LANGUAGES NONE)`, include
  `IndependenceCheck.cmake` given as `-DNE5_CHECK=<path>`, one INTERFACE target `mg_oracle_ne5_planted`; link_core
  links an INTERFACE stand-in named `mg_core`; include_product sets INTERFACE_INCLUDE_DIRECTORIES to
  `${NE5_ROOT}/include`; each calls `mg_ne5_assert_independent(mg_oracle_ne5_planted)`)
- [X] T007 [US1] Write `tests/oracles/ne5/LinkCheck.cmake` (`-DCHECK= -DROOT= -DPLANTED= -DWORK=`): configure each
  planted project with `-DNE5_CHECK=<CHECK> -DNE5_ROOT=<ROOT>` into a fresh `WORK/<name>` with `${CMAKE_COMMAND} -S -B`; require clean exit 0, link_core non-zero
  with `links product library mg_core`, include_product non-zero with `product include directory`; print
  `ne5 link check: 2/2 planted detected, clean ok`; FATAL_ERROR on any miss
- [X] T008 [P] [US1] Write the planted endpoint variant `tests/oracles/planted/ne5_link/planted_ne5.cpp` (a `main`
  that includes the product header `midigenesis/core/project.h`, as in `planted/include_case/planted_include.cpp`)
- [X] T009 [US1] In `tests/oracles/OracleIndependenceTest.cmake` require `target=mg_oracle_ne5` in the real list and
  count the planted `mg_oracle_planted_ne5` (reported as linking mg_core and including a product header) as one more
  detected case; in `tests/oracles/CMakeLists.txt` add `mg_add_oracle_target(mg_oracle_planted_ne5 LIST planted
  EXCLUDE_FROM_ALL SOURCES .../planted/ne5_link/planted_ne5.cpp)` with `target_link_libraries(... PRIVATE mg_core)`
  and `target_include_directories(... PRIVATE ${PROJECT_SOURCE_DIR}/include)`, and change the PASS_REGULAR_EXPRESSION
  of `governance.oracle_independence` from `7/7` to `8/8 planted cases detected`

### Implementation for User Story 1

- [X] T010 [US1] Write `tests/oracles/ne5/ne5.h` and the identity part of `tests/oracles/ne5/ne5.cpp`: read the binary
  named by `argv[0]` (made absolute with `std::filesystem`; refuse when it is not an existing file) and
  `mg_oracle_ne5.sources` beside it; `binary_sha256`, `sources_sha256`, `endpoint_hash = sha256("ne5-endpoint-v1\n" +
  binary_sha256 + "\n" + sources_sha256 + "\n")` using `tests/oracles/fileformat/sha256.h`; standard C++20 only
- [X] T011 [US1] Write `tests/oracles/ne5/main.cpp`: argument parsing for `--identity` and `--song/--out`
  (contracts/ne5-cli.md); `--identity` prints `binary_sha256=`, `sources_sha256=`, `endpoint_hash=` lines; every
  refusal prints one `ne5: refused: <reason>` stderr line and exits with nothing written: 2 usage, 7 every
  refusal including an unreadable identity or input (MG-1023 table)
- [X] T012 [US1] Write `tests/oracles/ne5/Register.cmake` and include it from `tests/oracles/CMakeLists.txt`:
  `mg_add_oracle_target(mg_oracle_ne5 SOURCES ne5/main.cpp ne5/ne5.cpp fileformat/smf.cpp fileformat/tuples.cpp
  fileformat/sha256.cpp metric_family/json.cpp)`; POST_BUILD `HashSources.cmake` writing
  `$<TARGET_FILE_DIR:mg_oracle_ne5>/mg_oracle_ne5.sources`; `include(IndependenceCheck.cmake)` and
  `cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL mg_ne5_assert_independent mg_oracle_ne5)`; register
  `ne5.link_check` (TIMEOUT 120, judged by exit code)
- [X] T013 [US1] Build `mg_oracle_ne5` through the build token and run
  `ctest -R "^(ne5\.link_check|governance\.oracle_independence)$"` through the test token; run `--identity` twice and
  compare

**Checkpoint**: US1 passes alone (MVP: an independent, identified endpoint).

---

## Phase 4: User Story 2 - Canonical note multiset through the independent parser (P1)

**Goal**: `mg_oracle_ne5 --song --out` writes the deterministic multiset TSV and JSON report and fails planted songs
with their named codes.

**Independent Test**: `ctest -R "^ne5\.independent_multiset$"` passes.

### Fixtures and expected outputs for User Story 2 (hand-written before code)

- [X] T014 [P] [US2] Hand-type `tests/oracles/ne5/contract/hex/f01_basic.hex` (format 1, division 480: conductor track
  without a name or notes; track "Piano" ch 0 with two identical notes 60/90 [0,480) and one note ended by a
  velocity-0 note-on; track "Bass" ch 1), `f02_two_channels.hex` (one track, same pitch on channels 0 and 1),
  `f03_division96.hex` (division 96, two windows covered), with per-event delta and absolute tick comments
- [X] T015 [P] [US2] Hand-type the planted listings `tests/oracles/ne5/contract/hex/p_unclosed.hex`,
  `p_unmatched_off.hex`, `p_unmapped.hex` (a note track "Lead" missing from the role map), `p_dup_name.hex` (two
  note tracks named "Piano") and `p_no_name.hex` (a note track without a name)
- [X] T016 [US2] Produce `tests/oracles/ne5/contract/mid/*.mid` once with `mg_oracle_smf --hex2mid` and write
  `contract/manifest.sha256` (one line per `.mid`, plus the reused `../../fileformat/planted/corrupt_truncated_chunk.mid`
  and `corrupt_smpte.mid`)
- [X] T017 [P] [US2] Write song inputs `tests/oracles/ne5/contract/songs/*.json` in the `ne5-song-v1` form
  (contracts/ne5-reports.md; `song_id` matches `[A-Za-z0-9_-]`, 1-64 characters; each window `0 <= start_tick <
  end_tick`): f01..f03 passing; `p_missing_window` (f01 with a third window [3840, 5760) holding no note);
  `p_empty_track` (f01 with an extra role map entry "Strings": "pad" naming a track that has no notes in the SMF);
  `p_corrupt` (corrupt_truncated_chunk.mid); `p_smpte` (corrupt_smpte.mid); `p_missing_record` (no `windows`);
  `p_division` (division 960 for f01); and one each for p_unclosed, p_unmatched_off, p_unmapped, p_dup_name, p_no_name
- [X] T018 [P] [US2] Hand-write `tests/oracles/ne5/contract/expected/f01_basic.multiset.tsv`,
  `f02_two_channels.multiset.tsv`, `f03_division96.multiset.tsv` (column line plus event lines, without the header
  line; f01 has count 2 for the identical pair) and `expected/<case>.verdict.txt` for every case (`exit=`, `verdict=`,
  `failure=<code> <key field>` lines, as in contracts/ne5-reports.md), before any code
- [X] T019 [US2] Write `tests/oracles/ne5/contract/cases.txt` (`case <name> <song json> <expected stem>`;
  `refuse <name> overwrite|path` rows) and `tests/oracles/ne5/Ne5Multiset.cmake`: re-derive each `.mid` from hex and
  check `manifest.sha256`; per case run the endpoint into a fresh `WORK/<case>`; compare exit code, verdict and
  failure codes; compare the TSV after line 1 byte for byte; check line 1's `endpoint_hash=` equals `--identity`;
  run passing cases twice into two folders and compare both files whole (SC-004); check that no TSV exists for
  `p_corrupt`/`p_smpte`; check the overwrite refusal (second run into the same folder exits 7 and leaves both files
  unchanged) and the path refusal (an `--out` path with a `r6-holdout` component under WORK exits 7 and creates
  nothing); FATAL_ERROR on any failure; print `ne5 independent multiset: N/N cases`
- [X] T020 [US2] Register `ne5.independent_multiset` in `tests/oracles/ne5/Register.cmake`
  (`-DNE5=$<TARGET_FILE:mg_oracle_ne5> -DSMF=$<TARGET_FILE:mg_oracle_smf> -DDIR=... -DWORK=${CMAKE_BINARY_DIR}/oracles/ne5`,
  TIMEOUT 300, judged by exit code) and confirm it fails before T021-T023 exist

### Implementation for User Story 2

- [X] T021 [US2] In `tests/oracles/ne5/ne5.cpp` read the song input with `metric_family/json.cpp`: schema
  `ne5-song-v1`, `song_id` (`[A-Za-z0-9_-]`, 1-64 characters, else refusal exit 7), `smf` relative to the song file,
  `division`, `windows` (absent, empty or malformed -> `missing_record`; each `0 <= start_tick < end_tick`),
  `role_map` (absent or malformed -> `missing_record`); apply the path rules (no `MidiGenesis-out` or `r6-holdout`
  component) to every input and output path
- [X] T022 [US2] In `tests/oracles/ne5/ne5.cpp` build the multiset: `oracle::parseSmf` (refusal -> `smf_refused` with
  reason, offset, track, status; no TSV), `division_mismatch`, per track `oracle::pairNotes` (flags ->
  `unclosed_note`/`unmatched_off`, each reported once from the pairing flag; a pair with `closedAtEnd` is left out
  of the multiset, never kept as closed; notes of a track missing from the role map stay in the multiset with role
  `unmapped` and add one `unmapped_role` failure per track, data-model.md "Unpaired notes"), track name =
  first FF 03 text, `track_id_ambiguous`, `unmapped_role`, `empty_track` (role-mapped names with no notes or no such
  track), `ignored_tracks`, `missing_window` (no on tick in [start, end)); canonical events in raw ticks with counts
- [X] T023 [US2] In `tests/oracles/ne5/ne5.cpp` write the reports (contracts/ne5-reports.md): TSV header line with
  `endpoint_hash`, `smf_sha256`, `song_sha256`, column line, sorted event lines (role and track byte-wise, others
  numeric), LF; JSON with the fixed key order, sorted failures, verdict; refuse when either file exists; no time stamp,
  host name or absolute path; exit 0/5 by verdict
- [X] T024 [US2] Build through the build token and run `ctest -R "^ne5\."` through the test token until it passes

**Checkpoint**: US1 and US2 pass.

---

## Phase 5: Polish and cross-cutting

- [X] T025 Run the regression set through the test token:
  `ctest -R "^(oracle\.smf_contract|governance\.r6_oracle_smf_parity|oracle\.lock_contract|governance\.oracle_independence|ne5\..*)$"`
  and `ctest -R "^(governance|docs)\."` (SC-005, cycle-time rule 2)
- [X] T026 [P] Check that no new test needs a `governance.r6_test_honesty` entry (both new tests are judged by exit
  code) and that `governance.qt_free_core` and the configure-time mg_core link check still pass
- [X] T027 Run the quickstart.md scenarios 1-5 and record the logs for the gate evidence

---

## Dependencies and execution order

- Setup (T001-T003) -> Foundational (T004-T005) -> US1 (T006-T013) -> US2 (T014-T024) -> Polish (T025-T027).
- US2 needs US1's target and identity (T010-T012); its fixture tasks T014-T018 can start right after T001.
- Within US1: T006 and T008 before T007 and T009; tests (T006-T009) before T010-T012.
- Within US2: T014/T015 -> T016 -> T017/T018 -> T019 -> T020 -> T021 -> T022 -> T023 -> T024.

## Parallel examples

- After T001: T002, T003, T006, T008, T014, T015 touch different files and can run together.
- After T016: T017 and T018 together.

## Implementation strategy

MVP is US1 (an independent, identified endpoint that cannot link product code). US2 then adds the multiset on the same
target. MG-1149 extends `tests/oracles/ne5/` with the rebuild, lineage, receipts and frozen version hash.


**Finish notes (2026-12-11):** targeted run after `git merge origin/main` (log build/s2_targeted.log in slot-1, 1587 tests, regex `^(core|cli|listen|studio|evidence|oracle|ne5|ne6|governance|docs|mcp)\.`): every test of this feature passed. The 8 failures were load timeouts (r6_ledger_cpp_record_diff, r6_repo_check_helpers, r7_tests_no_holdout_names; all pass on rerun), a stale README status count from round8/specs (fixed in 788ba6f8b), missing pin classes and test-honesty reasons for the S2 fixtures (fixed), the MG-1140 listen error rows not read by core.r6_exit_table_unified (one-line parse fix), and governance.r6_evidence_build_record (build inputs changed after the freeze by commits outside this group; not caused by S2).
