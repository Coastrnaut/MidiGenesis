# Feature Specification: RP-196 50 red-team lines with v6 text and a non-writer PASS (CR-17)

**Feature Branch**: research/paper (no new branch; research ledger feature RP-196)

**Created**: 2026-12-10 (EST)

**Status**: Draft

**Input**: User description (b147): "Close CR-17: each of the 50 red-team lines on the study design needs v6.x text and a
PASS from a reviewer who wrote none of v6-v6.5. Lines: 48 scored rows (32 from b101 and 16 inherited from b82/b89)
plus 2 notes, listed in b103/part-1-b1-b2-rows.md §3; later reviews b110, b114 and b140 (13 majors) are included.
Dispositions already exist in b105/part-1-v6*-dispositions.md. In scope: a table of 50 lines with v6.5 section cite,
the disposition and a PASS column filled only by a non-writer with a citation. Out of scope: changing design text
(that goes back to RP-190). Success criteria: 50/50 lines have a section cite and a PASS with citation by a named
non-writer; 0 open blocker or major; counts committed with the table. Predecessors: RP-190 (v6.5 text final)."
Steer: steer.md 844e3741f §8 ("all 50 stay open until the v6 text and a non-writer PASS with citations, including the 16
inherited b82/b89 rows"); §1 (ST and RT give non-writer PASS).

Common constraints (b147): outcome-blind (no RC1 or lane result, cells file, MidiGenesis-out folder or the outcome
sections of rulings-2026-12-10.md read); holdout pruned and never opened; research never implements product changes;
no money; frozen and registration-listed paths read only; no AI attribution.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended default, recorded as a reversible research decision.

- Q: May the table's author, who wrote none of v6-v6.6, record PASS verdicts? → A: No. The author is not a named
  §25 reviewer (ST per owner L2 and CU per L3 are not yet named; RT is unnamed), so the PASS columns stay empty. The
  author may add one mechanical "text check" column (the row's tag is present in the cited sections: yes/no), labelled
  "not a PASS".
- Q: Which design text do the section cites use? → A: The latest committed design, v6.6 at 0f22c0c34 (section headings
  equal v6.5 at f8ed5578f); cites are re-checked when RP-190 is final.
- Q: Are the b110 and b114 finding ids (RT-*, N*, ST-*) tracked as rows here? → A: No. RP-196 tracks the 50 lines and
  the 13 b140 majors; b110/b114 ids are named in the counts as other §25 ids outside this table, with their own
  dispositions in the v6.1/v6.2 disposition files.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One closure table for the 50 lines (Priority: P1)

A reviewer (RT, ST, PM, EL, CU, Q9R) opens one table that lists all 50 lines (48 scored + 2 notes) with: source
review and severity, the b102/b103 disposition, the design section(s) that carry the fix (cited in the latest
committed design text), the change, the §25 review group, the closure evidence the row needs beyond the text, the
state of that evidence, and empty PASS columns (reviewer, verdict, evidence path) for the reviewer to fill.

**Why this priority**: CR-17 and B1/B2 cannot close without a per-line PASS; the reviewer needs one place to work from.

**Independent Test**: Count rows = 50 (32 b101 + 10 b82 + 6 b89 + 2 notes); each row has at least one section cite or
a named non-design location (n1, n2); disposition counts = 43 ACCEPT, 3 ACCEPT WITH AMENDMENT, 2 COUNTER, 2 unscored.

**Acceptance Scenarios**:

1. **Given** b103 §3.1-3.2 and the design's §24/§25, **When** the table is built, **Then** every one of the 50 ids
   appears exactly once with a section cite and a review group.
2. **Given** a line whose fix lives outside the design (n1, n2 in b98 parts 2 and 4), **When** the table is read,
   **Then** it names that file and section and the current text state.

---

### User Story 2 - The 13 b140 majors tracked beside the 50 (Priority: P1)

The same table file carries an annex with b140 F1-F13 (majors on v6.4): v6.5 disposition, sections, any v6.6 change,
§25 group and an empty PASS column, so "0 open blocker or major" can be counted over both sets.

**Why this priority**: the acceptance counts open blockers and majors; b140's 13 majors are the newest.

**Independent Test**: annex rows = 13 (F1-F13), each with disposition and sections from part-1-v6.5-dispositions.md.

**Acceptance Scenarios**:

1. **Given** part-1-v6.5-dispositions.md and part-1-v6.6-changes.md, **When** the annex is read, **Then** each of F1-F13
   has its disposition (fixed/default/owner), sections, and v6.6 change (if any).

---

### User Story 3 - Honest counts and PASS state (Priority: P2)

The file ends with counts: lines by source and severity, by disposition, by review group; PASS recorded n/50 and
n/13; open blockers and majors; and the blockers to each PASS (missing reviewer name, missing receipts, RP-190 not
final).

**Why this priority**: the research lead and PM need a true count, not a claim of closure.

**Independent Test**: the counts recompute from the table rows (reviewer check).

**Acceptance Scenarios**:

1. **Given** no non-writer reviewer has recorded a PASS, **When** the counts are read, **Then** PASS = 0/50 and 0/13 and
   open blocker/major = 33 (3 blockers + 17 majors in the 50, + 13 b140 majors), each listed.

### Edge Cases

- The design moves on (v6.6 committed at 0f22c0c34 while RP-190 is in progress): the table cites the latest committed
  text, names its commit, and states that cites are re-checked when RP-190 is final.
- A line's fix is in a file that has not been edited yet (n1: b98 P2 output header still says "T"): the evidence state
  says "text not yet applied", never "done".
- The author of this table writes PASS verdicts: not allowed; only a named non-writer reviewer fills the PASS columns.
- A PASS condition needs an engineering receipt that does not exist: the row names the receipt (b105 part-1-v6-changes
  items A-D) and stays open.
- A row maps to more than one §25 group: the table uses the group in which §25 lists the id (each id in exactly one).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The table MUST list exactly the 50 lines of b103 §3.1 (B1, B2, M1-M13, m1-m17; b82 X1, M1, M3, M4, M8,
  m2, m3, m4, m6, m7; b89 C-06, C-07, C-08, C-11, C-13, C-14; notes n1, n2), each once.
- **FR-002**: Each line MUST carry source file, severity, disposition (b103 §3.1), design sections (union of the v6 §24
  row and the latest committed design's tags), the change summary, the §25 group and its reviewer roles.
- **FR-003**: Each line MUST carry the closure evidence named in b103 §3.2 and the current state of that evidence with
  the owing item (b105 part-1-v6-changes A-D, or "text only").
- **FR-004**: Each line MUST have PASS columns (reviewer name, verdict, evidence path) that only a named reviewer who
  wrote none of v6-v6.6 fills; the table's author leaves them empty and may fill only a "text check" column marked
  "not a PASS".
- **FR-005**: An annex MUST list b140 F1-F13 with disposition, sections, v6.6 change and §25 group, with the same empty
  PASS columns.
- **FR-006**: The file MUST state counts: by source, severity, disposition, group; PASS n/50 and n/13; open
  blocker/major; and what blocks the PASSes.
- **FR-007**: The file MUST name the design commit it cites and say that cites are re-checked at RP-190's final text.
- **FR-008**: No design text, disposition file or frozen file is edited; anything needing a design change goes to
  RP-190 as a handoff note in the spec folder.
- **FR-009**: The work MUST be outcome-blind and say so.
- **FR-010**: The recounts of quickstart.md (rows, dispositions, groups, empty PASS cells) MUST be logged in the
  feature's `status.md` evidence log.

### Key Entities

- **Line**: id, source, severity, disposition, sections, change, group, reviewer roles, closure evidence, evidence
  state, PASS reviewer, PASS verdict, PASS evidence path.
- **b140 major**: id, disposition, sections, v6.6 change, group, PASS columns.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 50 of 50 lines listed, each with at least one section (or named file) cite.
- **SC-002**: Disposition counts match b103 §3.1: 43 / 3 / 2 plus 2 unscored.
- **SC-003**: 13 of 13 b140 majors listed with disposition and sections.
- **SC-004**: PASS columns filled only by named non-writers; at writing 0 PASS entries by the author.
- **SC-005**: Counts in the file recompute from the rows with 0 differences.
- **SC-006** (acceptance of the ledger row, reached later): 50/50 and 13/13 PASS with citations and 0 open
  blocker/major; this needs reviewers and receipts that do not exist yet.

## Assumptions

- "v6.x section cite" uses the latest committed design (v6.6, 0f22c0c34), whose section headings equal v6.5's
  (f8ed5578f).
- Reviewer roles are those of design §25; the reviewer names (ST per owner L2, CU per L3, RT) are not yet named.
- The table lives at `docs/lab/research-review-audit/rp196-redteam-50-lines.md`.
- Severity sources: b101 headings (B = blocker, M = major, m = minor); b82 headings (X1 blocker, M1/M3/M4/M8 majors,
  m rows minors); b89 C-rows are unrated conflicts; n1, n2 unscored.
