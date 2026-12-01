# Feature Specification: MG-549 Render fallback

**Feature Branch**: `549-mg-549-render-fallback`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-549 Render fallback: Handle GPU context loss, unavailable acceleration, remote desktop and software rendering. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Raster fallback retains correct edits and accessibility. Preserve existing functionality and approved Round 3 decisions."

**Context**: MG-429 gave the layered roll a software (raster) path that is always available and an optional accelerated
(OpenGL) surface chosen by `decideBackend()` from a preference (off by default) and a probe: remote sessions, a missing
module or context, old OpenGL, software GL renderers (Auto) and an earlier context loss keep the software path, and a
lost context switches the roll back to software. Three gaps remain: (1) a remote session that starts while the studio
runs (the person connects through Remote Desktop) is not noticed - the probe is cached at start; (2) the switch is
silent - the person and assistive technology are not told why rendering changed; (3) nothing proves that a fallback in
the middle of work keeps the edit, the selection and the accessible note list correct.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults; no owner blocker.

- Q: How is a remote session that starts later detected? → A: While the accelerated surface is in use, the roll re-reads the remote-session state every 2 s (one system-metrics call, no GL work); when it becomes remote, the probe is refreshed and the decision recomputed (software, reason remote_session). Returning to a local session does not switch back automatically (the person can re-select the preference).
- Q: What does the person see on a fallback? → A: One polite alert through the studio's alert centre (status text and accessibility announcement): "Piano roll drawing switched to software rendering: <reason>. Editing is unchanged." Nothing modal; no alert when the preference is Off or nothing changed.
- Q: What must survive the switch? → A: An in-progress drag continues and its release commits exactly the same edit as without the switch; the selection, the active track, the viewport and the accessible note list stay the same; the next frame is drawn by the raster path.
- Q: Is real GPU, driver reset or remote-desktop validation in scope? → A: Not on this host (no owner-run RDP or GPU reset); context loss and the remote session are simulated through the existing probe/test hooks, labelled as simulated; real validation stays owner-pending.
- Q: Is there a new setting? → A: No; the MG-429 preference (Off/Auto/On) and the environment override remain.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Editing continues when the GPU drops out (Priority: P1)

The person drags a note with accelerated drawing on; the graphics context is lost in the middle. The roll switches to
software drawing, the drag continues and the release stores exactly the expected edit; the selection and the accessible
note list are unchanged; the person hears/sees one plain notice.

**Independent Test**: Accelerated path (injected probe) + drag in progress + simulated context loss + release: same
committed note position as a control run on the raster path; selection ids equal; accessible note list text equal.

### User Story 2 - Remote Desktop starts while the studio is open (Priority: P1)

With accelerated drawing in use, a remote session begins; within the next check the roll switches to software and says
why.

**Independent Test**: Injected remote-session reader flips to true; within 2 s (+ event loop) the path is software with
reason remote_session and one alert.

### User Story 3 - Unavailable acceleration is explained (Priority: P2)

When acceleration was requested but is unavailable (no module, no context, old GL, software renderer for Auto), the
roll uses software drawing and the reason text is available (status and accessible description).

### Edge Cases

- Context loss while already on software: nothing changes, no alert.
- Repeated losses: one alert per transition.
- Preference Off: no timer, no alert.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free `describeFallback(before, after)` MUST return a plain sentence for a transition from accelerated to software (with the reason), and nothing otherwise.
- **FR-002**: While the accelerated path is active, the roll MUST re-check the remote-session state every 2 s and fall back when it becomes remote.
- **FR-003**: A fallback MUST preserve an in-progress gesture, the selection, the active track, the viewport and the accessible note list; the edit committed by the release MUST equal the raster-path control.
- **FR-004**: The studio MUST post one polite alert per fallback through the alert centre (status text + announcement).
- **FR-005**: The roll's accessible description MUST include the current drawing path and reason.

### Non-functional requirements

- **NFR-001**: Decision and wording logic in mg_core; GUI only wires timers and signals.
- **NFR-002**: Simulated context loss and remote session are labelled simulated in evidence; real GPU/RDP checks owner-pending.
- **NFR-003**: MG-429 tests (accelerated path, pixel parity) stay green.

### Non-goals

- Automatic switch back to the accelerated path; GPU device-reset recovery of the GL surface; new settings UI.

## Success Criteria *(mandatory)*

- **SC-001**: 0 differences between the fallback run and the raster control in committed note position, selection and accessible note list.
- **SC-002**: Remote-session fallback within one check interval (2 s) plus event delivery in the test.
- **SC-003**: Exactly one alert per fallback transition; 0 alerts with preference Off.

## Assumptions

- The software path is always functional (MG-429), so fallback never blocks editing.
