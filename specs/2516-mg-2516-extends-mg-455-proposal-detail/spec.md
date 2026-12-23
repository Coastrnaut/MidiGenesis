# Feature Specification: Mark unsupported change summary in the proposal detail (MG-2516)

**Feature Branch**: `feat/r7-g136-roles`
**Created**: 2026-12-22
**Status**: Draft
**Extends**: MG-455 Proposal detail (passed). Ledger AC-1: "mark unsupported change summary @ proposal-screen" (test
`backlog.r8_243.ac01`).

## Input terms

- **Proposal detail**: the MG-455 view of one stored candidate: role, source, stated summary, changed notes, changed
  region, measures and linked provider rows.
- **Stated summary**: the summary and bar-linked findings that came with the result (MG-455 rationale). It is what the
  result said about itself.
- **Finding**: one line of the stated summary tied to a bar and, optionally, a track.
- **Changed note**: a note the candidate adds, removes or modifies compared with its base version.
- **Supported**: a finding is supported when at least one changed note sounds in its bar (on its track, when it names
  one), before or after the change.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: What exactly does the marked text look like? → A: Under an unsupported finding line, one line "  (not supported by the changed notes: <reason>)"; after the findings, one line "Summary check: N of M finding(s) not supported by the changed notes (this compares the summary with the notes, it does not judge the music)."; for a summary on a result with no changed notes, the line "(The summary is not supported by the changed notes: no note changed in this result.)" before the disclaimer.
- Q: Which bars does a note "sound in"? → A: Every bar from the bar of its start to the bar of its last tick (start plus length minus one), using the song's own bar map of the version the note belongs to.
- Q: Does a summary-only result (no findings) with changed notes get any mark? → A: No; it is supported as a whole and the text is unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which parts of the summary the changes do not back (Priority: P1)

The person opens a proposal. Its summary says "tightened the kick in bar 3" and "new fill in bar 8 (Drums)", but the
candidate only changed notes in bar 3. The detail marks the bar-8 finding as not supported by the changed notes, with the
reason, so the person does not trust a claim the music does not show.

**Why this priority**: this is AC-1.

**Independent Test**: a stored candidate that adds one bass note in bar 1, with a recorded summary whose findings name
bar 1 (Bass), bar 1 (Drums) and bar 4.

**Acceptance Scenarios**:

1. **Given** a finding on bar 1 track Bass and a changed Bass note in bar 1, **When** the detail is read, **Then** the
   finding is supported and its line reads exactly as in MG-455.
2. **Given** a finding on bar 1 track Drums and no changed Drums note, **When** the detail is read, **Then** it is marked
   unsupported with the reason "no note changed on track Drums in bar 1".
3. **Given** a finding on bar 4 without a track and no changed note in bar 4, **When** the detail is read, **Then** it is
   marked unsupported with the reason "no note changed in bar 4".
4. **Given** a detail with a summary and no changed notes, **When** it is read, **Then** the summary as a whole is
   marked unsupported ("no note changed in this result"), and every finding is unsupported. A result that changes no
   note is never stored (the workspace refuses it with `ws.service.noop` and writes nothing), so this rule guards the
   detail itself and is shown on a detail built without changes.
5. **Given** any detail, **When** it is read, **Then** nothing is written and the counts of supported and unsupported
   findings are shown.

---

### User Story 2 - Details that are fully backed read as before (Priority: P1)

A proposal whose findings are all supported, or that has no summary, reads exactly as in MG-455.

**Why this priority**: other views and checks rely on the MG-455 text.

**Independent Test**: the MG-455 fixture (one Bass note in bar 1 with a bar-1 Bass finding), and a candidate without a
summary.

**Acceptance Scenarios**:

1. **Given** only supported findings, **When** the detail text is built, **Then** it is byte-identical to the MG-455 text.
2. **Given** no recorded summary, **When** the detail is read, **Then** there are no marks and the text is unchanged.

---

### Edge Cases

- A note that spans several bars supports findings in every bar it sounds in.
- A modified note supports the bars it sounded in before and after the change, on its track before and after.
- Track names are compared exactly.
- A summary text without findings is checked only as a whole (supported when any note changed).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The detail MUST check every finding of the stated summary against the changed notes and label it supported
  or unsupported.
- **FR-002**: A finding is supported when a changed note (added, removed or modified; before or after) sounds in its bar,
  on its track when it names one.
- **FR-003**: An unsupported finding MUST carry a plain reason: "no note changed in bar N" or "no note changed on track T
  in bar N".
- **FR-004**: A summary on a detail with no changed notes MUST be marked unsupported as a whole. A result that changes
  no note is never stored (`ws.service.noop`, nothing written), so no stored proposal reaches this rule.
- **FR-005**: The detail text MUST mark only unsupported items (a note under the finding line, one count line, and the whole-summary line, worded as in Clarifications); with
  no unsupported item it MUST be byte-identical to MG-455.
- **FR-006**: The check reads only; it never writes, calls a provider or adds a metric.
- **FR-007**: The marks MUST say they compare the summary with the changed notes, not judge whether the music is good.

### Key Entities

- **Summary check**: per finding, supported or not, with the reason.

## Success Criteria *(mandatory)*

- **SC-001**: In the fixture, 1 of 3 findings is supported and 2 of 3 are unsupported with the stated reasons.
- **SC-002**: For the MG-455 fixture and for a candidate without a summary the text is byte-identical to MG-455 (2 of 2).
- **SC-003**: Reading the detail adds 0 events.
- **SC-004**: A planted check that ignores the track marks the Drums finding supported and is caught.

## Assumptions

- The studio proposal detail panel draws its own lines; showing the marks there is proposed as a split for the studio
  window slot.
- No command-line or musical-tool surface shows proposal detail today; none is added.
- Free text in the summary is not parsed for bar or track names; only findings and the whole-summary rule are checked.
