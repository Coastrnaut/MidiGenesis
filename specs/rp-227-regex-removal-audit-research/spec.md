# Feature Specification: Regex removal audit: research checkers and docs (RP-227)

**Feature Directory**: `specs/rp-227-regex-removal-audit-research`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-227 (P2; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"). Acceptance (verbatim): "Inventory with file:line and disposition (replaced / engineering-owned → MG-1164,
MG-1166 / frozen, kept); replaced checks give identical results on planted pass and fail fixtures; 0 regex left in
research living docs except quoted frozen text". Predecessors: RP-225; engineering MG-1164 (B13, plain test and check
commands) and MG-1166 (B15, plain-string parsing in checkers that read docs/lab).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "the repo needs to be easier to read and understand, it shouldnt expect an understanding of regex to
  understand, it should only require english and basic programming skills"

## Context

Regular expressions reach a reader in two ways. Python checkers and analysis scripts call the regex module, and a
reader must decode the pattern to know what the check does. Research docs ask a reader to type a pattern, most often a
test-selection pattern after the test runner's select option. This feature lists both kinds with file and line, gives
each a disposition and a route, and replaces what research owns and may edit. Research does not edit `scripts/`,
`tools/`, `src/`, `tests/` or engineering-owned docs; those go to engineering's MG-1164 and MG-1166 (and, for
`scripts/experiments`, MG-1170 through RP-226's findings).

**Terms used in this spec**

- **Regex site**: one call on Python's regex module in a tracked `.py` file under `scripts/experiments/` or `docs/lab/`.
- **Typed pattern**: a command in a tracked `.md` file under `docs/lab` (outside `docs/lab/engineering/`) that passes a
  pattern to a tool that reads patterns (the test runner's select or exclude option, a pattern search tool, the Windows
  text-search tool or its PowerShell cousin).
- **Disposition**: one of: replace (research-owned, may be edited), engineering-owned (route MG-1164 for commands,
  MG-1166 for checkers that read docs/lab, MG-1170 for experiment scripts), port-list (Round 8 ports or retires it),
  frozen kept (the bytes are pinned or the file is a dated record).
- **Named command**: a test preset or label a reader types by name, with no pattern (to be made by MG-1164).
- **Planted fixtures**: small inputs made to pass and to fail a check, run before and after a replacement.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which Python files are in scope? → A: Tracked `.py` under `scripts/experiments/` and `docs/lab/` (the allocation's
  "54 Python files use `re`" is re-counted at the inventory commit); a file that imports the module but never calls it
  is listed once with "import only".
- Q: Which docs are in scope? → A: Tracked `.md` under `docs/lab` outside `docs/lab/engineering/`; the run-rulings
  file is not read (lead brief); CLAUDE.md's research section is covered by RP-236.
- Q: May the inventory show the patterns? → A: No. The owner's rule is that a reader needs no regex; the inventory gives
  file, line, kind and, for sites research will replace, the purpose in words.
- Q: How is a dated record treated? → A: As frozen kept: it records what was done on its day; its commands are history,
  not instructions. A living doc that tells a reader what to type is what must change.
- Q: What replaces a typed test pattern? → A: A named preset or label from MG-1164; until it exists the doc line cannot
  change, so those rows are blocked on MG-1164.
- Q: What does "identical results" mean for a replaced Python check? → A: On planted pass and fail inputs, the old and
  new forms give the same pass/fail verdicts and the same printed output, run with `python -I`.
- Q: Are docs/lab docs that engineering owns (RP-189 owner "engineering", for example `reference/`, `eng-support/`,
  `macos.md`, `process/`) in the "0 regex in research living docs" count? → A: No; they are listed and routed to
  MG-1164, and only research-owned living docs count toward the zero.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One inventory of every regex a reader meets (Priority: P1)

**Why this priority**: it is the acceptance's first item and decides who changes what.

**Independent Test**: The inventory lists every regex site and typed pattern at a named commit with file, line, kind,
owner area, disposition and route.

**Acceptance Scenarios**:

1. **Given** the inventory commit, **When** the regex sites are recounted by the method in the README, **Then** the
   count equals the inventory's site rows.
2. **Given** any row, **Then** it has exactly one disposition and a route.

---

### User Story 2 - Replacement plan with planted fixtures (Priority: P2)

**Why this priority**: replacements must not change any verdict.

**Independent Test**: Every "replace" row has the purpose in words, the plain-string replacement in words and a planted
pass input and fail input described.

**Acceptance Scenarios**:

1. **Given** a "replace" row, **Then** its replacement and its planted inputs are named.
2. **Given** a typed pattern in a research living doc, **Then** the named command that will replace it is named or the
   row is marked blocked on MG-1164.

---

### User Story 3 - Hand-off to engineering (Priority: P3)

**Independent Test**: A hand-off section lists, per engineering route (MG-1164, MG-1166, MG-1170), the rows and counts.

**Acceptance Scenarios**:

1. **Given** the hand-off, **Then** every engineering-owned row appears under exactly one route.

### Edge Cases

- A regex quoted inside a frozen record: kept, counted as frozen kept.
- A doc line that names a pattern only to explain history ("the old check used ..."): counted as a typed pattern only
  if the reader is told to type it.
- A Python file that imports the module under another name: found by the syntax-tree scan of import names.
- The same command repeated hundreds of times in one doc (for example a prompt list): each line is a row; the README
  summarizes by file.
- A site in a port-list file: no research change; Round 8 removes it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The inventory MUST list every regex site in tracked `.py` files under `scripts/experiments/` and `docs/lab/`
  with path, line, call kind, owner area, disposition and route, plus one "import only" row for each file that imports
  the module without calling it.
- **FR-002**: The inventory MUST list every typed pattern in tracked `.md` files under `docs/lab` outside
  `docs/lab/engineering/` with path, line, command kind, owner, RP-189 class, disposition and route.
- **FR-003**: No pattern text MUST be copied into any file this feature writes.
- **FR-004**: Each "replace" row MUST give the purpose and the replacement in words and a planted pass and fail input.
- **FR-005**: Research MUST NOT edit `scripts/`, `tools/`, `src/`, `tests/`, engineering-owned docs, frozen records or
  port-list files; those rows are routed.
- **FR-006**: Replacements MUST wait for their blockers (this run's no-edit rule; RP-225's edit blockers; MG-1164 for
  typed test patterns) and stay unticked until then.
- **FR-007**: A hand-off section MUST give counts and file lists per engineering route.
- **FR-008**: The scan method MUST be written in words; the scan script is not committed.

### Key Entities

- **Site row**: path, line, call kind, owner area, disposition, route.
- **Typed-pattern row**: path, line, command kind, owner, class, disposition, route.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of regex sites and typed patterns found by the written method are rows with one disposition.
- **SC-002**: 0 pattern texts in this feature's files.
- **SC-003**: After replacements (blocked now): planted pass and fail verdicts identical old and new for 100% of
  replaced checks; 0 typed patterns left in research living docs except quoted frozen text.

## Assumptions

- RP-225's census (`docs/lab/research-review-audit/rp-225/census.tsv`) gives each docs/lab script's eligibility.
- RP-189's inventory gives each doc's owner and class.
- No build, binary, token, ctest or money is used; scans run with `python -I` from the scratch folder.
