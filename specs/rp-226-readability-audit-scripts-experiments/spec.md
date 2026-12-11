# Feature Specification: Readability audit of scripts/experiments (RP-226)

**Feature Directory**: `specs/rp-226-readability-audit-scripts-experiments`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-226 (P3; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f). Acceptance (verbatim): "Findings table per file with line refs, proposed change and an
equivalence test; handed to engineering as input to MG-1170 (B14)". No predecessors. Feeds engineering B14 / MG-1170
(scripts/experiments readability refactor: "Each script a short plain list of steps; logic moved to C++ commands;
byte-identical outputs on dev, synthetic and planted inputs").

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "the repo needs to be easier to read and understand, it shouldnt expect an understanding of regex to
  understand, it should only require english and basic programming skills"

## Context

`scripts/experiments/` holds 53 Python files (18,142 lines at f0f2188cb). Round 7 moved most heavy logic into C++
(`studio` subcommands and the `mg_evidence` tool), and many files are now thin step lists. Some files still carry
regular expressions, long functions or logic a reader cannot follow from the file alone. This feature lists, per file,
where that is, with line numbers, what change would remove it (usually a named C++ command, sometimes a plain-string
rewrite or a deletion), and how engineering would prove the change keeps outputs identical. Research only reads
`scripts/`; it edits nothing there.

**Terms used in this spec**

- **Regex site**: a line that calls Python's regular-expression module.
- **Long function**: a function longer than 50 lines.
- **Branchy function**: a function with 15 or more decision points (if, loop, try, boolean operator, conditional
  expression, comprehension clause).
- **Hidden logic**: behaviour a reader cannot see from the file itself: dynamic imports, imports of sibling modules
  for logic, calls into native code (`ctypes`), child processes, process pools, or generated code regions.
- **Retention rule**: an owner or engineering rule that keeps a file as Python for now (CLAUDE.md Python exceptions and
  `tests/governance/r7/thin_wrappers_retained.txt`).
- **Equivalence test**: the named check engineering runs to show the changed form gives the same outputs as the old
  form on dev, synthetic and planted inputs.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which files are in scope? → A: Every `.py` file tracked under `scripts/experiments/` at the audit commit (53);
  JSON and README files are out of scope.
- Q: How are findings found? → A: A read-only syntax-tree scan of each file (regex sites, function lengths, decision
  points, imports of risk modules), then a reading of each flagged site; thresholds as in the Terms.
- Q: Do retained files get findings? → A: Yes; each gets its findings and the retention rule that holds it, and the
  proposed change says when it can move (the rule's end condition) or, for files the owner keeps in Python, a
  plain-string rewrite inside Python.
- Q: Is a file with no findings listed? → A: Yes, as a row with "none", so the table covers all 53 files.
- Q: Where does the output go? → A: One research file in `docs/lab/research-review-audit/`, handed to engineering
  through the research lead as input to MG-1170.
- Q: How are work packets ordered? → A: First packets that remove code no one runs (zero risk), then plain-string
  rewrites, then moves to existing C++ commands, then moves needing a new command, then files waiting on a retention
  rule's end; inside each, more findings first.
- Q: What equivalence test applies to each kind of change? → A: Removal: no importer or caller in tracked files and the
  governance/docs suite unchanged. Plain-string rewrite: the file's existing CTest plus a planted-string table with the
  same results old and new. Move to C++: old and new outputs byte-identical on dev, synthetic and planted inputs, the
  old side loaded from a git export of the old revision (the pattern of `tests/r6/runner/oracle_runner.py`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Per-file findings table (Priority: P1)

**Why this priority**: it is the acceptance and the input engineering needs to plan MG-1170.

**Independent Test**: The findings file has exactly one row per tracked `.py` file under `scripts/experiments/`, and
every flagged item carries line numbers, a proposed change and an equivalence test.

**Acceptance Scenarios**:

1. **Given** the audit commit, **When** the table is read, **Then** it has 53 file rows and the line counts add up to
   the tracked total.
2. **Given** a regex site, long function, branchy function or hidden-logic item, **Then** its row or detail entry gives
   the line numbers, the proposed change and the equivalence test.
3. **Given** a file held by a retention rule, **Then** the rule and its end condition are named.

### User Story 2 - Hand-off to engineering (Priority: P2)

**Independent Test**: A hand-off note lists, in priority order, the proposed MG-1170 work packets with the files and
equivalence tests of each.

**Acceptance Scenarios**:

1. **Given** the findings, **Then** each proposed change names a replacement (a `studio` or `mg_evidence` command, a
   deletion, or a plain-string rewrite) and an existing or proposed equivalence test.
2. **Given** the hand-off note, **Then** the research lead can send it as one message to engineering.

### Edge Cases

- A file with no importer anywhere (dead code): proposed change is removal, with a "no reader" proof as the test. "No
  importer" means a fixed-string search of tracked files outside `docs/` and `specs/` finds no import of the module name
  and no command line naming the file.
- A regex used only to check an identifier's shape: a plain character check is proposed instead of a C++ move.
- A file pinned byte-identical (E48 pin): the change waits for the pin's end; the finding is still listed.
- A file the owner keeps in Python (stats parity oracle, theory reference, citations): no C++ move is proposed; only
  plain-string rewrites inside it, or none.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The findings MUST cover every tracked `.py` file under `scripts/experiments/` at a named commit, one row
  per file, with its line count.
- **FR-002**: Each row MUST give regex sites, long functions, branchy functions and hidden-logic items with line
  numbers, or "none".
- **FR-003**: Each finding MUST give a proposed change and an equivalence test.
- **FR-004**: Proposed C++ replacements MUST name an existing command where one exists (for example `studio smf`,
  `studio corpus`, `studio stats`, `studio theory`, `studio validity`, `mg_evidence run`, `mg_evidence freeze`) and say
  "new" otherwise.
- **FR-005**: Each file held by a retention rule MUST name the rule and its end condition.
- **FR-006**: The findings MUST be written in plain English; regex patterns are described in words, not reproduced.
- **FR-007**: Research MUST NOT edit `scripts/`, `tools/`, `src/`, `tests/` or any frozen or registered file.
- **FR-008**: A hand-off note MUST group the findings into ordered work packets for MG-1170, ordered as in the
  Clarifications.
- **FR-009**: Each equivalence test MUST be one of the three kinds in the Clarifications (removal, plain-string
  rewrite, move to C++), named with the existing CTest where one exists.

- **FR-010**: The findings file MUST describe the scan method and thresholds in words, with the audit commit, so a
  reader can repeat the scan without the throwaway scan script.

### Key Entities

- **File row**: path, lines, functions, regex sites, long functions, branchy functions, hidden logic, retention rule,
  proposed change, equivalence test.
- **Work packet**: id, files, change, equivalence test, priority.

## Success Criteria *(mandatory)*

- **SC-001**: 53 of 53 tracked files have a row; the rows' line counts sum to the tracked total.
- **SC-002**: 100% of flagged items have line numbers, a proposed change and an equivalence test.
- **SC-003**: 0 regex patterns reproduced in the findings text.
- **SC-004**: 0 edits under `scripts/`, `tools/`, `src/` or `tests/` by this feature.

## Assumptions

- The audit commit is the research/paper head when the scan runs; later changes to `scripts/` need a re-scan.
- Retention rules are read from CLAUDE.md and `tests/governance/r7/thin_wrappers_retained.txt` at that commit.
- No build, binary, token, ctest or money is used.
