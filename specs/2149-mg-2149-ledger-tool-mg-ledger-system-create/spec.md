# Feature Specification: The research ledger check reads evidence pointers and refuses free-text statuses

**Feature Branch**: `feat/g-tooling-checks` (ledger id MG-2149)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2149 acceptance from .autonomy/ledger.json: "AC-1: add checker research ledger: checker parses statuses and
evidence pointers. Test backlog.cap_0517.ac01_add_checker_research_ledger [fail: Checker accepting free-text statuses]".
Started under owner decision 323.

## Background

MG-3444 added the read-only check `mg_repo_check research-records --part ledger`, which reads the research ledger
`docs/lab/paper/ledger.json` (771 items) and fails on missing fields, wrong ids, unknown status words and broken
parents. It checks only that `evidence` is a list of texts: it never reads what the texts point at. Phase 2 D3
(2026-12-15) also removed its CTest registrations, so no test runs its planted cases any more.

Today the 526 evidence texts are of three kinds: a plain path (`docs/lab/paper/scope.md`, a folder ending in `/`), a path
followed by prose (`evidence/literature/ + validation-report.md (2026-12-03 ...)`), and prose with no path at all
(`checklists 16/16 + 23/23, tasks 15/15`). None is absolute, uses a backslash or climbs out with `..`.

## Clarifications

### Session 2026-12-21

Autonomous defaults (reversible lead decisions under owner decision 323; nobody was asked).

- Q: A second checker inside mg_ledger, or the existing one? → A: The existing `research-records` check. The ledger
  name says "ledger tool"; a second reader of the same file would split one rule into two places. mg_ledger stays the
  engineering ledger's tool.
- Q: Does an evidence text without any pointer fail? → A: No. 29 of 526 texts are prose only today (research.md) and research owns them
  (the same choice MG-3444 made for done items without evidence). They are counted in a note. Only a pointer that is
  written wrongly fails.
- Q: Does the test read the research ledger? → A: No. The CTest test runs only the planted cases (small ledgers in
  temporary folders). The research file is research-owned and may change at any time; the command still checks it when
  a person runs it.
- Q: Which status texts count as free text? → A: Anything that is not exactly one of the four words: other letter case,
  surrounding spaces, a word with a remark (`done (partial)`, `done; see notes`), or a sentence.
- Q: Is a web address (`https://doi.org/...`) a pointer, and is it "absolute"? → A: It is counted as a path pointer and is
  not a failure: "absolute" means a single drive letter and a colon (`C:`) or a leading `/`, which a web address never
  has (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A free-text status is refused (Priority: P1) [AC-1]

A researcher writes a status such as `done (partial)` or `Done`. The check fails and names the item and the status.

**Independent Test**: CTest `backlog.cap_0517.ac01_add_checker_research_ledger` (the planted cases).

**Acceptance Scenarios**:

1. **Given** a planted ledger with status `done (partial)`, **When** the check runs, **Then** it fails with
   `RP-NNN: unknown status "done (partial)"`.
2. **Given** planted ledgers with `Done`, ` done`, `done; see notes` and `finished the work`, **When** the check runs,
   **Then** each fails with the same kind of line.
3. **Given** a ledger whose statuses are all one of `pending`, `in_progress`, `done`, `superseded`, **When** the check
   runs, **Then** the statuses pass.

### User Story 2 - Evidence pointers are read and counted (Priority: P1) [AC-1]

**Independent Test**: planted ledgers with every pointer kind and with malformed pointers.

**Acceptance Scenarios**:

1. **Given** evidence texts with a file path, a folder path, `path:12`, `path:12-30`, `path#section`, a commit id of 7
   to 40 hex digits and a branch name such as `research/paper`, **When** the check runs, **Then** it passes and prints
   `research ledger evidence: <n> entries, <p> with a pointer (<f> paths, <c> commits), <t> text only`.
2. **Given** an evidence text that is prose only, **When** the check runs, **Then** it passes and the text is counted
   as text only.
3. **Given** an evidence pointer that is absolute (`C:/x/y.md`, `/home/x.md`), uses a backslash (`docs\lab\x.md`), has a
   `..` segment (`../out/x.md`) or names line 0 (`x.md:0`), **When** the check runs, **Then** it fails with
   `RP-NNN: evidence pointer "<pointer>" is <reason>` (reasons: `absolute`, `written with a backslash`, `outside the
   repository`, `line 0`).

### Edge Cases

- An evidence text with several pointers (`validation-report.md, final-audit.md`): each is read; the text counts once
  as "with a pointer".
- Brace and wildcard forms (`review-{a,b}.json`, `exp/posthoc_*.py`) are paths.
- Branch names (`research/paper`, `origin/main`) and web addresses hold a `/` and are counted as paths.
- Numbers with a slash (`16/16`, `4/11/5/0`) and capital-only forms (`A/B/C/D`) are not paths.
- Trailing punctuation (`,`, `;`, `:`, `)`) is not part of a pointer.
- Several mistakes in one run are all listed (MG-3444 behaviour unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST stay read-only and offline; it MUST change no file.
- **FR-002**: A status MUST equal one of `pending`, `in_progress`, `done`, `superseded` exactly; any other text, including
  other letter case, spaces or remarks, MUST fail with `<item>: unknown status "<text>"`.
- **FR-003**: Every evidence text MUST be split into words; a word, with trailing `,;:)` and leading `(` removed, is a
  pointer when it is a path (it holds a `/` or ends in a file extension of 1 to 5 letters or digits, holds at least one
  lower-case letter, optionally followed by `:<line>`, `:<line>-<line>` or `#<anchor>`) or a commit id (7 to 40
  lower-case hex digits with at least one letter and one digit).
- **FR-004**: A pointer MUST fail when it starts with `/` or with one letter and a colon (`absolute`; a web address is not), holds a backslash
  (`written with a backslash`), has a `..` segment (`outside the repository`) or names line 0 (`line 0`).
- **FR-005**: When it passes, the check MUST print one evidence line directly before its OK line:
  `research ledger evidence: <n> entries, <p> with a pointer (<f> paths, <c> commits), <t> text only`.
- **FR-006**: CTest `backlog.cap_0517.ac01_add_checker_research_ledger` MUST run the planted cases of the command
  (`--self-test`) and pass only when every planted case gives its expected output; it MUST NOT read
  `docs/lab/paper/ledger.json`.
- **FR-007**: The planted cases MUST include the four free-text statuses of US1, every pointer kind of US2 and the four
  malformed pointers.

### Key Entities

- **Evidence pointer**: a path (with optional line, line range or anchor) or a commit id found in an evidence text.

## Success Criteria *(mandatory)*

- **SC-001**: 5 of 5 planted free-text statuses fail; 4 of 4 malformed pointers fail with their own reason.
- **SC-002**: A planted ledger with all pointer kinds passes with exact counts.
- **SC-003**: The research ledger as it is passes when the command is run by hand (no failure from the new rules).
- **SC-004**: The test takes under 30 seconds.

## Assumptions

- The four status words are research's schema (RP-723), unchanged.
- The research file is never edited by this feature.
