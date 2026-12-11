# Feature Specification: Living-doc terminology - backlog and feature, not round (RP-195)

**Feature Directory**: `specs/rp-195-living-doc-terminology-backlog`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-195 (docs/lab/paper/ledger.json, bound 2026-12-10 from alloc-research.md, owner 18:05 EST
"Draft and bind tonight"). Prior wording plan: `docs/lab/research-review-audit/agents-1210b/b103/part-3-rounds-to-backlog.md`
(sections A and B). Inventory and allow-list: RP-233 (`docs/lab/research-review-audit/rp-233/`, full table at
`out/rp-233/inventory.tsv`, walk commit 23c675bff). File classes: RP-189 (`docs/lab/research-review-audit/rp-189/inventory.tsv`).
RP-195 is the first wave of RP-235.

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:14**: "its needs to remove all mentions of rounds and things from tests and source code and documentation. we
  dont work in rounds anymore, its just current engineering work and the feature backlog, that is a big part of the
  refactor and simplification"
- **O-18:15**: "All live files; frozen kept (Rec.)"
- **O-18:11**: "the repo needs to be easier to read and understand, it shouldnt expect an understanding of regex to
  understand, it should only require english and basic programming skills"

## Context

The project no longer plans in rounds: work is "current engineering work" and "the feature backlog". Research living
documents still use "Round N" to describe planned or pending work. This feature rewords those planning uses in the
research living documents that may be edited, and records every remaining round word in them with the reason it stays.
It renames no file or folder (that is RP-234) and leaves every frozen, dated, registered or hash-pinned record as it is.

**Terms used in this spec**

- **Round word**: a word from the RP-233 term list (`round`, `rounds`, `round0`..`round20`, `r5`..`r8`), whole word, any case.
- **Live row**: a row of the RP-233 inventory with class `live` and kind `text`.
- **Editable file** (the scope of this wave): a file that meets every condition below.
  1. RP-189 owner `research`, class `living`, empty protected reason, code readers `0`, not a `.py` file.
  2. Not under `docs/lab/owner/`, `docs/lab/engineering/`, or any folder or file entry of the RP-233 allow-list.
  3. Not one of the 25 paths in `rp-189/registration-paths.txt`; not `rulings-2026-12-10.md`.
  4. Not listed in `docs/lab/research-review-audit/rp-223/wave-1.txt` (another agent's merge list) when it is read just
     before the file is edited.
  5. At least one live row in the RP-233 inventory.
- **Planning use**: a round word that tells the reader where pending or future work will go ("Round 8 replaces both
  scripts", "Later round", "Waits on: Round 8").
- **Kept use**: a round word that stays, with one of these reasons:
  `record-name` (past-tense name of a frozen or dated record or study, for example "the Round 6 registration", "Round 8
  plan" as a document title), `dated-fact` (a statement of what happened on a stated date), `quote` (owner or record words
  in quotation marks, or a heading required by a hash-pinned protocol), `other-meaning` (iteration counts, literature
  review rounds, the frozen "round-level" statistic, rounding of numbers, lab song series), `path` (part of a file path),
  `fixed-record` (a file fixed before the runs of record or dated as a snapshot, such as a dated handoff or a pre-run
  limitations list), `id` (an identifier such as R6-230, OD-R8-1, R1-R7 rules).
- **Wave record**: `docs/lab/research-review-audit/rp-235/wave-1-record.md`.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: May an edit add or remove lines? → A: no. Several editable files are cited by line number elsewhere
  ("mismatches:10-15", "r8plan:line"), so every edit changes words within a line and keeps the line count.
- Q: What replaces a planning use? → A: "feature backlog", "current engineering work" or the feature id when one exists
  (for example MG-1102); never an invented id.
- Q: Do names of frozen studies ("the Round 6 registration", "Round 6 runs of record") change? → A: no; RP-195's
  acceptance allows past-tense names of frozen records, and the glossary line in `paper/technical-report.md` line 31
  explains rounds once.
- Q: Are pre-run or dated documents that RP-189 calls living edited? → A: no when the file states it was fixed before the
  runs of record or is dated as a snapshot (`fixed-record`); changing them would alter what was fixed.
- Q: What about b103 section B files that fail the scope test (manuscript.md has code readers, opportunities.md is
  engineering-owned, rc1-disclosure-register.md is in an allow-listed folder, CLAUDE.md is excluded)? → A: not edited;
  listed in the wave record as out of scope with the reason.
- Q: What if `rp-223/wave-1.txt` does not exist? → A: it lists nothing yet; it is re-read before every file and any file
  it names is skipped.
- Q: How is a file recognised as `fixed-record`? → A: its title or first five lines give a date together with "handoff",
  "proposal", "draft ... 2026-12-0N", "Written before" or "Fixed before" any run of record; the wave record names the line
  that shows it.
- Q: Which feature id is used when the text names none? → A: an id is used only when the same file or the findings
  backlog already ties that work to it; otherwise the generic words "feature backlog" are used.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Living docs speak of the backlog (Priority: P1)

A reader of the research living documents sees pending work described as feature backlog or current engineering work,
not as a future round.

**Independent Test**: for each editable file, every remaining round word is listed in the wave record with a kept reason;
none has reason "planning use".

**Acceptance Scenarios**:

1. **Given** an editable file with a planning use, **When** the wave is applied, **Then** the planning use is replaced by
   "feature backlog", "current engineering work" or a feature id, and the line count of the file is unchanged.
2. **Given** a line with a date, id, hash or path, **When** it is edited, **Then** every date, id, hash and path string
   on the line is unchanged.
3. **Given** a frozen, registered, hash-pinned, parked or dated record, **When** the wave ends, **Then** it has no diff.

### User Story 2 - Every change and every kept word is recorded (Priority: P1)

The research lead and engineering's B27 check need to know what changed and why the rest stays.

**Independent Test**: the wave record lists each changed file with lines changed and the file's line count before and
after; and a per-file count of kept live rows by reason.

**Acceptance Scenarios**:

1. **Given** the wave record, **When** it is compared with `git diff --numstat`, **Then** each changed file and its
   changed-line count match.
2. **Given** an editable file with no change, **When** the record is read, **Then** its live rows are given with kept
   reasons.
3. **Given** a b103 section B file outside the scope, **When** the record is read, **Then** the reason it was not edited
   is stated.

### User Story 3 - Findings-backlog placements are kept (Priority: P2)

The findings backlog keeps every FB id, status and placement target.

**Independent Test**: the FB ids and the "First raised in" values of `paper/findings-backlog.md` are the same before and
after.

**Acceptance Scenarios**:

1. **Given** findings-backlog.md, **When** the wave ends, **Then** the list of FB ids and the count of "First raised in"
   lines are unchanged.

### Edge Cases

- A line mixes a planning use and a record name: only the planning words change.
- A round word sits inside a markdown table cell: the number of cells on the row stays the same.
- A file appears in `rp-223/wave-1.txt` after the wave starts: it is skipped and the record says so.
- A file changed on the branch since the walk commit: the round words are re-read from today's text before editing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The wave MUST edit only editable files (Terms) and MUST read `rp-223/wave-1.txt` immediately before each file.
- **FR-002**: Every planning use in an editable file MUST be replaced by "feature backlog", "current engineering work" or a
  stated feature id.
- **FR-003**: Edits MUST keep each file's line count and MUST keep every date, id, hash, path string and quotation
  unchanged.
- **FR-004**: Kept uses MUST stay and MUST be classified in the wave record by the reasons in Terms.
- **FR-005**: The wave MUST NOT rename, move or delete any file and MUST NOT touch any file outside the editable set except
  the wave record and this feature's spec folder.
- **FR-006**: The wave record MUST list every changed file with lines changed and line counts before and after, every
  unchanged editable file with its kept reasons, and every b103 section B file outside scope with its reason.
- **FR-007**: findings-backlog.md MUST keep every FB id, status line and placement target.
- **FR-008**: All new text MUST be plain English and MUST NOT need pattern-syntax knowledge to read or rerun.

### Key Entities

- **Editable file**: path, live-row count, changed lines, line count before and after.
- **Kept use**: path, line, word, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 planning uses remain in the editable files (checked line by line against the wave record).
- **SC-002**: 0 diffs in files outside the editable set, the wave record and this spec folder (`git status --short`).
- **SC-003**: For every changed file, line count before equals line count after.
- **SC-004**: findings-backlog.md: FB id list and "First raised in" count identical before and after.
- **SC-005**: The wave record accounts for 100% of the editable files.

## Assumptions

- The RP-233 inventory at walk commit 23c675bff is current for the editable files (checked: no editable file changed
  between 23c675bff and the wave's start).
- The glossary line in `paper/technical-report.md` (line 31) is the one allowed glossary line.
- Engineering-owned files under docs/lab, research Python and files with code readers are later waves of RP-235 or
  engineering's own change (B27, B29).
- The research lead commits; this feature does not commit.
