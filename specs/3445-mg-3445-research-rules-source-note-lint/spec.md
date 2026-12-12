# Feature Specification: Lint for source notes in research rules files

**Feature Branch**: `specs/checkers-3444-2769` (spec only; ledger id MG-3445)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3445: lint for source notes in research rules files; acceptance AC-1, AC-2 from
.autonomy/ledger.json; extends the MG-3444 check."

## Background

Research writes rules for engineering as files `docs/lab/paper/rules/RP-NNN-<topic>.md`. Each rule says which research
item it comes from. A wrong or badly written item number breaks that trail. On 2026-12-12 nine such files exist, on
`research/paper` only. Seven give the sources of each rule in a line that starts with `From:`, for example
`From: RP-331 (16 rows), R-IDEA-4131`; the ledger criterion names the form `source: RP-NNN`.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible lead decisions; nobody was asked).

- Q: The criterion names `source: RP-NNN`, but the files use `From:` lines. Which is checked? → A: Both. Asking research
  to rewrite about 100 lines would change rules that engineering already cites.
- Q: Must every rules file have a source note? → A: No. Two of the nine describe conventions; the file name already names
  the research item.
- Q: Does the test fail while main has no rules files? → A: No, it passes and says `0 rules files`. The planted cases
  prove the check itself, and the first merge of rules files is checked without a further change.
- Q: Where does a research id end? → A: At the first character that is not a digit; a letter directly after the digits
  makes it malformed (`RP-33l`), a dot, colon or comma does not (`RP-372:i41684`, `RP-240.tsv`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A broken source note is caught (Priority: P1) [AC-1, AC-2]

A person adds or edits a rules file. A source note that is badly written or names an unknown research item fails a
named check with the file and line.

**Why this priority**: it is the whole feature.

**Independent Test**: CTest `governance.research_rules_sources` on the repository and the planted cases in
`governance.research_records_selftest`.

**Acceptance Scenarios**:

1. **Given** the rules files on main, **When** the check runs, **Then** it passes and prints the number of files and
   source notes read.
2. **Given** a planted rules file with the line `source RP-331` (no colon), **When** the check runs, **Then** it fails
   with the file, the line and `malformed source note`.
3. **Given** a planted rules file with `source: RP-99999` or `From: RP-99999`, **When** the check runs, **Then** it
   fails with the file, the line and `RP-99999 is not in the research ledger`.
4. **Given** a planted rules file with `From: RP-12`, **When** the check runs, **Then** it fails with `malformed
   research id "RP-12"`.
5. **Given** planted rules files with `source: RP331`, `source rp-331`, `source: 331` and `From: RP331`, **When** the
   check runs, **Then** each fails as a malformed note or id.
6. **Given** a planted file `RP-99999-topic.md`, **When** the check runs, **Then** it fails because the file name names
   no existing item.

### Edge Cases

- There is no rules folder or it holds no file: passes and says `0 rules files`, so nobody reads it as checked. A
  folder named by the option that does not exist is an error instead.
- A note that goes on in the next line: only the line with `From:` or `source:` is read (no file does this today).
- A file without any source note (RP-388 and RP-723 describe conventions, not rules): allowed.
- Text between backquotes or in a code block, such as the placeholder `source: RP-NNN`: ignored.
- A `From:` line that names only rows or other kinds of ids (`From: rows 26, 32`): allowed; nothing to look up.
- A `From:` line with nothing after the colon: fails.
- A bare number in a `From:` line may be a row number (`From: rows 26, 32`), so it is never reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST read every `.md` file directly in the rules folder and MUST change none.
- **FR-002**: Each file name MUST start with a research id that exists in the research ledger, followed by `-`.
- **FR-003**: A line that starts with the word `source` and a research id, with or without a colon, MUST have exactly
  the form `source: RP-NNN`; letter case of the word, list marks and spaces before it do not matter. A misspelled id
  (`RP331`, `rp-331`) counts as an id here, and so does a number (`331`) after the colon or as the only other text of
  the line. Every other line with the word `source` is prose.
- **FR-004**: A line that starts with `From:` MUST have text after the colon.
- **FR-005**: Every research id in a source note (`source:` or `From:` line) MUST be `RP-` followed by at least three
  digits, with no letter directly after them, and MUST exist in the research ledger. An id written without the hyphen
  or with small letters MUST be reported as malformed.
- **FR-006**: Text in backquotes and in code blocks MUST be ignored.
- **FR-007**: Every failure MUST name the file, the line and the reason; all failures of one run are listed.
- **FR-008**: The result line MUST give the number of files and source notes read, also when it is 0.
- **FR-009**: The ledger path MUST come from the same single place as in MG-3444, and the rules folder MUST be
  replaceable by an option.

### Key Entities

- **Rules file**: named after its research item; holds numbered rules.
- **Source note**: a `source:` or `From:` line that names research items.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The rules files on main, and the nine files on `research/paper` of 2026-12-12, pass with 0 failures.
- **SC-002**: 100% of the planted bad files fail with the right line and reason.

## Assumptions

- MG-3444 is implemented first: it provides the command, the ledger path and the list of research ids.
- The same note form in the engineering ledger is checked by MG-2150, not here.
- Other ids in `From:` lines (`R-IDEA-…`, `CX…`, row numbers) are not looked up; their lists are not on main.
