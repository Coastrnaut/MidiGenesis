# Feature Specification: RC1 internal first draft and review, manuscript and technical report (RP-188)

**Feature Directory**: `specs/rp-188-rc1-internal-first-draft`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger entry RP-188 (`docs/lab/paper/ledger.json`), bound 2026-12-10 from
`alloc-research.md` table A (owner 18:05 EST "Draft and bind tonight"; steer.md 844e3741f). Description from
`docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md` (RP-188 block): finish the internal first draft of
`docs/lab/paper/manuscript.md` and `docs/lab/paper/technical-report.md` (steer §5 item 5) with no RC1 outcome text
before T6. Folds RP-C (R19-10, 25, 26, 27).

## Context

The two paper files have been through three review passes on 2026-12-10, all committed on research/paper:

| Pass | Review record (commit) | Fix record (commit) |
|---|---|---|
| Technical report line review | `b115-tr-line-review.md` (7d54fe917) | `b117-tr-fixes-log.md` (2b53c3a4d) |
| Manuscript line review | `b118-ms-line-review.md` (bd7e7220c) | `b123-ms-fixes-log.md` (6a83a9586) |
| Manuscript / report consistency | `b133-ms-tr-consistency.md` (455967288; 2 major, 5 medium, 8 low) | `b137-consistency-fixes-log.md` (4cd677201), `b138-open-items-log.md` (75b5553dc, L5/L7/L8) |
| Technical report peer-style review | `b139-tr-review.md` (682ffa208; 0 blocker, 5 major, 12 minor) | `b142-tr-fixes-log.md` (ca2cbeb8c, 17 applied) |

All review and fix records live in `docs/lab/research-review-audit/agents-1210b/` (called `A/` below). What is missing
is one place that maps every b139 finding and every b133 item to its disposition and its commit, and an independent
re-check by someone who did not write the fixes. RP-C's four paper-patch items (R19-10, 25, 26, 27; `A/b29-13r3-
research-response.md:70, 88, 103-105`) are folded into this feature and also need a recorded disposition.

"Outcome sentence" means a sentence that states, implies or ranks an RC1, supplement or P-lane run result (a grade,
rate, count of passes or failures, direction or size of an effect) from run outputs. "RC1 slot" means a marked place in
either file that the T6 closeout fills: every bold bracketed marker (manuscript Slots A-L, `[post-run: ...]`, `[RC1
placeholder ...]` and `[T6: ...]` markers; technical report Section 7 slots
7, 7.1, 7.2). T6 is research's final review step after the RC1 runs (manuscript Section 6.1).

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: What does the "non-writer re-check" cover, given the two files are about 4,000 lines? → A: (a) every changed place
  in the b142, b137 and b138 fix logs (each b139 finding and each b133 item), checked at its current line against its
  cited source; (b) a whole-file scan of both files for outcome sentences and for RC1 slots that hold anything other
  than a placeholder. A full re-audit of every claim in both files is out of scope (b115 and b118 did that pass); the
  "0 unsupported and 0 contradicted claims" criterion applies to the claims in scope (a). The re-checker is an agent that
  wrote none of the b123, b137, b138 or b142 edits.
- Q: Where do the disposition register and the re-check record go? → A: Two new working notes in `A/`:
  `A/rp188-disposition-register.md` and `A/rp188-recheck.md` (named by feature id, not the next bNN number, because parallel agents also take bNN numbers tonight). No new
  top-level docs/lab file, so the research doc count does not grow outside the working-note folder.
- Q: How are the RP-C items dispositioned when their evidence waits on T6? → A: Each gets one register row with status
  `blocked (T6)` or `carried`, the source line that says why, and the follow-up owner (RP-192 for closeout-dependent
  rows); none is closed by assertion.
- Q: If the re-check finds a defect, is it fixed in this feature? → A: Yes, a doc-only fix to the manuscript (CRLF kept)
  or technical report (LF kept) is applied and logged in the re-check record; the lead commits. A defect that needs an
  RC1 outcome becomes a slot placeholder note, not text.
- Q: Who commits? → A: The research lead. This feature writes files only; "with commit" in the acceptance means the
  disposition names the commit that holds the change (existing commits for b137/b138/b142; the lead's commit for this
  feature's own edits, recorded as "this feature's commit" until it exists).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The lead sees every review finding closed with its commit (Priority: P1)

The research lead opens one register and sees, for each of the 17 b139 findings and the 15 b133 items, what was done,
where (file:line now), and in which commit.

**Why this priority**: The ledger acceptance asks for every b139 and b133 item dispositioned with a commit; without
the register no one can check it.

**Independent Test**: Count register rows for b139 (17) and b133 (15); each has a status and a commit id that exists on
research/paper.

**Acceptance Scenarios**:

1. **Given** the b139 review and the b142 fix log, **When** the register is read, **Then** it has 17 b139 rows, each
   with a status from the register status list (FR-001), the current file:line, and commit ca2cbeb8c (or later).
2. **Given** the b133 review and the b137/b138 logs, **When** the register is read, **Then** it has 15 b133 rows, each
   with a status and commit 4cd677201 or 75b5553dc.
3. **Given** the RP-C items R19-10, 25, 26, 27, **When** the register is read, **Then** each has a row with its status
   and the source line that justifies it.

---

### User Story 2 - An independent reader confirms the fixes hold (Priority: P1)

A reviewer who wrote none of the fixes checks each changed place against its cited source and records any unsupported
or contradicted claim with file:line citations.

**Why this priority**: The acceptance requires a committed non-writer re-check with 0 unsupported and 0 contradicted
claims.

**Independent Test**: The re-check record lists each checked place with verdict (supported / unsupported /
contradicted) and citations; the totals line shows 0 unsupported and 0 contradicted after fixes.

**Acceptance Scenarios**:

1. **Given** the 32 dispositioned places, **When** the re-checker verifies each against its source, **Then** each has a
   verdict and at least one file:line (or commit:path:line) citation.
2. **Given** a place is found unsupported or contradicted, **When** it is fixed in this feature, **Then** the record
   shows the old and new text and the re-check verdict after the fix.

---

### User Story 3 - No outcome leaks before T6 (Priority: P1)

The lead can show that neither file states an RC1 outcome and that every RC1 slot is still a placeholder.

**Why this priority**: Outcome-blind drafting is a hard rule until T6.

**Independent Test**: The re-check record lists every slot (location and text) and the outcome scan result: 0 outcome
sentences, every slot a placeholder.

**Acceptance Scenarios**:

1. **Given** both files, **When** every slot marker is listed, **Then** each slot's content is a placeholder (bracketed
   `[T6: ...]`, "SLOT x", or an empty-slot statement) and none holds a run value.
2. **Given** both files, **When** every sentence mentioning RC1, a supplement block R-1..R-6, a P lane or an E-numbered
   entry is screened, **Then** none states a run result.

### Edge Cases

- A b139 fix was later edited again by another pass (b137/b138 touched the same line): the register cites the latest
  commit and both logs.
- A cited source line has moved since the review: the re-checker re-locates it and cites the current line.
- A fix applied "with a change" (F5, F9, F11, F16): the register states the change and why, quoting b142.
- A process fact (P1 cap, deviation count, lane status) is dated "as of 2026-12-10 evening": not an outcome; checked
  against its non-outcome source (`paper/deviations.md` items, CLAUDE.md amendments).
- A sentence is ambiguous between a process fact and an outcome: counted as an outcome and replaced by a placeholder.
- Parallel agents edit other files (design v6.6, other RP folders): not touched; if the manuscript or report changes
  under this feature, the re-check notes the commit it read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Register status values are: applied, applied with a change, closed by a later pass, blocked (T6),
  carried, not applied. The register MUST have one row per b139 finding (F1-F17) with: severity, status, current file:line,
  commit, and for "applied with a change" the reason from b142.
- **FR-002**: The register MUST have one row per b133 item (J1-J7, L1-L8) with status and commit (4cd677201 for b137,
  75b5553dc for L5/L7/L8).
- **FR-003**: The register MUST have one row per RP-C item (R19-10, 25, 26, 27) with status, source line and follow-up.
- **FR-004**: The register MUST state the b115, b118 and b123 totals (from their own count lines) as prior passes, so
  the full review chain is visible, without re-dispositioning them.
- **FR-005**: The re-check MUST be done by an agent that wrote none of the b123, b137, b138, b142 edits, and the record
  MUST say so.
- **FR-006**: The re-check MUST give each in-scope place a verdict (supported, unsupported, contradicted) with at least
  one file:line or commit:path:line citation.
- **FR-007**: The re-check MUST list every RC1 slot in both files with its current text and state whether it is a
  placeholder.
- **FR-008**: The re-check MUST screen both files for outcome sentences and report the count (target 0) with the screen
  method written in plain words.
- **FR-009**: Any defect found MUST be fixed (doc-only, manuscript CRLF and report LF line endings kept) or recorded as
  open with a reason; no fix may add an RC1 outcome.
- **FR-010**: No run output, cells file, MidiGenesis-out folder, rulings outcome section or holdout path may be read;
  no frozen or registered file may be edited.
- **FR-011**: Engineering needs found during the re-check MUST go to a handoff note in this spec folder, not to code.

### Key Entities

- **Finding**: one review item (b139 F-number, b133 J/L-number, RP-C R19-number) with severity and source review.
- **Disposition**: status, current location, commit, reason.
- **Re-check verdict**: place, claim, source citation, verdict.
- **Slot**: a marked place filled at T6, with location and current text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 17 of 17 b139 findings and 15 of 15 b133 items have a disposition with a commit id that resolves on
  research/paper.
- **SC-002**: 4 of 4 RP-C items have a disposition row with a source line.
- **SC-003**: The re-check record shows 0 unsupported and 0 contradicted claims in scope, each verdict with a citation.
- **SC-004**: 0 outcome sentences in either file.
- **SC-005**: Every RC1 slot listed (count stated) and 100% of them are placeholders.
- **SC-006**: Manuscript line endings stay CRLF and the report's LF (CR count before and after recorded) if either is
  edited.

## Assumptions

- The commits named in the Context table are on research/paper (checked at 28f76ee28).
- b115/b117 and b118/b123 already closed their own findings (b117: 21 applied, 2 partial, 1 held; b123: 27 applied, 2 partial); RP-188 does not reopen them.
- The steer §5 item 5 "internal first draft" is satisfied by the review chain plus this register and re-check; the
  final RC1 text is RP-192/T6 work.
- The research lead commits this feature's files; no branch is created.
