# Tasks: LOC classification, docs-read trace, regex census and dependency graph (MG-1006)

**Input**: `specs/1006-mg-1006-loc-classification-docs-read-trace/` (plan, spec, research, data-model, contracts)
**Tests**: requested (constitution V, FR-015): planted self-test cases precede the run logic in each story.

## Phase 1: Setup

- [X] T001 Create tests/governance/r8/loc-classes.tsv with the seed rows of research R2 (`pattern<TAB>class<TAB>note`;
  class one of `source|test|generated|vendor|docs|spec|config|script`), covering every current top-level path
- [X] T002 Create tests/governance/r8/regex-purposes.tsv with the header `file<TAB>digest<TAB>purpose<TAB>reviewer`
  (header only: purposes are reviewer data under Q-R8-2, so the feature agent adds no row and every pattern
  starts `unclassified`; the self-test plants its own table)

## Phase 2: User Story 1 - Classified line counts (P1) MVP

- [X] T003 [US1] Planted self-test cases in tools/repo_check/checks/loc_census.cpp: hand-counted C++ file
  (physical 10, non-blank 8, non-comment 5, `//` in a string and a raw string), CMake bracket comment, Python `#`,
  text file, CRLF and no final LF, unterminated block comment, unknown path (exit 1), generated exact path wins over
  folder prefix, per-class physical lines sum to the total (SC-002), class table errors (unknown class, duplicate pattern: exit 2), deterministic output
- [X] T004 [US1] Implement counting state machines, language by name (Clarifications), class table, `loc.tsv` and
  `summary.txt` (invariant "noncomment <= nonblank <= physical") in tools/repo_check/checks/loc_census.cpp

## Phase 3: User Story 2 - Regex census (P1)

- [X] T005 [US2] Planted self-test cases in tools/repo_check/checks/regex_census.cpp: bounded `low`, `(a+)+b`
  `high`, back-reference `high`, single `.*` `medium`, dynamic `unknown`, adjacent literals joined, raw string,
  CMake `MATCHES`, `string(REGEX REPLACE`, `list(FILTER ... REGEX`, commented-out regex ignored, purpose applied by
  digest to repeated occurrences, stale purpose row (exit 1), `regex_*` calls counted per file, no "delete" text,
  timing note `after the paid window`
- [X] T006 [US2] Implement C++ and CMake scanners, risk rules (research R3), purposes and outputs `regex.tsv`,
  `summary.txt` in tools/repo_check/checks/regex_census.cpp

## Phase 4: User Story 3 - Dependency graph (P2)

- [X] T007 [US3] Planted self-test cases in tools/repo_check/checks/dep_graph.cpp: header reached by 2 of 3 units
  (direct and indirect), include dirs in `-I`, `/I`, `-external:I` forms and `arguments` arrays, unresolved quoted
  include, cycle, census resource selects its test, unknown path full-gate, product target full-gate, test program
  target maps to `<host> <target>` census rows, snapshot digest stable
- [X] T008 [US3] Implement compile command reader, include scan and closure, target from output, census mapping,
  `--changed` verdicts, `graph.tsv` and `affected-object` lines in tools/repo_check/checks/dep_graph.cpp
- [X] T009 [US3] Fixture project tests/governance/r8/dep_graph_fixture/ (CMakeLists.txt, shared.h, mid.h, a.cpp,
  b.cpp, c.cpp) and driver tests/governance/r8/dep_graph.cmake (configure Ninja with the build's compiler, build,
  sleep 1 s, touch shared.h, `ninja -n`, compare with `dep-graph --changed`; `SKIPPED: no ninja` / `SKIPPED: no
  compiler`; repository smoke query on the build's compile_commands.json when present)

## Phase 5: User Story 4 - Docs-read trace (P2)

- [X] T010 [US4] Planted self-test cases in tools/repo_check/checks/read_trace.cpp: record trace dynamic-only,
  static match by file name not dynamic-only, reader `not traced`, strace ok and `= -1` attempted, outside path shown
  `<outside>`, holdout path `<excluded>`, malformed record line exit 2, empty trace valid
- [X] T011 [US4] Implement trace readers, path mapping, reader sources and outputs `reads.tsv`, `summary.txt` in
  tools/repo_check/checks/read_trace.cpp
- [X] T012 [US4] Fixture program tests/governance/r8/read_trace_fixture.cpp (path parts from arguments, record line
  to MG_TRACE_READS) and driver tests/governance/r8/read_trace.cmake

## Phase 6: Registration and verification

- [X] T013 Register in tests/repo_check/batches/r8-g2.cmake: `governance.r8_loc_census`, `_selftest`,
  `governance.r8_regex_census`, `_selftest`, `governance.r8_dep_graph_selftest`, `governance.r8_dep_graph_fixture`
  (SKIP_REGULAR_EXPRESSION "SKIPPED:"), `governance.r8_read_trace_selftest`, `governance.r8_read_trace_fixture`, the
  fixture executable target; add the four checks to tests/repo_check/parity/r8-g2.json
- [X] T014 First repository runs: fix class table gaps (every top-level path classed; purpose table stays empty); reconfigure,
  build and run targeted tests through the token wrappers (the new tests, `^(governance|docs)\.`); record results

## Dependencies

T001-T002 first; US1..US4 independent (different files); T013-T014 last. US3 uses the MG-1005 census schema.

## Parallel examples

T003/T005/T007/T010 can be written in parallel (different files).

## Implementation strategy

MVP = US1 (loc-census). Then US2, US3, US4; registration and repository runs last.

## Phase 7: Convergence

- [X] T015 Align the US4 acceptance scenario 2 option name in specs/1006-mg-1006-loc-classification-docs-read-trace/spec.md (`--readers`) with FR-012 and the built command (`--reader <name>=<src>`) per US4/AC2 (contradicts, LOW: wording only, code matches FR-012)
