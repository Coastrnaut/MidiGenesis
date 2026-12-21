# Feature Specification: Steering for contextual AI actions and one selection-edits session (MG-2582)

**Feature Branch**: `feat/g-critique-3`

**Created**: 2026-12-20

**Status**: Draft

**Input**: Ledger MG-2582 (extends MG-594): "AC-1: Give region regeneration richer steering than a single temperature, since users of selection-and-regenerate wanted more. Test backlog.r8_309.ac01. AC-2: group contextual revision one session @ create-screen. Test backlog.r8_309.ac02. AC-3: tooltip of a disabled context-menu entry shows the reason [covered R-B-0007]. AC-4: Actual project score and head unchanged, not merely track presence [covered codex-wave-010:191]."

## Clarifications

### Session 2026-12-20

Autonomous run: documented defaults, reversible, not owner approvals.

- Q: What are the choices measured against? → A: The notes the regeneration replaces, in the same track and bars; without such notes, a plain regeneration.
- Q: What happens when a choice can't be reached? → A: The nearest result is offered and the preview says "not reached"; nothing is refused for it.
- Q: Which session does an action join when the current one is paused or was interrupted? → A: None; a new selection-edits session starts, so a paused session is never worked in.
- Q: Does an earlier approval still hold when the plan grows? → A: Creating an action approves the whole grown plan again, recorded as the person's decision; candidates still need their own approval.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Say what should differ when regenerating (Priority: P1)

A musician selects bars and chooses Regenerate. Beside the words they find three named choices: density (sparser, same,
denser), register (lower, same, higher) and contour (same, rising, falling, arch). They choose "denser" and "same
contour". The preview says what was asked and, for each alternative, what came out against the notes being replaced.

**Why this priority**: Today only the seed changes the result; the words are not used without a model.

**Independent Test**: Preview the same region with and without choices and compare onsets, average pitch and shape.

**Acceptance Scenarios**:

1. **Given** a selected melody, **When** the person previews Regenerate with denser and same contour, **Then** the alternative has more onsets than the replaced notes, follows their shape, and the preview shows both the request and the measured result.
2. **Given** the same region, **When** no choice is made, **Then** the result and the stored request are the same as before this feature.
3. **Given** a drum track, **When** register or contour is chosen, **Then** the preview says these do not apply to drums, and density still applies.
4. **Given** a locked track, a locked note or a chord that must not change, **When** steering is used, **Then** it is unchanged and the counts are reported honestly.
5. **Given** a connected model, **When** the person chooses that route, **Then** the choices are part of the request shown to the person and nothing is sent before Create.

---

### User Story 2 - Small edits do not take over the Create page (Priority: P1)

A full-song session runs on the Create page. The musician makes five small contextual edits. The Create page still shows
the full-song session, and the five edits are five tasks of one session named "Selection edits".

**Why this priority**: Today every small edit opens a session of its own, and the Create page's run controls follow the newest one.

**Independent Test**: Start a full-song session, create five contextual actions, and read the sessions and the Create page.

**Acceptance Scenarios**:

1. **Given** a running full-song session, **When** five contextual actions are created, **Then** there are two open sessions, the second has five tasks, and the run controls, run policy, variants and next step of the Create page are on the full-song session.
2. **Given** several actions wait for approval in the one session, **When** the person approves or rejects any of them, **Then** the decision applies to that one and the others keep waiting.
3. **Given** the selection-edits session is paused, interrupted, closed, on another branch or full, **When** a new action is created, **Then** a new selection-edits session starts and the old one is left as it is.
4. **Given** an older song whose edits each have a session, **When** it is opened, **Then** those sessions are still listed and do not take over the Create page.

---

### User Story 3 - Reasons and safety stay visible (Priority: P2)

A command that is not available says why, also in its tooltip, and creating candidates never changes the song.

**Why this priority**: Already delivered; it must stay.

**Independent Test**: The existing tests of MG-594 named in SC-004.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** the menu opens, **Then** the unavailable entry shows its reason in its text and its tooltip.
2. **Given** any contextual action, **When** candidates are created, **Then** the song and its newest version are exactly the same.

### Edge Cases

- The region holds no notes yet: density is measured against a plain regeneration; "same contour" and "same register" have nothing to follow, and the preview says so.
- Denser is asked but there is no room for more onsets on the sixteenth grid: as many as fit are written and the preview says "asked for denser, not reached".
- Steering is given with Revise: refused in words; Revise uses its typed edit.
- An interrupted variant job is continued later: it uses the same choices.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Regenerate and Vary MUST offer density (free, sparser, same, denser), register (free, lower, same, higher) and contour (free, same, rising, falling, arch) beside the words; free is the default and keeps today's result exactly.
- **FR-002**: On the offline route each choice MUST change the new notes: sparser gives at most 70 percent of the replaced onsets (at least one), same gives the same number, denser gives at least 130 percent, each when the region has room; register moves the average pitch lower, near (within 6 semitones) or higher; contour makes the top line follow the replaced line, rise, fall, or rise then fall.
- **FR-003**: A note whose pitch class steering changes MUST be in the sounding chord or in the scale at its place, and every steered note inside the part's playable range; tracks, notes, chords and bars that are locked, and notes outside the region, stay unchanged.
- **FR-004**: The preview MUST name the choices and, for every alternative with a change, the measured onsets, average pitch and contour against the replaced notes, and say when a choice was not reached or does not apply.
- **FR-005**: The choices MUST be part of the stored request, of the preview's fingerprint, of the stored variant job and of the outbound content of the connected-model route. A request without choices MUST be stored byte for byte as before.
- **FR-006**: Steering with Revise MUST be refused (`ctx.steering`) before anything is stored.
- **FR-007**: Contextual actions of one song and branch MUST be tasks of one open session named "Selection edits"; each action adds one task, and creating it after the preview is the person's approval of the grown plan.
- **FR-008**: A new selection-edits session MUST start when none is active on the branch or the current one has 100 tasks.
- **FR-009**: The Create page MUST choose the newest open session that is not made of contextual actions; only when there is none may it show a selection-edits session.
- **FR-010**: A menu entry that is not available MUST show its reason in its text and its tooltip.
- **FR-011**: Creating a contextual action MUST leave the song and the newest version of its branch unchanged. Nothing is sent before the person creates; an uncertain request is never sent again; there is no silent change of route.

### Key Entities

- **Steering**: the three choices of one request.
- **Selection-edits session**: the long-lived session that holds one task per contextual action.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a 4-bar melody and 5 seeds, denser, sparser, lower, higher, rising, falling and arch reach their goal in 100 percent of the previews, and "denser, same contour" keeps at least 75 percent of the shape (`backlog.r8_309.ac01`).
- **SC-002**: With no choice, the stored request and the result equal the earlier ones (`backlog.r8_309.ac01`, `core.contextual_actions`).
- **SC-003**: After 5 contextual actions beside a full-song session there are exactly 2 sessions, one with 5 tasks, and the session choice shared by the 4 parts of the Create page (run controls, run policy, variants, next step) is the full-song session (`backlog.r8_309.ac02`).
- **SC-004**: The reason of an unavailable entry and the unchanged song keep their existing proof: `tests/gui/test_context_ai_actions.cpp` (menusToolbarAndCreate) and `tests/core_standalone/contextual_actions_check.cpp`.

## Assumptions

- "Richer than a single temperature" means musical choices, not provider parameters; the seed stays.
- The shape of a line is the direction of its top notes over time. No claim is made about how it sounds.
- Regeneration on the command line and through the tool server is out of scope.
- Evidence logs: the batch gate of this id.
