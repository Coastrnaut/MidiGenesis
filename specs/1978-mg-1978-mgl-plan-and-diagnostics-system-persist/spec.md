# Feature Specification: plan duration fit (MG-1978)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1978, AC-1: "The plan length matches the brief duration within the stated tolerance, or the mismatch
is shown before realisation. Test mgl.plan_duration_fit [fail: A 3-minute brief yields a 1-minute plan with no
message.]" Nearest MG-211.

## Context

A brief may state a length (for example "3 minutes"). An MGL plan's length is the sum of its sections at the plan's own
tempo and metre. Today an AI-written plan can be much shorter or longer than the brief asked, and the person learns of it
only after the song is made, if at all. The plan's tempo and metre already get a "the plan proposes X; your brief's Y is
kept" notice before realisation (MG-674); length has none. `mgl validate --brief` compares only genre and style.

## Clarifications

### Session 2026-12-22

- Q: Does the flow stop and wait for the person when the length differs? → A: No new stop. The notice is shown before
  realisation exactly where and when the tempo and metre notices are shown; whatever pause or approval those surfaces
  already have applies unchanged.
- Q: Which surfaces does this id change? → A: The core AI song flow (composer) and the CLI studio song commands; the
  studio window display is a separate split for the studio window slot.
- Q: How are lengths written in the notice? → A: Minutes and seconds, `m:ss`, rounded to the nearest second, for the plan,
  the brief and both ends of the allowed range.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The AI flow shows a length mismatch before the song is made (Priority: P1)

**Why this priority**: it is the acceptance criterion's failure case.

**Independent Test**: `mgl.plan_duration_fit` (AI-flow case, with a planted loopback/mock plan reply; no provider call).

**Acceptance Scenarios**:

1. **Given** a brief asking for 180 seconds and a plan reply of 60 seconds, **When** the plan is checked, **Then** a notice
   "the plan lasts 1:00; your brief asked for 3:00 (allowed 2:42 to 3:18)" is shown before realisation, in the same place
   and at the same moment as the tempo and metre notices.
2. **Given** a brief asking for 180 seconds and a plan of 175 seconds, **When** checked, **Then** no notice.
3. **Given** a brief with no length, **When** checked, **Then** no notice and no change from today.

### User Story 2 - `mgl validate --brief` reports the length (Priority: P2)

**Why this priority**: lets a person or script check a plan file against a brief file before compiling.

**Independent Test**: `mgl.plan_duration_fit` (validate case) and `cli.mgl_validate_brief_duration`.

**Acceptance Scenarios**:

1. **Given** a plan of 60 seconds and a brief file asking for 180 seconds, **When** `mgl validate --brief` runs, **Then**
   warning `mgl.sem.brief_duration_mismatch` names both lengths and the allowed range, and the exit code is unchanged
   (a warning does not fail validation).
2. **Given** a plan within the tolerance, **When** validated with the brief, **Then** no length diagnostic.

### Edge Cases

- Tempo or metre changes inside the plan: the length follows them section by section.
- A pickup bar counts its own length.
- The plan proposes a TEMPO or METER that differs from the brief and the brief's value is kept: the length is computed
  at the values the song will be made with (the kept first tempo and metre; later changes in the plan still apply).
- A plan whose length cannot be computed (it fails validation): no length notice; the validation errors stand.
- The tolerance is never smaller than one bar at the plan's last tempo and metre (a short brief with long bars).
- The AI repair prompt is not changed by the notice (no new text is sent to a provider).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compute a plan's length in seconds from its sections, tempo changes, metre changes and
  pickup, without generating notes.
- **FR-002**: The tolerance MUST be the larger of 10% of the brief's length and one bar of the plan's last section, and
  MUST be stated in every notice.
- **FR-003**: When a brief states a length and the plan's length is outside the tolerance, the AI plan flow MUST show a
  length notice before realisation, on the surfaces this id covers that show the tempo and metre notices (the core AI song
  flow and the CLI studio song commands); the studio window is a proposed split (Notes).
- **FR-004**: `mgl validate --brief` MUST report warning `mgl.sem.brief_duration_mismatch` (name "plan length differs from
  the brief") when the brief file states a length and the plan is outside the tolerance.
- **FR-005**: Briefs without a length, stored projects and recorded runs MUST behave as today; the notice MUST NOT be
  added to any text sent to a provider.
- **FR-007**: Lengths in notices MUST be written `m:ss`, rounded to the nearest second.
- **FR-006**: The notice MUST NOT change or stretch the plan; the person decides.

### Key Entities

- **Plan length fit**: plan seconds, brief seconds, tolerance seconds, fits (yes/no).

## Success Criteria *(mandatory)*

- **SC-001**: For the planted 3-minute brief and 1-minute plan, the notice appears before realisation on the core flow and
  the CLI, and `mgl validate --brief` reports the warning.
- **SC-002**: For plans within the tolerance and briefs without a length, outputs equal today's.
- **SC-003**: No test sends a request to a provider (planted loopback or mock reply only).

## Assumptions

- The brief's length is `targetSeconds` in the plan flow and `durationSeconds` in a brief file.
- The studio window's display is a GUI part (see Notes).

## Notes

- Split for the studio window slot: showing the notice in src/gui (the AI song flow window, next to the existing tempo and
  metre notices) is a GUI part and is proposed as a split; this id covers core, CLI and the composer flow.
- Estimated about 2.5 h without the GUI part.
- No metric registry row and no change to what the CHART reads.
