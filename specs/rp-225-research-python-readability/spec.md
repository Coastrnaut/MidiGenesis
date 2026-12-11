# Feature Specification: Research Python readability (docs/lab tools) (RP-225)

**Feature Directory**: `specs/rp-225-research-python-readability`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-225 (P2; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"). Acceptance (verbatim): "Each changed script gives byte-identical output on its existing fixtures before and
after; a readability checklist passes per file; 0 frozen/registered tool diffs; 0 diffs to repath.cpp-listed paths; 0
edits to a tool on the C++ port list; still stdlib, run with `python -I`". Predecessor: RP-189 (which tools stay).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "the repo needs to be easier to read and understand, it shouldnt expect an understanding of regex to
  understand, it should only require english and basic programming skills"

## Context

The allocation counted 108 research Python files under `docs/lab` (about 30,900 lines). Excluded from editing are
frozen and registered tools, paths listed by the registration rule of `tools/ledger/repath.cpp`, and tools the Round 8
all-C++ plan ports or retires (owner 2026-12-07): the paper statistics oracle `docs/lab/paper/exp/stats.py` (R8F33),
the plan generator under `docs/lab/round6/tools` (B28, R8F35), the citation and source tools and the X1-X8, cookbook,
params, songs, ep-pilot and p1 scripts (R8F36), and the Ableton control script (moved by the plan). The independent theory
reference (R8F34) named in the allocation lives in `scripts/experiments/theory_reference/`, outside docs/lab, so it is
out of this census. The allocation says
the full exclusion list comes from the plan's per-script census; that census (R8F35) has not been done, so this feature
makes its own census from the plan's text and marks each file.

RP-189 (done as a draft) gives every research Python script the action "retire after X06": no script is a long-term
topic. So readability edits are worth making only to scripts that are still run before X06, and only where an edit
does not break a record that pins the script's bytes by sha256.

**Terms used in this spec**

- **Census**: one row per tracked `.py` file under `docs/lab` at a named commit, with its group and edit eligibility.
- **Port group**: the Round 8 plan feature that ports or retires the file (R8F33, R8F35 with B28, R8F36), or none.
- **Hash pin**: another tracked file holds the first 16 or more hex characters of the script's sha256, so any edit
  makes that record stale.
- **Code reader**: a tracked file under `src/`, `tools/`, `tests/`, `scripts/`, `cmake/` or `.github/` that names the
  script's path.
- **Eligible script**: research-owned, not frozen or registered, not on a port list, not hash-pinned, no code reader.
- **Readability finding**: a regex call, a function over 50 lines, or a function with 15 or more decision points.
- **Readability checklist**: the per-file yes/no list a changed script must pass (defined in this feature).
- **Byte-identical output**: the script's output files and printed output on its existing fixtures are the same bytes
  before and after the change.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which files are in the census? → A: Every tracked `.py` file under `docs/lab` at the census commit, the holdout
  never listed; engineering-owned ones are listed and marked, not edited.
- Q: How is the port list decided before the Round 8 census exists? → A: From the plan text of R8F33, R8F34, R8F35 and
  R8F36 on `round8/refactor`, by folder; a file named by the plan or in a folder the plan names is on the list. When
  the R8F35 census lands, it replaces this list.
- Q: May a hash-pinned script be edited? → A: No. Its record cites its bytes; editing it breaks the record. Such a file
  gets findings only.
- Q: May an eligible script be edited now? → A: Not in this run: research edits to existing files wait until the
  RP-223 and RP-235 agents finish, and edits to scripts used by running studies wait for those studies' quiet points.
  The edit tasks are written and marked blocked with that blocker.
- Q: What fixture proves an edit? → A: The script's own tests or fixture folder where one exists; otherwise a planted
  input made before the edit, run before and after with `python -I`, outputs compared byte for byte.
- Q: Is a script that retires after X06 worth editing? → A: Only if it is run again before X06 (named in a current
  runbook, protocol or check list); otherwise it gets "leave as is, retires".
- Q: Do test scripts (files named test_*.py) and fixture makers count? → A: Yes; they are scripts in the census and
  follow the same rules, and a test script's own pass/fail output is its equivalence check.
- Q: How is "still run before X06" decided when the record is unclear? → A: Conservatively: a script whose folder's
  README or any runbook, protocol or check list names it as a step is treated as in use, and its edit waits for the
  study's end; a script named nowhere but its own record is "leave as is, retires".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Census with edit eligibility (Priority: P1)

A research writer can see, for every research Python file under docs/lab, whether it may be edited and why not.

**Why this priority**: the acceptance's four "0 diffs" rules need an exact list before any edit.

**Independent Test**: The census has one row per tracked `.py` file under docs/lab at a named commit, each with its
group, hash-pin count, code-reader count and eligibility.

**Acceptance Scenarios**:

1. **Given** the census commit, **When** the census is read, **Then** its row count equals the number of tracked
   `.py` files under docs/lab and the line counts sum to the tracked total.
2. **Given** a file on a port list, hash-pinned, frozen, registered or with a code reader, **Then** it is marked not
   eligible with the reason.

---

### User Story 2 - Readability checklist and findings (Priority: P2)

Each eligible script has its readability findings with line numbers and a planned change, and one checklist says when
a script is readable.

**Why this priority**: the acceptance needs a checklist pass per changed file.

**Independent Test**: The checklist file exists; every eligible script has a findings row with line numbers or "none"
and a planned change.

**Acceptance Scenarios**:

1. **Given** an eligible script with a long or branchy function, **Then** its row names the function, its lines and a
   planned split.
2. **Given** an eligible script that uses regex, **Then** its row gives the lines and a plain-string replacement or a
   note why the regex stays (handed to RP-227).

---

### User Story 3 - Equivalence plan for each edit (Priority: P3)

Each planned edit names how byte-identical output will be shown.

**Why this priority**: no edit may change any result.

**Independent Test**: Every planned edit names its fixture or planted input and the comparison.

**Acceptance Scenarios**:

1. **Given** a planned edit, **Then** the fixture, the command (`python -I`) and the byte comparison are named.

### Edge Cases

- A script is added or removed after the census commit: the census is re-run before any edit.
- A script pinned by a record is also hard to read: findings only; the record's author may later supersede it with a
  new readable script under a new record.
- A script is used by a paid or quiet-window run: edit only after that run's line ends.
- A script fails to parse: listed with "parse failed" and not edited.
- The Round 8 census later moves a file onto or off the port list: this census is updated and the edit plan follows.
- A script's output holds a timestamp, a random draw or a machine path: the before and after runs use the same fixed
  seed, clock or path input the script already accepts; if it accepts none, the edit is not made (findings only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The census MUST list every tracked `.py` file under `docs/lab` at a named commit with lines, functions,
  RP-189 class and action, port group, hash-pin count and pinning files, code-reader count and paths, regex call lines,
  long functions and branchy functions.
- **FR-002**: Each row MUST have an eligibility value: eligible, or one reason (engineering-owned, port list, frozen or
  registered, hash-pinned, code reader, parse failed).
- **FR-003**: The feature MUST NOT edit any file that is frozen, registered, named by the repath.cpp rule, on a port
  list, hash-pinned or engineering-owned.
- **FR-004**: The readability checklist MUST hold yes/no checks for plain names, a header comment saying what the
  script does and how to run it, functions of at most 50 lines, fewer than 15 decision points per function, no clever
  one-liners, no regex unless explained, standard library only and `python -I` runs.
- **FR-005**: Each eligible script MUST have a findings row with line numbers and a planned change, or "none".
- **FR-006**: Each planned edit MUST name its equivalence check (fixture or planted input, `python -I`, byte comparison).
- **FR-007**: Edits MUST wait for their named blocker; until then the edit tasks stay unticked and blocked.
- **FR-008**: The census method MUST be written in words so anyone can repeat it; the scan script is not committed.
- **FR-009**: The feature writes new files only, in its spec folder and `docs/lab/research-review-audit/rp-225/`.

### Key Entities

- **Census row**: see FR-001, plus eligibility and reason.
- **Finding**: file, kind (regex, long function, branchy function), lines, planned change, equivalence check.

## Success Criteria *(mandatory)*

- **SC-001**: Census rows = tracked `.py` files under docs/lab at the census commit; line totals match.
- **SC-002**: 100% of rows have an eligibility value and, when not eligible, a reason.
- **SC-003**: 0 diffs to frozen, registered, repath-listed, port-list, hash-pinned or engineering-owned files.
- **SC-004**: After edits (blocked now): 100% of changed scripts pass the checklist and give byte-identical output.

## Assumptions

- The Round 8 plan text on `round8/refactor` is read only; its later census replaces this feature's port list.
- Counting uses a throwaway read-only script in the session scratch folder, run with `python -I`; no build, binary,
  token, ctest or money is used.
- A 16-character sha256 prefix found in another tracked file counts as a hash pin (a lower bound: records citing full
  hashes are found by their prefix too).
