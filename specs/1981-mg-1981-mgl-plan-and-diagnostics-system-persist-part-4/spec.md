# Feature Specification: Plan instrument name follows a program change (MG-1981)

**Feature Branch**: `feat/g013-mgl`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1981: When a proposal changes a track's program, the plan's instrument name is updated in
the same transaction, and review resolves the track by the new name. Test mgl.instrument_name_follows_program; fail: the
plan keeps the old instrument name after the program change."

**Source**: CAP-0414 AC-5 and AC-6 (R-IDEA-6590 "rewrite plan instrument name after recolouring", R-IDEA-30120 "update
plan instrument name on program change"). Nearest: MG-211 (orchestrator role), MG-813, MG-664, MG-286, MG-439.

**Background**: an orchestration proposal (and any `adjust_track` transaction) can change a track's GM program. Today the
transaction writes the new PROGRAM into the plan but leaves the plan's INSTRUMENT name as it was, so the plan says
"INSTRUMENT acoustic_piano; PROGRAM 4" while the track sounds as an electric piano. The orchestrator's review then cannot
trust the name and falls back to resolving the instrument by program (the old design note said so on purpose, because
the transaction could not rewrite the name).

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md (resolve clarify questions with documented
defaults), reported in the agent's summary.

- Q: Which role picks the new catalogue instrument: the plan's ROLE line or the role the compiled track has? → A: The
  compiled track's role (what the review also uses), so a plan without ROLE still gets an instrument of the same family.
- Q: Is a PROGRAM typed by hand in the MGL editor also covered? → A: No. A hand edit of the plan is the person's own text
  and stays as written; this feature covers program changes made by transactions (`adjust_track`, which every proposal
  uses).
- Q: Which catalogue counts when several instruments of a role share the program? → A: The first match in catalogue
  order (the same lookup the review and the range gate use, MG-3712), so the result is deterministic.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The plan names the new instrument after a program change (Priority: P1)

A musician accepts a proposal that recolours a piano track to program 4. After the transaction, the plan's TRACK names
`electric_piano` (the catalogue instrument of the same role with that program), its PROGRAM is 4, and the orchestrator's
review resolves the track by its plan name (source `plan`), not by program.

**Why this priority**: this is the acceptance (AC-5).

**Independent Test**: compile a plan whose KEYS track says INSTRUMENT acoustic_piano; apply an `adjust_track` program 4
transaction; the plan's track instrument is `electric_piano` and the review assignment has instrument `electric_piano`
with source `plan`.

**Acceptance Scenarios**:

1. **Given** a track with INSTRUMENT acoustic_piano and program 0, **When** a transaction sets program 4, **Then** the
   plan's INSTRUMENT is electric_piano, PROGRAM is 4, and the review resolves it by name (source `plan`).
2. **Given** the same project, **When** the transaction also holds a later operation that fails, **Then** nothing
   changes: the plan keeps INSTRUMENT acoustic_piano and program 0 (all-or-nothing, the existing rule).
3. **Given** the transaction applied, **When** it is undone, **Then** the plan names acoustic_piano again.

---

### User Story 2 - No stale name when the catalogue has no instrument for the new program (Priority: P1)

When the new program has no catalogue instrument of the track's role, the plan stops naming the old instrument: the
INSTRUMENT line is removed and, if the track had no ROLE line, its role is written as a ROLE line so the track keeps the
same role.

**Why this priority**: the fail mode is exactly "the plan keeps the old instrument name".

**Independent Test**: set program 5 on the acoustic_piano track that has no ROLE line: the plan has no INSTRUMENT on that
track, ROLE piano is written, and the track's role after recompiling is still piano.

**Acceptance Scenarios**:

1. **Given** a track with INSTRUMENT acoustic_piano, no ROLE, program 0, **When** program 5 is set, **Then** the plan's
   track has no INSTRUMENT, has ROLE piano, and compiles to a piano-role track with program 5.

### Edge Cases

- A program change to the program the named instrument already has keeps the name unchanged.
- A track whose plan names no INSTRUMENT gets none added (nothing stale to fix).
- Drum tracks: a program change on a drum track follows the same rule (the catalogue lookup is by the track's role).
- A PROGRAM typed by hand in the plan text is not rewritten (out of scope; the person's own text).
- Locked tracks are refused before any change (existing rule `mgl.tx.locked_track`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When an `adjust_track` operation sets a program and the plan's track names an INSTRUMENT whose catalogue
  program differs from the new program, the same operation MUST rewrite the INSTRUMENT to the catalogue instrument of the
  compiled track's role with the new program (the first in catalogue order, the lookup the review uses).
- **FR-002**: When the catalogue has no instrument of the track's role with the new program, the operation MUST remove
  the INSTRUMENT from the plan's track and, when the track has no ROLE, write the track's role as ROLE, so the compiled
  role does not change.
- **FR-003**: The rewrite MUST be part of the same transaction: all-or-nothing with the other operations, included in the
  transaction's plan diff, and restored by undo.
- **FR-004**: After the rewrite, the orchestrator's review MUST resolve the track from its plan INSTRUMENT (source
  `plan`) whenever the new name exists.
- **FR-005**: A program change to the named instrument's own program, or on a track without INSTRUMENT, MUST leave the
  INSTRUMENT as it is.
- **FR-006**: The change is in the Qt-free core, offline and deterministic; no MGL grammar or schema change.

### Key Entities

- **Plan track**: INSTRUMENT (catalogue name, optional), ROLE (optional), PROGRAM.
- **Catalogue instrument**: name, role, GM program (MG-030 table plus the MG-3712 GM guitar and bass entries).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In test `mgl.instrument_name_follows_program`, 100% of the program changes leave a plan that names either
  the instrument of the new program or no instrument (never the old one).
- **SC-002**: The review resolves the recoloured track with source `plan` in the test case where a catalogue instrument
  exists.
- **SC-003**: Existing transaction and orchestrator tests keep their results apart from the expected plan-diff path of the
  instrument.

## Assumptions

- "Proposal" covers every `adjust_track` transaction (orchestrator proposals produce them); the rewrite lives in the
  transaction, so every proposer gets it.
- The orchestrator design note that review resolves by program after a recolouring describes the old behaviour; resolving
  by program stays as the fallback when no name exists.
