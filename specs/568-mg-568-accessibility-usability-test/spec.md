# Feature Specification: MG-568 Accessibility usability test

**Feature Branch**: `568-mg-568-accessibility-usability-test`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-568 Accessibility usability test: Run keyboard-only journey and owner Narrator walkthrough if available. Acceptance: Actual observations separated from automated tests, failures tracked."

**Dependency and divergence**: Depends on MG-567 (conservative sequencing predecessor; not yet recorded when this
feature started, disjoint files). Builds on the MG-315 evaluation protocol (W1, W3, W7, record form, forbidden
wording), the MG-540 Narrator and high-contrast scripts (NR1..NR5, HC1..HC3), the MG-541 accessibility gate and the
owner-run Axe.Windows scan recorded under MG-541. The MG-552 task success harness was not on main when this feature
started; nothing here depends on it.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. Owner blocker by design:
the Narrator, high-contrast, keyboard-only and FastPass observations (owner-only real validation).

- Q: Where is the failure register kept, and how does the test read it? → A: In `docs/round3/evaluation/keyboard-journey.md` as a Markdown table; the test parses the table from the source tree (path compiled in), so the register has one authority and the checker and test read the same rows.
- Q: How is the classic window's first song created without the Compose page? → A: Generate > Compose (Ctrl+G) opens the compose dialog; the journey confirms it with Enter. The Studio 2.0 shell uses the Compose page description and Ctrl+Enter (MG-539).
- Q: How are commands without a default key (for example View > Composer workbench) reached? → A: Through the command palette (Ctrl+K, type the command name, Enter), the documented keyboard path in both shells (MG-401); menu access keys are not used because offscreen menu pop-ups are not representative.
- Q: Does a failed step stop the journey? → A: No. Each step is a soft check; dependent steps report "blocked by <step>" as failed; the test verdict is computed at the end (pointer count, unregistered failures, stale open entries).
- Q: Where is the JSON step report written? → A: To the path in environment variable `MG_KEYBOARD_JOURNEY_REPORT` when set (the evidence run sets it under `.autonomy/evidence/MG-568/`); otherwise only to the test log.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The keyboard-only journey runs in both shells and reports every step (Priority: P1)

A maintainer (or the lead gate) runs one automated journey that does what MG-315 W7 asks without a mouse: describe and
create a first song, open the editor, move through the track list and the piano-roll note list, switch the active
track, play and stop, save, review an offline proposal (load plan, generate, select, compare, audition), try to reject
it, and open, search and close the keyboard reference. It runs in the classic window and in the Studio 2.0 shell. Every
step is recorded as passed or failed with what was observed, and the run ends with zero pointer events.

**Why this priority**: The acceptance asks for a keyboard-only journey whose failures are tracked; without the full
journey and a per-step record nothing can be tracked.

**Independent Test**: Run the journey test; it writes a step report (shell, step ID, result, detail) and its pointer
event count is 0 in both shells.

**Acceptance Scenarios**:

1. **Given** a fresh studio in either shell, **When** the journey runs, **Then** every step is attempted with key events only and the report lists each step with pass or fail and a detail text.
2. **Given** a step fails, **When** the run ends, **Then** the step stays in the report as failed (later steps still run where they do not depend on it) and the failure is compared with the failure register.
3. **Given** any pointer event reaches the application during the journey, **When** the run ends, **Then** the run fails.

---

### User Story 2 - Failures are tracked and cannot silently disappear or appear (Priority: P1)

Every failing step has an entry in a failure register with an ID, the shell, the step, what happens, the owner feature
that would fix it and its status. A new failure that is not in the register fails the test; a registered open failure
that now passes also fails the test, so the register is kept current.

**Why this priority**: "Failures tracked" is the acceptance; a register that drifts from reality tracks nothing.

**Independent Test**: The journey test compares its failed step IDs with the open register entries; the document
checker compares the register with the step catalogue.

**Acceptance Scenarios**:

1. **Given** a step fails that has no open register entry, **When** the test ends, **Then** it fails and names the step.
2. **Given** an open register entry whose step now passes, **When** the test ends, **Then** it fails and asks for the entry to be closed.
3. **Given** a register entry, **When** the checker runs, **Then** it requires ID, shell, step, observed behaviour, owner feature and status.

---

### User Story 3 - Owner observations are kept apart and stay pending until performed (Priority: P1)

The owner can later run the keyboard-only pass and the Narrator walkthrough (NR1..NR5), the high-contrast walkthrough
(HC1..HC3) and the FastPass tab-stop check, and record what they saw in a prepared record form. Until a record exists
these checks are labelled pending. Automated results (the journey test, the Axe.Windows scan) are labelled automated
and are never presented as owner or human observations.

**Why this priority**: The acceptance requires actual observations to be separated from automated tests.

**Independent Test**: The document checker requires each owner check to be pending (or to cite a valid record),
requires the evidence class next to every result, and rejects Narrator or human-result claims.

**Acceptance Scenarios**:

1. **Given** no owner record, **When** the checker runs, **Then** every owner check is pending.
2. **Given** a sentence that claims a Narrator or user observation, **When** the checker runs, **Then** it fails.

### Edge Cases

- A step depends on an earlier failed step (for example audition after a failed generate): it is reported as failed with "blocked by <step>", not skipped silently.
- A modal dialog opens during the journey (save dialog, keyboard reference): the journey handles it with keys only and returns focus.
- Offscreen platform: no window is shown on the owner's screen; offscreen key routing is a stated limitation.
- No audio device: playback is checked as the transport's playing state, not as sound.
- The approval inbox is not reachable from either window yet (MG-454 "not docked"): the reject step fails and is tracked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The journey MUST run in the classic window and in the Studio 2.0 shell, using key events only, and MUST count pointer events (mouse, wheel, tablet, touch) application-wide; the count MUST be 0 in both shells.
- **FR-002**: The step catalogue MUST cover: first song (describe or compose, create), open the editor, track list focus and active-track change, piano-roll note cursor and active-track switch, play and stop, save, workbench plan load, generate, select, compare, audition, reject, keyboard reference open, search, close with focus returned.
- **FR-003**: Each step MUST be recorded with shell, stable step ID, result (pass or fail) and a detail text; a step blocked by an earlier failure MUST be recorded as failed with the blocking step.
- **FR-004**: The test MUST write the step report as machine-readable JSON to the path in `MG_KEYBOARD_JOURNEY_REPORT` when set, and always print every step to the test log.
- **FR-009**: Commands without a default key MUST be reached through the command palette (Ctrl+K); first song creation uses the Compose page (Studio 2.0) or Generate > Compose, Ctrl+G (classic).
- **FR-005**: A failure register MUST list every failing step (ID, shell, step ID, observed behaviour, owner feature, status open or closed); the test MUST fail on an unregistered failure and on an open entry whose step passes.
- **FR-006**: A document MUST describe the journey, the step catalogue, the latest automated result (evidence class automated), the failure register, the owner checks (keyboard-only pass, NR1..NR5, HC1..HC3, FastPass tab stops) with status pending, and a record form for the owner keyboard-only and Narrator walkthrough that reuses the MG-315/MG-540 record rules.
- **FR-007**: A Python checker registered in CTest MUST validate the document: required sections, evidence class on every result row, owner checks pending unless a valid record is cited, the register's step IDs exist in the catalogue, and no forbidden claims; it MUST have a negative self-test.
- **FR-008**: No network object is created; no provider is contacted; product behaviour is unchanged by this feature.

### Key Entities

- **Journey step**: shell, step ID, journey reference (W1, W3, NR2, NR5), keys used, result, detail.
- **Failure register entry**: ID (KJ-F<n>), shell, step ID, observed behaviour, owner feature, status.
- **Owner check**: ID, what, how, evidence class owner-walkthrough, status pending or performed (record).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The journey attempts 100 % of catalogue steps in both shells with 0 pointer events.
- **SC-002**: 100 % of failing steps have an open register entry, and 0 open entries describe a passing step.
- **SC-003**: 0 owner or human results are reported without a record; every owner check reads pending.
- **SC-004**: The checker's negative self-test detects every planted defect class.

## Assumptions

- The journey runs on the offscreen platform like the other studio tests; this is automation, not a usability study, and says nothing about people.
- Reject is checked where a proposal is reviewed in each window (composer workbench); the approval inbox panel exists but is not docked, so reject is a tracked failure owned by MG-454.
- The owner Narrator walkthrough is owner-only real validation; no agent performs it. No human-participant study (owner decision OD-E1).
- The existing record locations and naming (`docs/round3/evaluation/records/`) are reused.
