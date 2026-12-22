# Feature Specification: MG-3111 A notes-per-bar range for a contextual regeneration, with the realised density and "met" in its report

**Feature Branch**: `feat/spec-ahead-10` (spec directory `3111-mg-3111-c-r-b-0024`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3111 (review c R-B-0024, CAP-0568 RS-009; nearest MG-594 contextual AI actions, extended by MG-2582 steering): Request density 2-4 notes per bar: report shows realised density and 'met'; planted run where it does not (test must reject)."

## Reading of the ledger text (smallest testable reading)

A person regenerating or varying a selection, section or track from an editor (MG-594 contextual AI actions) can today
steer density only relative to the notes there now (sparser, same, denser; MG-2582). They cannot ask for an absolute
density such as "2 to 4 notes per bar", and the preview does not show the density that came out against such a request.

This feature adds an optional notes-per-bar range to the steering of a regeneration or variation. The offline engine
reshapes the fresh notes toward the range with the same thinning and filling steps MG-2582 uses, and the preview report
shows, per target track of each alternative, the realised notes per bar and "met" or "not met". "Notes per bar" counts
note starts: notes that start together (a chord) count once, the unit MG-2582's density already uses.

## What is already on main

- Contextual AI actions with preview, create and records (`include/midigenesis/orchestration/contextual_actions.h`), test `core.contextual_actions`.
- Relative density, register and contour steering with a per-track "reached" report (`include/midigenesis/generators/steering.h`, MG-2582), tests `backlog.r8_309.ac01` and `ac02` (studio window).
- No absolute density request and no "met" line for one (source note, re-checked on main 2026-12-22).

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: Which notes does the realised value count? → A: Every note start of the target track inside the region after the change, kept (locked) notes included, divided by the region's bar count; that is what will play there.
- Q: Does a variation apply the range to every alternative? → A: Yes; each alternative gets its own line per target track.
- Q: Where does the realised report live? → A: In the preview the person reads before creating (as MG-2582's reached lines do); the stored request records the asked range, so a later preview of the same request shows the same lines.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for 2-4 notes per bar and see whether it was met (Priority: P1)

The person chooses "Regenerate section" (or Vary) and asks for 2 to 4 notes per bar. The preview shows each alternative
and, for each target track, a line such as "Lead: 2.75 notes per bar (asked 2-4): met".

**Why this priority**: the whole ledger acceptance.

**Independent Test**: a fixed song with a sparse lead (1 note per bar) and a busy lead (8 notes per bar) over 4 bars;
the preview with the range 2-4 reports a realised value inside the range and "met" for both; the planted run (the range
step removed, so the engine's notes stay as they are) reports "not met" and the test rejects it.

**Acceptance Scenarios**:

1. **Given** a section whose fresh notes would be 8 per bar, **When** the person asks for 2-4 notes per bar, **Then** the preview's track line shows a realised value from 2 to 4 and "met".
2. **Given** a section whose fresh notes would be 1 per bar, **When** the person asks for 2-4, **Then** notes are added on free sixteenth positions until at least 2 per bar where room allows, and the line shows the value and "met".
3. **Given** the range cannot be reached (no free sixteenth positions left), **Then** the line shows the realised value and "not met"; nothing is hidden or rounded into the range.
4. **Given** a request without a range, **Then** the preview, the stored request and the digest are the same bytes as before this feature.

### Edge Cases

- Drums and percussion: the range applies (density is the one choice that applies to them under MG-2582).
- A range together with a relative density choice is refused before anything is computed ("a notes-per-bar range replaces the density choice").
- Revise takes no steering (existing refusal), so it takes no range either.
- Bounds: whole numbers from 1 to 32, low not above high; otherwise refused with the existing steering refusal code.
- Bars of different meters: the bar count of the region comes from the song's meter-aware bar lines.
- Provider route: the range is sent only when the person set it, inside the steering block of the payload the person sees before sending; the realised report is for the offline alternatives only (provider candidates are not measured by this feature).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A regeneration or variation request MUST accept an optional notes-per-bar range (low and high, whole numbers 1-32, low ≤ high).
- **FR-002**: With a range, the offline engine MUST thin the fresh notes of each target track to at most high × bars note starts (strong positions kept first) and fill them to at least low × bars where room allows, using MG-2582's steps. Room allows while some gap between note starts holds at least two sixteenths and its middle does not sound a pitch a kept note already sounds there; then the filling stops.
- **FR-003**: The preview report MUST show, for each target track of each changing alternative, the realised notes per bar (two decimals; every note start of the track inside the region after the change, kept notes included, over the region's bars) with the asked range and "met" when it lies within the range, otherwise "not met".
- **FR-004**: A request without a range MUST produce byte-identical previews, stored requests, digests, records and payloads; a stored request without the range field reads as no range.
- **FR-005**: A range with a relative density choice, a range on revise, or bounds outside FR-001 MUST be refused before anything is computed or sent; a stored steering whose range breaks FR-001 MUST be refused when read.
- **FR-006**: No provider is contacted by the tests; the provider route sends the range only when set and only through the existing consent and preview path (no silent switch or fallback).

### Key Entities

- **Notes-per-bar range**: low, high (whole numbers).
- **Realised density line**: track, realised notes per bar, asked range, met or not met.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the two fixtures, the preview with 2-4 reports a value in [2, 4] and "met" for both (backlog.mg_3111.ac01).
- **SC-002**: Each planted fault is rejected (backlog.mg_3111.ac01_planted): (1) the range step removed (the busy fixture reports "not met"); (2) a report saying "met" for 8.00 per bar against 2-4; (3) the realised value counted over the new notes only, ignoring kept notes (a fixture where only the full count lies in range).
- **SC-003**: The existing contextual action and steering tests pass unchanged (requests without a range).

## Assumptions

- "Notes per bar" counts note starts (a chord counts once), as MG-2582's density does; this is a steering report, not a registered metric, and the CHART reads nothing from it.
- Stored projects and songs replay unchanged; no metric registry row is added.
- The studio window's control for the range is a GUI split (studio window slot), not part of this core feature.

## Notes

- Split: 3111-gui (range spin boxes in the context action dialog beside the density choice), studio window slot, about 1 h.
