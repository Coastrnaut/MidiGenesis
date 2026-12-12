# Feature Specification: Checks for the literature and screening registers

**Feature Branch**: `specs/checkers-3444-2769` (spec only; ledger id MG-3446)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3446: checks for the literature and screening registers per RP-388; acceptance AC-1,
AC-2 from .autonomy/ledger.json; extends the MG-3444 check."

## Background

Research keeps its literature in 20 claim records (`docs/lab/paper/evidence/literature/C01.json` to `C20.json`). Beside
each lies a screening file (`screening-C01.csv` and so on, 1,208 rows together). A research script builds registers from
them, among them `docs/lab/paper/screening.csv` and `docs/lab/paper/claim-evidence-matrix.csv` (501 rows). The rules file RP-388 (on `research/paper`) says how to write the
records from 2026-12-12 on. Many older rows break these conventions, and research has said they stay as they are until a
dated clean-up. The check must therefore catch new breaks without failing on the old ones.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible lead decisions; nobody was asked).

- Q: RP-388 says old rows only give warnings; how is an old row recognised? → A: By its name in a table of known broken
  rows, about 560 lines that the check itself can print. A number per rule and claim was tried first; it let one repair
  hide a new break. A date in each row does not exist.
- Q: How does `supersedes` name the earlier row? RP-388 section 5 says by work key, stage and earlier decision, but no row
  uses the field yet. → A: As these three words in that order with one space between them, such as
  `doi:10.1/b title exclude`. The screening files have no `supersedes` column today; the rule works from the first row
  that has one.
- Q: Are the built registers or their sources checked? → A: The sources, because built files are never edited by hand and
  the script does not pass on a `supersedes` column today. The matrix is read only to compare `directness`.
- Q: Does this feature change the research script? → A: No. It is research-owned, and no new Python is added.
- Q: Are the red-team screening files checked? → A: No. They have other columns and are not part of `screening.csv`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new broken register row is caught (Priority: P1) [AC-1, AC-2]

A person adds or edits a literature or screening row. A missing field or a broken convention fails a named check that
names the row.

**Why this priority**: it is the purpose of the feature.

**Independent Test**: planted cases in CTest `governance.research_records_selftest`.

**Acceptance Scenarios**:

1. **Given** a planted claim record whose link has no `locator`, **When** the check runs, **Then** it fails and names
   the claim record, the reason, the work key and the field.
2. **Given** planted rows that each break one convention of FR-003 to FR-010, **When** the check runs, **Then** each
   fails with the name of its rule and the row.
3. **Given** a planted screening row without `decision`, **When** the check runs, **Then** it fails and names the file
   and row number.

---

### User Story 2 - Old breaks are known and can only shrink (Priority: P1) [AC-2]

The current registers pass, because every old broken row is recorded by name. A broken row that is not recorded fails,
and so does a record whose row was repaired, so the table gets shorter in the same commit as the repair.

**Why this priority**: without it the check would fail on the day it lands.

**Independent Test**: CTest `governance.research_registers` on the repository, and planted cases.

**Acceptance Scenarios**:

1. **Given** the registers on main, **When** the check runs, **Then** it passes and prints, per rule, the number of
   known old breaks.
2. **Given** a planted claim with two known breaks of one rule and a third one added, **When** the check runs, **Then** it
   fails and names the third row and what is wrong with it.
3. **Given** a planted claim with two known breaks of which one was repaired, **When** the check runs, **Then** it fails
   and names the line to remove from the table.
4. **Given** the same claim with one repaired and one new break, **When** the check runs, **Then** it fails and names
   both.

### Edge Cases

- A register file is missing or cannot be read: an error, not a pass.
- A claim record without contrary entries or red-team answers: fine.
- Letter case of work keys differs between a claim record and a built register: treated as the same key.
- A known break is recorded for a claim that no longer exists: fails like a repaired row.
- A claim record without any reason that has links (such as `{}`), a CSV file with only its header, a CSV file without
  one of the needed columns, or a folder that cannot be listed: an error, not a pass.
- The same work listed twice with the same break: two lines with the same name in the table.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST read the claim records, the screening files `screening-C01.csv` to `screening-C20.csv` beside
  them and `claim-evidence-matrix.csv` and MUST change
  none of them.
- **FR-002** (`missing-field`): Every link of a reason MUST have `work_key`, `title`, `authors`, `year`, `venue`, `url`,
  `access`, `locator`, `finding`, `entailment`, `limitations` and `directness`; every contrary entry MUST have
  `work_key`, `title`, `locator` and `finding`; every screening row MUST have all its columns except `year`, with a
  `stage` of `title`, `abstract`, `title_abstract`, `full_text` or `not_screened` and a `decision` of `include`,
  `exclude`, `contrary` or `defer`.
- **FR-003** (`key-form`): A work key MUST NOT contain a space, a DOI key MUST be lower case, an arXiv key MUST NOT end in
  a version, and an arXiv DOI (`doi:10.48550/arxiv…`) MUST be written as an `arxiv:` key.
- **FR-004** (`two-keys`): Two entries with the same title MUST have the same work key.
- **FR-005** (`contrary-twice`): A work MUST be listed at most once as contrary in one reason or one claim list.
- **FR-006** (`review-status`): A `review_status`, when present, MUST be `reviewed`, `accepted-as-contrary`,
  `awaiting-re-review` or `unreviewed`.
- **FR-007** (`answer-code`): A red-team answer (every entry of a red-team response list of a reason or of the claim) MUST have exactly
  one of the codes `a`, `b`, `c`, `d`, in `answer_type` or, when the answer has no such field, in the older field
  `answer`.
- **FR-008** (`screening-reversal`): When a screening row gives the same work and claim reason another decision
  than the row before it in the same file, it MUST have a `supersedes` text. Such a text, in any row, MUST name an
  earlier row of the same file with the same work, the same claim reason and another decision, as
  `<work key> <stage> <decision>` (letter case does not matter; the last two words are stage and decision, so the work
  key may contain spaces). Every row that breaks this counts.
- **FR-009** (`directness`): `directness` MUST be `direct` or `indirect`, and the matrix MUST show the same value as the
  claim record for every link found in both. A link that the matrix does not have yet is not a break.
- **FR-010** (`internal-evidence`): A work key MUST NOT start with `midigenesis:` or `paper x`; the project's own
  experiments belong in `internal_evidence`.
- **FR-011**: Known old breaks MUST be recorded in one tracked file, one line per broken row with rule, claim and the
  row's name; the check MUST fail for a broken row that is not recorded and for a recorded row that is not broken any
  more.
- **FR-012**: A row that is not recorded MUST NOT break a rule. `missing-field` MUST never have a recorded row.
- **FR-013**: Breaks of `two-keys` MUST be named once per title for all claims together, all others per claim. A link or
  contrary entry MUST be named by its place and work key, without its position in the list, so that a new entry does not
  rename the others. A failure MUST name the rule, the claim, the row and the reason.
- **FR-014**: An input with nothing to check MUST be an error: every claim record needs a reason with links, every CSV
  file all needed columns in its header and at least one row.

### Key Entities

- **Claim record**: a claim with reasons; each reason has links, contrary entries and red-team answers.
- **Screening row**: work, stage, decision, reason and the file it came from.
- **Known break**: rule, claim, name of the row.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The registers on main pass without a change to any research file.
- **SC-002**: 100% of the planted bad rows, at least one per rule, fail with the right rule and row.
- **SC-003**: One more broken row of any rule in any claim fails, also where old breaks are known and also when another
  one was repaired in the same change. A second fault of the same rule in a row that is already recorded is not new.
- **SC-004**: 100% of the planted empty or cut files (an empty record, a record without links, a header alone, a missing
  column) stop the check with an error.

## Assumptions

- MG-3444 is implemented first; this is another part of its command.
- The research script that builds the registers is not changed. Its own report items (RP-388 section 8, items 7 to 10:
  links that stopped counting, uncounted links, unapplied verdicts, links without review) compare two builds or need the
  script's counting rule and stay with research.
- The rules about work keys read the links and contrary entries of the claim records. Work keys in the screening files
  are not checked for their form; 82 old rows there have another form today.
- Parked material inside the claim records (removed, dropped, displaced or moved entries, leads) is not checked; it does
  not count in the registers.
