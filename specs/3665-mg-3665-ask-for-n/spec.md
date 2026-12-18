# Feature Specification: Ask for N songs

**Feature Branch**: `feat/mg-3660-factory-route`
**Feature ID**: MG-3665
**Created**: 2026-12-17
**Status**: Draft (implementation waits until MG-3656 is on proto/1217)
**Input**: Ledger MG-3665 (owner decisions 200 and 201; factory parity checklist section 1.9, gap G-7).

## Background

On 2026-12-13 one sentence ("another 200 funk songs") started a hand-run factory: a brief pool, a plan, a pilot of 4,
a read-back, then the rest. This feature gives the studio the same flow from the main text box, on the batch runner
(MG-3656), the brief pool (MG-3653) and the chosen Claude route. The factory panel (MG-3661) gets the same entry when
it lands.

## Clarifications

### Session 2026-12-17

- Q: How is the count written? → A: As digits ("12") or the number words one to twenty; the first count before the kind
  word counts ("make 12 funk songs", "twelve funk songs"). Anything else is not a batch.
- Q: Where do the songs go? → A: Each delivered song stays in the run folder under the studio data folder (MG-3656
  records); the view lists them and opens any one as a new song, as MG-3660 does for a single Create.
- Q: Which seed is used? → A: A fresh seed from the time of the request, recorded in the plan; the same plan file always
  reproduces the same briefs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One sentence plans N songs for one approval (Priority: P1)

The person types "make 12 funk songs with a brighter horn line" and presses Create. The app recognises a count and a
song kind it knows, builds 12 briefs of that kind (each carrying the person's other words as a note), plans the run with
a pilot of 4 on the chosen AI, and shows the plan once: the number of songs, the pilot size, the prompt sheet, the arm,
the number of songs worked on at once, the usage guard figures and the worst case usage (Claude Code) or cost (the
Claude API). Nothing is sent.

**Why this priority**: it is the entry; without it nothing else in the flow is reachable.

**Independent Test**: with a fake Claude Code chosen, the sentence opens the plan view with 12 songs and a pilot of 4,
and the fake has been asked nothing.

**Acceptance Scenarios**:

1. **Given** Claude Code is chosen, **When** the person creates "make 12 funk songs", **Then** a plan of 12 songs with
   a pilot of 4 is shown and nothing is sent.
2. **Given** "make 3 funk songs", **Then** the pilot is all 3 songs (no later release step).
3. **Given** a sentence with no count, or a kind the app does not know, **Then** it is an ordinary single Create
   (MG-3660), not a batch.
4. **Given** a count above 1000, **Then** the plan is refused with a named reason and nothing is made.

---

### User Story 2 - Approve once, pilot, then release (Priority: P1)

The person approves the exact plan once (owner decision 201). The app sends only the pilot songs, shows each pilot song
as it arrives in the same view, and then waits. A Release button sends the rest. Closing the view or not pressing
Release sends nothing more.

**Independent Test**: after Approve, the fake receives 4 sends and the view says it is waiting for Release; after
Release it receives 8 more; total 12.

**Acceptance Scenarios**:

1. **Given** the plan view, **When** the person presses Approve, **Then** exactly the pilot songs are sent.
2. **Given** the pilot is done, **When** nothing is pressed, **Then** nothing more is sent.
3. **Given** the pilot is done, **When** the person presses Release, **Then** the remaining songs are sent.
4. **Given** a send whose bytes differ from the approved plan, **Then** it is refused (MG-3656) and shown.

---

### User Story 3 - Guards hold throughout (Priority: P1)

The usage guard (automatic readings, MG-3662) pauses or stops the run with its named reason; a spend refusal stops it;
there is never a silent switch to another AI or to the offline engines.

**Independent Test**: a planted weekly 79% reading stops the run after the pilot with `cli.usage.weekly_stop`; nothing
else is sent.

### Edge Cases

- The chosen AI is unavailable: the same refusal and explicit offline choice as MG-3660; no plan is made.
- The person changes the sentence after the plan is shown: the plan is discarded; a new Create makes a new plan.
- The studio closes during the pilot: the run is resumable later; uncertain sends are listed, never resent silently.
- The person closes the plan view before Approve: the plan stays recorded but nothing is sent; no approval exists.
- Two batch requests at once: the second is refused while a run is going (one run at a time from the text box).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Create sentence with a count N (1..1000) and a known song kind MUST start the batch flow; any other
  sentence MUST stay a single Create (MG-3660).
- **FR-002**: The app MUST build N briefs of that kind (MG-3653 pool, a fresh seed recorded in the plan) and attach the
  sentence's other words to every brief as the person's note.
- **FR-003**: The app MUST plan the run on the chosen route with a pilot of min(4, N) songs and record the exact request
  of every song before anything is shown (MG-3656 plan).
- **FR-004**: The plan view MUST show N, the pilot size, the prompt sheet, the arm label, the jobs, the guard figures and
  the worst-case usage or cost, and MUST send nothing before Approve.
- **FR-005**: Approve MUST record the one approval of the exact plan (decision 201) and send only the pilot songs.
- **FR-006**: The view MUST show each pilot song's outcome as it arrives, then wait; only an explicit Release MUST send
  the rest.
- **FR-007**: Consent, the usage guard (MG-3662), spend-refusal stop, no silent fallback or switch and no automatic resend
  MUST hold exactly as in the runner.
- **FR-008**: The factory panel (MG-3661) MUST reach the same flow when it lands (one path, no second runner).
- **FR-010**: The count MUST be read from digits or the number words one to twenty, the first count before the kind
  word; the seed MUST be recorded in the plan.
- **FR-011**: Delivered songs MUST stay in the run folder and be listed in the view; opening one MUST make a new song as
  MG-3660 does.
- **FR-012**: Closing the view before Approve MUST send nothing and record no approval.
- **FR-013**: Approve, Release, Pause and Stop MUST have accessible names and keyboard access; Approve is never the
  default button.
- **FR-009**: Tests MUST use a fake Claude Code only (offscreen).

### Key Entities

- **Batch request**: count, song kind, note (remaining words), route, seed.
- **Plan view state**: planned -> approved -> pilot running -> waiting for release -> released -> done | paused | stopped.

## Success Criteria *(mandatory)*

- **SC-001**: "make 12 funk songs" gives a plan of 12 with a pilot of 4 and 0 sends before Approve.
- **SC-002**: After Approve exactly 4 sends; after Release exactly 8 more; never more than 12.
- **SC-003**: A planted weekly 79% reading results in 0 further sends and the named reason shown.
- **SC-004**: A sentence without a count or kind makes no plan (0 batch runs).

## Assumptions

- The known song kinds are MG-3653's profiles (funk, industrial at the time of writing).
- The pilot size is min(4, N), as the hand-run factory used.
- The runner, its records and its approval file are MG-3656's; this feature adds only the entry, the view and the hand-off.
- The runner folder lives under the studio data folder, one folder per batch request.
