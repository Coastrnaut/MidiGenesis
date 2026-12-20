# Feature Specification: Reopening a song shows its plan; per-field plan choices reach adoption as the CLI's do

**Feature Branch**: `feat/g-studio-window-2` (spec directory `specs/3775-mg-3775-mgl-plan-reopen-accept-values`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-3775 (split from MG-1412 AC-1 and AC-4 under cycle-time rule 7 and owner decision 322). AC-1: Reopening a
song with a stored plan shows its sections and each section's approval state, not an empty workspace. Test
`gui.ai_song_flow.reopen_shows_plan` [fail: The reopened song shows an empty plan view.] AC-4: When the reviewed plan
differs from the brief, the studio window lets the musician choose per field to keep the plan value, and that choice
reaches adoption exactly as the CLI's accept-plan-value list does. Test `gui.ai_song_flow.accept_plan_value_parity`
[fail: The GUI adopts without passing any accepted plan values.]

## Context

The "Compose with AI" flow (MG-592) saves every step in the song: the brief, the plan attempt, the adopted plan and the
guided session started from it. Reopening a song derives the step from those records (generate or approve) but shows
only a status sentence: the plan card stays empty and nothing lists the plan's sections or where each one stands. The
per-field plan value choice exists in the window since MG-1280 (one checkbox per conflicting field, recorded in the
adoption record), and the CLI's `--accept-plan-value FIELD` exists since MG-1279; nothing checks that both give the same
decisions and the same adopted values.

## Clarifications

### Session 2026-12-20

Resolved by the agent with documented defaults (autonomous run, never asked; reversible).

- Q: What is a section's approval state? → A: It comes from the guided session's tasks for that section (the tasks
  whose bar range overlaps it; song-wide tasks are left out). In order: the plan is not approved yet → "plan not
  approved"; any task waits for the musician's decision → "waiting for your approval"; any task failed, was cancelled,
  was interrupted or is uncertain → "needs attention"; every task succeeded (in a guided session only an approved
  change lets a task succeed) → "approved"; otherwise → "not finished"; a section with no task → "no section work".
- Q: Where is it shown? → A: In the "Compose with AI" step tab, as a list "Plan sections" with one line per section:
  name, bars and state, in words. The plan card tab also shows the adopted plan (sections, chords, tempo) with the
  source "the approved plan".
- Q: When is it shown? → A: Whenever the flow is at generate or approve and the latest plan attempt was adopted: after a
  reopen, and right after the musician approves the plan. At brief, plan and review there is no adopted plan, so the
  list is hidden.
- Q: Does reopening contact a provider or change anything? → A: No. It reads the stored records only.
- Q: What does "exactly as the CLI's accept-plan-value list does" mean for the test? → A: The window and the CLI both
  turn the list of accepted fields into decisions with the same shared rule and apply it with the same shared step
  (`studio song` calls them directly). The test approves in the window with each of the four lists (none, tempo, metre,
  both) and checks that the adoption record's decisions (field, brief value, plan value, decision, source) and the
  adopted tempo and metre equal what that shared rule and step give for the same list on the same plan. The CLI's own
  record is already checked by `core.studio_song_accept_plan_value`.
- Q: Is AC-4 new work? → A: The choice itself and its recording are already met by MG-1280; this feature adds the
  parity proof. The report names it as partly met.
- Q: Does the section list follow later approvals without a reopen? → A: Yes. It is read again whenever the flow's
  composer session reports a change (an approval, a rejection or a finished role), so it never shows an old state.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pick up where I left off (Priority: P1)

A musician approved an AI plan with two sections, generation ran, and they closed the studio. When they open the song
again and go to "Compose with AI", they see the plan's two sections with their bars and where each stands (for example
"waiting for your approval"), and the plan card shows the approved plan instead of an empty view.

**Why this priority**: an empty view after reopening makes the musician think the work is lost (AC-1).

**Independent Test**: approve a plan in a song workspace (scripted mock provider), close the window, open it again and
read the step tab's section list and the plan card; the mock is not called again.

**Acceptance Scenarios**:

1. **Given** a song whose AI plan was approved and generated, **When** it is opened again, **Then** the step tab lists
   each section of the approved plan with its bars and a state in words, and the plan card shows the plan's sections.
2. **Given** the same, **When** it is opened again, **Then** no provider is contacted and nothing in the song changes.
3. **Given** a song at plan review (not adopted), **When** it is opened again, **Then** the section list is hidden and
   the stored proposal is shown for review as before.

### User Story 2 - My per-field choice means the same as on the command line (Priority: P1)

A musician's brief says 84 BPM in 4/4 and the AI plan says 140 BPM in 3/4. In the window they tick "use the plan's
tempo" only. Adoption records the same decisions, and adopts the same tempo and metre, as `studio song` with
`--accept-plan-value tempo` would for that plan.

**Why this priority**: the two ways to make a song must not disagree (AC-4).

**Independent Test**: for each of the four lists, approve in the window and compare the adoption record and adopted
values with the shared rule's result for the same list.

**Acceptance Scenarios**:

1. **Given** a plan that differs from the brief in tempo and metre, **When** the musician ticks none, tempo, metre or
   both and approves, **Then** the recorded decisions and the adopted tempo and metre equal the CLI rule's result for
   the same list.
2. **Given** the musician ticks a field, **When** they approve, **Then** the decision source is `accept_plan_value`;
   an unticked conflicting field keeps the brief's value with source `default`.

### Edge Cases

- The session cannot be read (damaged store): the list says the state could not be read; nothing is invented.
- An adopted plan whose stored draft cannot be loaded: the list is hidden and the status says the plan could not be
  read.
- A plan with no conflicts: no choices are shown and adoption records no decisions (as today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the flow is at generate or approve with an adopted plan, the step tab MUST list every section of the
  adopted plan, in plan order, with its bars and one state from the closed list in the clarifications.
- **FR-002**: The plan card MUST show the adopted plan when the flow reaches generate or approve after a reopen.
- **FR-003**: Reopening MUST NOT contact a provider and MUST NOT change the song.
- **FR-004**: The section list MUST be hidden at brief, plan and review.
- **FR-005**: The window's per-field plan value choice MUST give the same decisions and the same adopted tempo and
  metre as the CLI's accept-plan-value list for the same plan and list.
- **FR-006**: States are words, readable by a screen reader; no colour carries meaning.
- **FR-007**: The section list MUST be read again whenever the composer session reports a change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a reopen, 100% of the approved plan's sections are listed with a state, and the provider call
  count stays 0.
- **SC-002**: For all four accept lists, the window's adoption equals the CLI rule's result (4 of 4).
- **SC-003**: The tests `gui.ai_song_flow.reopen_shows_plan` and `gui.ai_song_flow.accept_plan_value_parity` pass.

## Assumptions

- Tests use the scripted mock provider; nothing is sent over a network.
- MG-1412 (the parent) is a predecessor by record only; this split carries its AC-1 and AC-4 unchanged.
