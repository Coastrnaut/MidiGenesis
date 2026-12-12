# Feature Specification: File and function size report (no quota)

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1167-mg-1167-file-and-function-size-report-no-quota`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1167 (engineering allocation draft alloc-eng.md, from the Round 8 plan R8F09; priority P2; batch S4).
Scope as drafted: a report of file and function lengths for src/, tools/, tests/ C++ and cmake/, listing the longest
files and functions as refactor candidates. No line quota (the master plan's R8F09 and
`docs/lab/engineering/rounds/round8/planning/F09-capability-layout.md` "no line quota" stand); the report informs splits
under MG-1029/1030. Acceptance as drafted: `governance.size_report` always passes; it writes a report with counts, the
20 longest files and functions, and the change since the last report; a planted 81-line function appears in the list.
Predecessors: MG-1006 (LOC classification, docs-read trace, regex census, dependency graph), MG-1029 (product target
split and moves). Context (F09 planning, today): hotspot translation units such as `src/theory/fixtures_v1.cpp` 3,795
lines, `tools/repo_check/checks/round6_migration.cpp` 2,361 and `src/workspace_qt/sqlite_store.cpp` 2,234; tools 132 +
153 + 46 files in repo_check, evidence and ledger; tests 1,318 C++ files.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where is the report written and what is "the last report"? → A: The check writes the report into the build folder;
  a committed copy lives at `docs/lab/engineering/reports/size-report.md` and is refreshed only by an explicit write
  command; "the last report" is that committed copy. A stale committed copy never fails the check (no quota, no
  staleness gate).
- Q: Which line count is used for ranking? → A: Physical lines rank the lists; each row also shows code lines (not blank
  and not comment-only) so readers can see comment-heavy files.
- Q: How are functions found without a compiler? → A: A plain scanner that skips comments and string literals and
  matches braces after a function header; its known limits (macro-generated functions, unusual formatting) are listed
  in the report; fixture accuracy is exact on the planted cases.
- Q: How are areas split for the totals? → A: Four areas: product (src/, include/), tooling (tools/), tests (tests/) and
  build (cmake/ and every CMakeLists.txt), following MG-1006's classification where it differs only by excluded paths.

## User Scenarios & Testing *(mandatory)*

The users are the lead and the agents planning splits under MG-1029/1030, who want to see where the long files and
functions are and whether they are shrinking, without any quota forcing edits.

### User Story 1 - See the longest files and functions (Priority: P1)

A contributor runs the size report and reads the totals per area and the 20 longest files and 20 longest functions,
each with its path, name and length.

**Why this priority**: it is the input for the refactor splits; without it splits are chosen by impression.

**Independent Test**: run the report on a fixture tree with known file and function lengths; the lists and counts match
the hand-computed values.

**Acceptance Scenarios**:

1. **Given** the repository, **When** `governance.size_report` runs, **Then** it writes the report and passes.
2. **Given** a fixture tree containing a planted 81-line function, **Then** the function appears in the longest-function
   list with length 81.
3. **Given** a fixture tree with known per-area totals, **Then** the reported totals equal them.

---

### User Story 2 - See the change since the last report (Priority: P2)

The report compares itself with the previous committed report and shows, for each area and for the listed items, the
change in lines, items that entered or left the lists (a moved file shows as one leaving and one entering).

**Why this priority**: shows whether the refactor is working without setting a target.

**Independent Test**: produce two reports from two fixture trees; the change section lists exactly the planted
differences.

**Acceptance Scenarios**:

1. **Given** a previous report and a tree where one function shrank by 20 lines, **Then** the change section shows -20
   for it.
2. **Given** no previous report, **Then** the change section says "first report" and the check still passes.

---

### User Story 3 - No quota, ever (Priority: P1)

The report never fails a build or gate on size and never says a file is "too long"; it only lists.

**Why this priority**: the master plan rejects line quotas; a quota would push mechanical splits.

**Independent Test**: a tree with a 10,000-line function still passes.

**Acceptance Scenarios**:

1. **Given** any tree, **Then** `governance.size_report` exits with pass unless the report itself cannot be written.
2. **Given** the report text, **Then** it uses "longest" and "candidate" wording only, with no limit or threshold.

### Edge Cases

- Generated files, third-party code and fixture data files are excluded by a listed path rule and counted separately.
- Functions defined inside macros or lambdas: counted at the enclosing named function unless they have their own name.
- Pinned files (registration paths, files named in frozen lists) are listed like any other file; the report never suggests
  editing them and marks them "pinned".
- A file that cannot be read: listed under "skipped" with the reason; the check still passes.
- Ties in length: ordered by path, then by name.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST cover tracked (git-listed) C++ files in src/, include/, tools/ and tests/ and tracked
  CMake files in cmake/ and every CMakeLists.txt; build outputs are never read. Unreadable files are listed under
  "skipped" with the reason and the check still passes.
- **FR-002**: It MUST give per-area totals (files, lines, functions) and the 20 longest files and the 20 longest
  functions with path, name and length.
- **FR-003**: It MUST compare with the previous committed report and list per-area changes, items entering or leaving
  the lists, and length changes of listed items. Items are matched by path (files) and by path plus name (functions);
  a renamed or moved file shows as one item leaving and one entering. A missing or unreadable previous report gives
  "first report" (with a note when it was unreadable).
- **FR-004**: `governance.size_report` (run as `mg_repo_check size-report`) MUST pass whenever the report is written,
  whatever the sizes; it MUST fail only if the report cannot be produced: exit 0 when written, 2 when it cannot be
  written or an option is bad, never 1. It finishes in under 30 seconds and uses plain string steps (no regular
  expressions).
- **FR-005**: The report MUST contain no quota, limit or threshold wording: none of the words "quota", "limit",
  "threshold", "too long", "exceeds" or "maximum" appears in its output; it uses "longest" and "candidate".
- **FR-006**: Excluded paths (generated, third-party, fixture data) MUST be listed with the rule that excludes them.
- **FR-007**: Pinned files MUST be marked "pinned" in the lists. Pinned means named in the 23 registration paths
  (`mg_ledger registration-paths`), or in any tracked `*frozen.json` (only C++ and CMake files are listed, so schema SQL files never appear).
- **FR-008**: The check MUST have planted fixtures, each with an expected report file the test compares byte for byte:
  an 81-line function, a known-total tree, a shrunk function with a previous report for the change section, and a
  10,000-line function (passes).
- **FR-009**: Output MUST be deterministic for the same tree (same bytes on two runs): the report holds no date or
  time; its commit line comes from a `--commit SHA` option (default `unknown`); ties are ordered by path, then name.

- **FR-010**: The check MUST write the report into the build folder; the committed copy
  `docs/lab/engineering/reports/size-report.md` MUST be refreshed only by the explicit write command
  `mg_repo_check size-report --write` and is "the last report"; a stale committed copy MUST NOT fail the check.
- **FR-011**: Lists MUST be ranked by physical lines and show code lines (not blank, not comment-only) beside them.
- **FR-012**: Functions MUST be found by a plain scanner that skips comments and string literals; its known limits
  (macro-generated functions, unusual formatting, lambdas and macro bodies counted in the enclosing function) MUST be
  listed in the report. In CMake files a function is a `function(...)`/`endfunction()` or `macro(...)`/`endmacro()`
  block.
- **FR-013**: Totals MUST be split into four areas: product (src/, include/), tooling (tools/), tests (tests/), build
  (cmake/ and CMakeLists.txt files).

### Key Entities

- **Size report**: commit (from the option), per-area totals, longest files, longest functions, excluded paths, change section.
- **Listed item**: path, function name (for functions), length, pinned flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted 81-line function appears with length 81 (fixture).
- **SC-002**: Per-area totals equal the hand-computed fixture totals exactly.
- **SC-003**: Two runs on the same tree give byte-identical reports.
- **SC-004**: The check passes on a tree with a 10,000-line function (no quota).

## Assumptions

- MG-1006's LOC classification supplies the area split (product, tooling, tests, build) and the exclusion rules;
  MG-1029/1030 read the report when choosing splits and are not changed by it.
- The report is produced on demand and by the check; MG-1029/1030 read it when choosing splits.
- "Function length" is counted from the line of the function's name to its closing brace, inclusive.
