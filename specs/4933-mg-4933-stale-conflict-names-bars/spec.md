# Feature Specification: a stale-context conflict names its bars to the person

**Feature**: MG-4933
**Created**: 2026-12-25
**Status**: Draft
**Input**: A stale-context conflict doesn't name its bars to the person.

## The fault

When several parts of a song are written at the same time, one part can be written against chords that another part changes in
the same bars. The later result is then held back (MG-1237). The program knows the other part and the bars that both touch, but
the text that the person reads says only "Lead, bars 1-8: held back, it clashes with another part (context_stale)". The person
can't tell with which part, or in which bars.

## Clarifications

### Session 2026-12-25

- Q: What does the line say? → A: Documented default, waiting for the owner because the words are new: "Lead, bars 1-8: held back,
  it clashes with Piano in bars 5-8 (context_stale)".
- Q: Which conflicts are named? → A: Those with a stale context, which carry their bars. The two other kinds keep their line.
- Q: Does the text say who changed the chords? → A: No. Either side can have changed them, so the line only says who clashes and where.
- Q: Can a person meet it today? → A: Not on a normal run. The full song writes harmony before the parts that follow it, one
  harmony track at a time, so that this conflict doesn't come up (MG-1237, MG-4432). The line is what the person reads if a
  conflict comes up nevertheless. The test plants one through the real merge.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person knows where to look (Priority: P1)

A person reads after a full song which parts are missing, and wants to look at the bars of a clash.

**Why this priority**: it is the feature.

**Independent Test**: plant a stale conflict in the real merge of two parts and read the text of the report.

**Acceptance Scenarios**:

1. **Given** Lead on bars 1-8 is held back because it shares bars 5-8 with Piano's changed chords, **When** the person reads the
   list of missing parts, **Then** the line names Lead, bars 1-8, Piano and bars 5-8. (Planted: the bars are left out.)
2. **Given** the same report as data, **When** a program reads it, **Then** the missing part has the other part's name and the
   list of shared bars.
3. **Given** two held-back ranges of one track that clash with the same part, **When** the person reads the list, **Then** there is
   one line with both ranges and all shared bars. **Given** they clash with different parts, **Then** there are two lines.

### Edge Cases

- One shared bar: "in bar 5".
- Shared bars with a hole: "in bars 5-6 and 8".
- The other part isn't among the planned ranges: "it clashes with another part in bars 5-8".
- A report without shared bars (another kind of conflict, or an older report): the line and the data are as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a part held back with a stale context, the text the person reads MUST name the other part and the shared bars.
- **FR-002**: The same report as data MUST carry the other part's name and the shared bars, and MUST NOT carry these fields for any
  other missing part.
- **FR-003**: Ranges of one track MUST be joined in one line only when reason, code and the other part are the same.
- **FR-004**: The lines and the data of every other missing part MUST stay as they are, byte for byte.
- **FR-005**: What is merged, held back or stored MUST NOT change, and the order in which parts are written MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted conflict's line holds all 4 facts: track, its bars, the other part, the shared bars (today: 2 of 4).
- **SC-002**: 0 changed characters in the lines and data of the other missing parts.

## Assumptions

- Extends MG-1237 (the conflict and its bars) and MG-4432 (the list of missing parts). The compose command, the song tool and the
  stored report share one text and one form of data, so all three get it.
- Out of scope: the bars of the two other kinds of conflict; making a conflict appear in a normal run.
