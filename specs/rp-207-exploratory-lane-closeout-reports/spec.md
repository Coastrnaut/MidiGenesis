# Feature Specification: Exploratory lane closeout reports (RP-207)

**Feature Directory**: `specs/rp-207-exploratory-lane-closeout-reports`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-207 (P1; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f §3 "Never pool" rule: "P-line cost and process fields may be used only as a labelled scale reference
from a pre-fixed field list, never to tune a design"). Description block:
`docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md` (RP-207). Templates:
`docs/lab/research-review-audit/agents-1210b/b134-closeout-templates.md` (f9c846471). Protocols:
`docs/lab/research-review-audit/t1b-protocol.md`, `rr-replication-protocol.md`, `surplus-options/p1..p4`.

## Context

Several paid lanes ran beside the RC1 runs as exploratory work: the frozen ring (RR-1..RR-5, T1b L1-L6, P3 as RR-6+),
lane O, P5 (five-dollar cost pilot) and P2 (O extension). Each needs a closeout report built only from process facts
(times, counts, rc classes, spend billed and booked, pauses, refusals), labelled "exploratory, not evidence", never
pooled with another lane or study. b134 holds outcome-blind templates for each lane, with `{...}` placeholders and the
allowed and forbidden sentences.

P1 (MIDI production lane) is not a closeout of this feature. Its cost and process fields may be cited elsewhere only as
a labelled scale reference, and only from a field list fixed before first use (steer §3).

This feature writes the report shells and the P1 field list now, outcome blind, and fills each lane's shell only after
that lane has ended and the lead has sent its process facts.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Where do the reports live? → A: One file, `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, one
  section per lane (frozen ring lines RR-1..RR-5, T1b L1-L6, P3; O; P5; P2), beside the RP-204..206 lane records.
- Q: Where does the P1 field list live and when is it "fixed"? → A: Its own file,
  `docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md`; it is fixed when the research lead commits it,
  and that commit sha is recorded in every later citation. Any P1 number cited before that commit is invalid.
- Q: What counts as a process fact from the lead? → A: A value the lead sends (or names in a lead-owned log or result
  file by path and line) for a template field; research does not read lane logs' result fields, cells files or run
  folders itself. A field the lead cannot give is written "unknown (lead: reason)".
- Q: Does T1b L2 need its own report apart from the frozen ring? → A: Yes, as b134 §6: its three segments are reported
  as one line, and its pair results stay in the T1b analysis, not in the closeout.
- Q: How many field tables does the frozen ring section hold? → A: One b134 §1a field table per line or segment
  (RR-1 as one line with its a/b split as a process fact; T1b segments pooled as one line per b134 §1b; P3 as RR-6+);
  the placeholder count is per table, and SC-001 compares the template table's count (48) per instance.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Report shells and P1 field list, outcome blind (Priority: P1)

**Why this priority**: the shells and field list must exist and be fixed before any lane result is seen.

**Independent Test**: The shells file has one section per lane with every b134 field and placeholder, the label, the
allowed and forbidden sentences and a placeholder count; the P1 field list names each allowed field and the excluded
ones.

**Acceptance Scenarios**:

1. **Given** b134 at its sha, **When** the shells are written, **Then** each lane section carries every b134 field of
   that lane and the section's placeholder count equals b134's.
2. **Given** the P1 field list, **Then** it lists only cost and process fields, each with its source type, and lists
   the excluded kinds (any musical metric, pooled rate, causal reading).
3. **Given** both files, **Then** no value from any run appears in them.

### User Story 2 - Fill each lane's report after the lane ends (Priority: P1)

**Independent Test**: For an ended lane, the section has 0 unfilled placeholders, the label, billed and booked spend
side by side, and each value cites the lead's fact (message time or log path and line).

**Acceptance Scenarios**:

1. **Given** the lead's ENDED reference and process facts for a lane, **When** research fills its section, **Then**
   every placeholder is replaced by a value or "unknown (lead: reason)".
2. **Given** a sentence not in the lane's allowed list, **Then** it is not written.
3. **Given** a lane that has not ended, **Then** its section stays a shell with status "open".

### Edge Cases

- A lane is cut before its plan ends: units not reached are "not run (funds)" or "not run (budget)" with the reason.
- A refusal before any token is reported with its attempt-2 rerun as the same cell; after answered calls, never resent.
- A 429 is operational: counted, never a key switch or resend.
- A share-versus-ring gap: written "unreconciled, under review", never zero.
- The lead's facts disagree with a template field's definition: research writes the fact and a note, and asks the lead.
- O and P2 allow exactly one labelled pooled sensitivity row (O + P2) under b134 §2/§5; it is the only pooled figure
  allowed and is labelled as such; every other pooled number is forbidden.
- RR-1's verdict sentence and T1b's frozen verdict sentences are allowed only as b134 §1b states.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Shells MUST be in `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`, one section per lane
  group: frozen ring (RR-1..RR-5, T1b L1-L6 incl. b134 §6 for L2, P3), O, P5, P2.
- **FR-002**: Each section MUST carry the label "exploratory, not evidence", the b134 field table, the allowed and
  forbidden sentences, its status (open / filled) and its placeholder count.
- **FR-003**: Spend MUST be shown as billed USD (from wire logs, per the lead) with booked USD beside it and labelled.
- **FR-004**: No number pooled across lanes, segments or studies MUST appear, except the one labelled O + P2 sensitivity
  row b134 allows.
- **FR-005**: The P1 field list MUST be in `docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md`, listing
  allowed cost and process fields, each with a definition and source type, the label to carry, and the excluded kinds.
- **FR-006**: A P1 number MAY be cited only with the field list's commit sha and the label "P1 scale reference,
  exploratory, not evidence, optimised build"; never to tune a design.
- **FR-007**: A lane section is filled only after the lead's ENDED reference for it and only from the lead's process
  facts; each filled value cites its fact.
- **FR-008**: Outcome blind: no run folder, MidiGenesis-out content, cells file, lane-log result field or
  rulings-2026-12-10.md is read by research; holdout pruned and never opened; no musical metric is read or reported.
- **FR-010**: Each filled section MUST end with a wording check line: every sentence is in b134's allowed list for
  that lane or is a plain field value, and none uses b134's common or lane forbidden wording (date EST, by whom).
- **FR-011**: Lead asks (ENDED references, process facts, corrections) MUST go to
  `specs/rp-207-exploratory-lane-closeout-reports/handoff.md`.
- **FR-009**: No commit (research lead commits), no money, no provider call, no build or token; no edit to lead-owned,
  frozen or registered files.

### Key Entities

- **Lane section**: lane, protocol sha, label, field table, allowed/forbidden sentences, status, placeholder count.
- **Process fact**: field, value, lead citation (message time EST or log path:line).
- **P1 field**: name, definition, source type, allowed use.

## Success Criteria *(mandatory)*

- **SC-001**: Each open shell's placeholder count equals b134's for that lane section (difference 0); for the frozen
  ring, per instance of the §1a table and its sentences.
- **SC-002**: After a lane ends and is filled: 0 unfilled placeholders in its section.
- **SC-003**: 100% of sections carry the label; 100% of spend rows show billed and booked.
- **SC-004**: 0 pooled numbers other than the one labelled O + P2 row.
- **SC-006**: 100% of filled sections carry the FR-010 wording check line.
- **SC-005**: The P1 field list's commit sha is recorded before its first use (0 citations before it).

## Assumptions

- Lanes end on their own schedule; the lead sends ENDED references and process facts (RP-205/206 channels).
- b134's lane set and fields are final for this feature; a lead correction is applied as a note, not a template edit.
- Times EST.
