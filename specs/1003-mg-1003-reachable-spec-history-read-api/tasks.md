# Tasks: Reachable spec history read API (MG-1003)

**Input**: specs/1003-mg-1003-reachable-spec-history-read-api/ (spec, plan, research, data-model, contracts/cli.md,
quickstart)
**Tests**: required (FR-009); each driver's planted cases are written before the code they test.

## Phase 1: Setup

- [X] T001 Create tests/ledger_cpp/spec_history/common.cmake: disposable repository helpers (local identity, a minimal
  `.autonomy/ledger.json` writer with features `{id, spec_path, state}`, spec folder writer, commit helper), `_sh_run`
  running the built mg_ledger with `--root <repo>`, ref/index/status snapshot compared after every run, and
  `_sh_finish` printing `<driver>.cmake: all N cases ok`
- [X] T002 Register governance.r8_spec_history_{citation,squash,shallow,missing} in tests/ledger_cpp/CMakeLists.txt
  (cmake -P drivers, `-DMG_LEDGER=$<TARGET_FILE:mg_ledger>`, scratch under the build tree, TIMEOUT 600, label governance)

## Phase 2: Foundational

- [X] T003 Write tools/ledger/spec_history.h/.cpp: `historyGit` (every call `-c protocol.allow=never`), citation file
  read/write (`mg.r8.spec_citations/1`; "citations sorted by ledger order of ids; records sorted by file (byte order)";
  "LF line ends, two-space indentation, trailing newline"; validation: "40-hex commit, path starting `specs/`, non-empty
  records with 64-hex sha256", else exit 2), and the `spec-history` dispatch with the global `--root`, `--rev`, `--citations`,
  `--feature`, `--out` in tools/ledger/main.cpp; add spec_history.cpp to tools/ledger/CMakeLists.txt

## Phase 3: User Story 1 - cite and read (P1, AC01)

- [X] T004 [US1] Write tests/ledger_cpp/spec_history/citation.cmake: feature folder with spec, plan, tasks and
  amendments/001.md committed over two commits, then the folder deleted in a third; map names the last commit where it
  exists and all four records with digests equal to `file(SHA256)` of the written bytes; show returns byte-identical
  content; verify OK; planted wrong commit (unreachable), wrong path (SPEC_MISSING), changed digest (SPEC_DIGEST) and a
  show with a changed digest (exit 1, empty stdout) each name the feature id; malformed citation file exit 2
- [X] T005 [US1] Implement map (R1: newest touching commit where `ls-tree` is non-empty, first 50), show and verify
  (R2 order: SPEC_UNAVAILABLE, SPEC_UNREACHABLE, SPEC_MISSING, SPEC_DIGEST) in tools/ledger/spec_history.cpp

## Phase 4: User Story 2 - squash negative control (P1, AC02)

- [X] T006 [US2] Write tests/ledger_cpp/spec_history/squash.cmake: spec only on a feature branch; citation mapped on
  the branch; `merge --squash` into main and branch ref deleted; verify at main reports `SPEC_UNREACHABLE <id>` while
  `git cat-file -e` still finds the object; the ordinary-merge variant passes after the branch ref is deleted; the log
  records `git merge-base --is-ancestor` exit codes

## Phase 5: User Story 3 - shallow clone (P2, AC03)

- [X] T007 [US3] Write tests/ledger_cpp/spec_history/shallow.cmake: citation mapped in a full repository; `git clone
  --depth 1 file://...` (test setup only); in the clone the ordinary queries `mg_ledger summary` and `current`
  succeeds; verify reports `SPEC_UNAVAILABLE <id> <commit>` and exits 1; the clone's refs and object count are
  unchanged (no fetch)

## Phase 6: User Story 4 - missing metadata (P2, AC05)

- [X] T008 [US4] Write tests/ledger_cpp/spec_history/missing.cmake: features with a never-committed spec_path, an
  untracked-only folder, a null spec_path and a cited folder; audit prints `SPEC_NO_HISTORY` and `remedial:` for the
  first two, counts the null one, exits 1; map gives no citation for them; with only good features audit exits 0
- [X] T009 [US4] Implement audit in tools/ledger/spec_history.cpp

## Phase 7: User Story 5 - reader census (P3)

- [X] T010 [US5] Write tools/repo_check/checks/spec_readers.cpp (`spec-readers`, `--self-test` with planted
  UNDECLARED, STALE and BAD class cases): scan scope from Clarifications, non-comment `specs/` lines; classes
  "operational, historical, speckit, fixture"; "reason non-empty; path unique; sorted by path"; `complete` false while
  `complete_after` names an id
- [X] T011 [US5] Write tests/governance/r8/spec_readers.json declaring every current reader (complete: false,
  complete_after MG-1006) and register governance.r8_spec_readers and governance.r8_spec_readers_selftest in
  tests/repo_check/batches/r8-g1.cmake

## Phase 8: Polish

- [X] T012 Reconfigure, build mg_ledger and mg_repo_check through the build token; run
  `^governance\.r8_spec_(history|readers)` and `^(governance|docs)\.` through the test token (`-j 4 --timeout 900`);
  record results here
- [X] T013 Run quickstart steps 1-4 on the slot (map, verify, show, audit) and record the counts here; record the soft
  ordering after MG-1006 in the report (FR-010)
- [X] T014 Checklist count `grep -c "\- \[ \]" specs/1003-mg-1003-reachable-spec-history-read-api/checklists/*.md` is 0

## Dependencies

T001-T003 first. US1 (T004-T005) before US2/US3 (they reuse map and verify); US4 needs T003; US5 is independent of
US1-US4. T012-T014 last.

## Parallel examples

T010-T011 beside T004-T009 (different files); drivers T006, T007, T008 are separate files.

## Implementation strategy

MVP is US1 (exact citations and history reads); US2 and US3 add no code beyond the verify order; US4 adds audit; US5 is
the census.

## Results

- 2026-12-09, slot-1 Ninja Release build through the build token; CTest through the test token (`-j 4 --timeout 900`,
  logs C:\GIT\MidiGenesis-tmp\mg-1000-1004-governance\t4.log, t5.log): governance.r8_spec_history_citation,
  governance.r8_spec_history_squash, governance.r8_spec_history_shallow, governance.r8_spec_history_missing,
  governance.r8_spec_readers and governance.r8_spec_readers_selftest passed.
- Driver defects found by the CTest run and fixed: the shallow driver passed the 5 MB live ledger through a CMake
  list argument (truncated at the first `;`), now copied byte for byte; `summary` in the clone needs the plan files,
  now committed into the disposable repository; the for-each-ref format argument is quoted.
- Quickstart on the slot (copy of the branch mg_ledger, read-only): `map` mapped 995 citations (100 without history);
  `verify` on that file: `spec history: OK (995 citations)`; `show MG-1000 spec.md` wrote 12,212 bytes; `audit`:
  `99 blocked (996 cited, 0 without spec_path)`, all 99 pending features never bound (no folder in any reachable
  commit), each with a remedial line. The live map and verify take about 10 minutes each on this repository.
- spec_readers.json declares the 41 current sources (operational 20, fixture 18, speckit 2, historical 1), complete
  false until MG-1006.
- Soft ordering after MG-1006 (dynamic read trace): recorded here and in the G1 report; the census stays incomplete
  until then.
