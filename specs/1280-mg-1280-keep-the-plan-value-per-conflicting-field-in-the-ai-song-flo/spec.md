# Feature Specification: Keep the plan value per conflicting field in the AI song flow

**Feature Branch**: `feat/mg-1258-1280-plan`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1280. In the studio AI song flow the musician can choose, per conflicting field, to keep the plan value instead of the brief value. Nearest MG-674 (pass). AC-1: conflict shown with a per-field choice before approval [pass: offscreen Qt test: brief and plan tempo both visible / fail: generic warning only]. AC-2: choosing the plan value adopts it for that field only [pass: adopted revision has plan tempo and brief metre / fail: both or neither change]. AC-3: with no choice the brief value is kept and the decision recorded [pass: adoption event records kept brief / fail: silent switch]. Owner FC-039: unstated tempo and metre left out of the plan prompt. Offline, scripted mock provider."

**Background**: In the studio's "Compose with AI" flow (MG-592/MG-593) a plan whose tempo or metre differs from the brief
keeps the brief's value; the difference is appended as a sentence to the step status line, and the only way to use the
plan's value is to type it into the Plan editor. MG-674 added per-field decisions with a recorded source to the planner,
and MG-1279 offers them on the command line. This feature gives the musician the same per-field choice in the studio.

## Clarifications

### Session 2026-12-12

Resolved by the lead agent under the autonomous-run rule (documented reversible defaults; no question was asked).

- Q: Where is the per-field choice shown? → A: In the "Compose with AI" step panel, under the status line, at plan
  review only (FR-001).
- Q: What wins when the Plan editor holds the plan's tempo but the choice is off? → A: The per-field choice; the brief's
  value is used and the status says so (US3 scenario 2, FR-002).
- Q: Which source is recorded for a studio choice? → A: `accept_plan_value`, the same source as the CLI flag, so CLI and
  studio records read alike (FR-003).
- Q: Is the choice remembered when the song is reopened before approval? → A: No; it starts off again (nothing is
  adopted until approval) (Edge Cases).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only in tests (scripted mock),
  zero outbound connections, 0 USD; the plan prompt is unchanged (owner FC-039) (FR-005, FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See each conflict with its own choice before approving (Priority: P1)

A musician writes a brief at 84 BPM in 4/4 and asks for an AI plan. The model proposes 140 BPM in 3/4. In the "Compose
with AI" step panel, before "Approve plan and generate", the panel lists each conflict on its own line, showing both
values (for example "Tempo: your brief 84 BPM, the plan 140 BPM") with a choice "Use the plan's value" that is off by
default.

**Why this priority**: AC-1; a generic warning hides which value wins.

**Independent Test**: `test_plan_value_choice` (offscreen studio window, scripted mock provider) reaches the review step
and reads the panel.

**Acceptance Scenarios**:

1. **Given** the 84/4-4 brief and the 140/3-4 mock plan, **When** the flow reaches plan review, **Then** the panel shows
   one choice for tempo and one for metre, each naming the brief value and the plan value, both off.
2. **Given** a plan that agrees with the brief, **When** the flow reaches plan review, **Then** no conflict choice is
   shown.
3. **Given** the choices are shown, **When** the plan is approved, **Then** the choices are no longer offered (the
   decision is made).

---

### User Story 2 - Choosing the plan value changes that field only (Priority: P1)

The musician turns on "Use the plan's value" for tempo only and approves. The adopted plan, and the song generated from
it, use 140 BPM and 4/4.

**Why this priority**: AC-2.

**Independent Test**: the same test turns on the tempo choice, approves, and reads the adoption record and the
generation plan.

**Acceptance Scenarios**:

1. **Given** the tempo choice on and the metre choice off, **When** the plan is approved, **Then** the adopted plan has
   tempo 140 and metre 4/4, and the adoption record lists `tempo: plan_accepted` and `meter: brief_kept`.

---

### User Story 3 - With no choice the brief wins and the decision is recorded (Priority: P1)

The musician approves without touching the choices. The brief's tempo and metre are used, and the adoption record says
so for each conflicting field, with the source "default".

**Why this priority**: AC-3; no silent switch to the plan value.

**Independent Test**: the same test approves with no choice and reads the adoption record.

**Acceptance Scenarios**:

1. **Given** both choices off, **When** the plan is approved, **Then** the adopted plan has tempo 84 and metre 4/4, and
   the adoption record lists both fields with `brief_kept` and source `default`.
2. **Given** both choices off and the musician had typed the plan's tempo into the Plan editor, **When** the plan is
   approved, **Then** the brief's tempo is used (the per-field choice decides), and the status says so.

### Edge Cases

- The flow reopened at review (from the saved work): when the stored proposal is shown again, its conflicts are shown
  again with every choice off (a choice is not remembered across a reopen).
- An offline fallback plan: it follows the brief, so normally no conflict is shown.
- A plan value that cannot be applied: the decision is `brief_kept` with source `invalid_plan_value` (planner rule).
- FC-039 (owner): the plan prompt is unchanged; tempo and metre the brief does not state are not added to it.
- Accessibility: each choice is a labelled control whose text carries both values (not colour alone) and is reachable by
  keyboard.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At plan review the step panel MUST list every plan-versus-brief conflict (tempo, metre) as its own
  control showing the field, the brief value and the plan value, with "use the plan's value" off by default.
- **FR-002**: Approval MUST adopt the plan with the plan value for exactly the fields whose choice is on and the brief
  value for every other conflicting field.
- **FR-003**: The adoption record MUST list, for every conflict, field, brief value, plan value, decision and source
  (`accept_plan_value` for a chosen field, `default` otherwise).
- **FR-004a**: After approval the status line MUST name each conflicting field with the value used and whether it
  came from the plan (chosen) or the brief (kept).
- **FR-004**: The choices MUST be cleared after approval or when a new plan is shown.
- **FR-005**: Nothing is sent to a provider by showing or changing a choice; the plan prompt is unchanged (FC-039).
- **FR-006**: Tests are offline: an offscreen studio window and a scripted mock provider.

### Key Entities

- **Conflict choice**: one per conflicting field: field, brief value, plan value, chosen (on/off).
- **Plan value decision**: the MG-674 record written at adoption.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a plan with two conflicts the panel shows 2 choices, each with both values visible.
- **SC-002**: With one choice on, exactly 1 field takes the plan value in the adopted plan.
- **SC-003**: With no choice, 0 fields take the plan value and every conflict has a recorded `brief_kept` decision.

## Assumptions

- The per-field choice replaces typing the value in the Plan editor as the way to take a plan's tempo or metre; the Plan
  editor still edits every other field.
- The same decision record as MG-674 and MG-1279 is used, so the CLI and the studio record decisions alike.
