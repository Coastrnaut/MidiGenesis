# Feature Specification: MG-221 Composer session UI

**Feature Branch**: `worktree-agent-ac14d72a933857341` (spec directory `221-mg-221-composer-session-ui`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-221 Composer session UI: Show plan, agent decisions, tool calls, proposed edits, costs, cancellation and accept/reject. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Qt journey covers offline and mock remote workflow. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offscreen tests, mock provider only; no real provider is contacted).

- Q: Where does a session's project come from? → A: "Start from MGL plan" compiles the MGL plan panel's text (fresh compile, seed of the plan); "Start from brief" uses a one-section seed plan (pad track, 4 bars) as base and the lead composer's plan revision replaces it after approval. The studio composition is replaced by the state's score on every approval (one undo step "Composer session: approve sN (role)").
- Q: What controls and columns does the panel have? → A: brief (genre: "lead composer chooses" + catalog genre ids; duration 10..1200 s, default 60; seed 1..1000000), budgets (role steps 1..32, default 16; provider calls per session 0..32, default 4), "Use the selected provider" (unticked), buttons Start from brief, Start from MGL plan, Cancel, Approve, Reject; plan label; proposals table (Id, Role, Stage, Decision, Status, Pending, Bars and tracks, Summary/reason); findings table (Id, Role, Code, Severity, Bars, Tracks, Finding); budget line; run log; status line.
- Q: How does the session run without blocking the studio? → A: each run is one background task over the Qt-free coordinator; buttons that start or decide are disabled while it runs; Cancel sets the coordinator's thread-safe flag; the panel waits for a running task on destruction.
- Q: How is consent handled? → A: the studio's supplier returns the provider for the Models selection (Claude via the MG-172 configuration, approved local endpoint) or a reason; when the provider requires consent and no grant exists, the consent prompter is called (default: the MG-171 dialog; tests inject a prompter, so no dialog appears); None -> offline; Session/Persistent -> grant recorded and the provider is wrapped by the MG-171 consent gate.
- Q: What does cancel do while the plan awaits approval? → A: the coordinator's cancellation is checked before the awaiting-approval check, so a cancelled session ends `cancelled` without further roles; the staged plan stays in the state and can still be decided (no further run follows).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline composer session in the studio (Priority: P1)

The producer opens the "Composer session" panel in the studio and starts a session, either from a short brief (genre,
duration, seed) or from the current MGL plan. The session runs in the background with no network use. The panel shows:

- the plan: the role order and the session status;
- every finding, with its role, code, severity, bars and tracks;
- every proposed change, with its role, stage, merge decision, status, pending id, footprint (bars and tracks) and
  summary;
- the run log, which records role steps, decisions and provider calls;
- the budget usage: steps, provider calls, output tokens and proposals.

The producer approves or rejects each staged change. Each approval goes through the composition state and updates the
studio composition as one undoable step. With a brief, the lead composer's plan must be approved or rejected first,
and the session then continues by itself.

**Why this priority**: The scope is showing the plan, decisions, proposed edits, costs and accept/reject. The
acceptance names the offline journey.

**Independent Test**: an offscreen journey that is never shown on screen:

1. start from the MGL plan;
2. wait until the session completes;
3. check that the tables match the session (rows, bars column, log);
4. approve a staged change: the state advances one step, the document equals the state's score and undo is available;
5. the remaining changes are re-staged or withdrawn, and approving a change that is not awaiting approval is refused.

A brief journey stages only the plan, then continues after approval.

**Acceptance Scenarios**:

1. **Given** a brief, **When** the session starts, **Then** only the lead plan awaits approval; approving it runs the remaining roles.
2. **Given** a staged change, **When** the producer rejects it, **Then** the composition is unchanged and the change is marked rejected.

---

### User Story 2 - Mock remote workflow with consent (Priority: P1)

The producer ticks "Use the selected provider". The panel then uses a provider only after these checks:

- **Provider available**: otherwise the session runs offline and says why.
- **Consent**: a provider that requires consent is used only after an MG-171 grant. Without a grant, the panel asks
  through the consent prompt.
- **Consent denied**: the session runs offline, nothing is sent, and the panel says so.
- **Consent granted**: provider calls are bounded by the session call budget, shown in the budget line and labelled as
  mock when the provider is a mock.

**Why this priority**: The acceptance names the mock remote workflow; provider use requires consent (project rule).

**Independent Test**: with a mock remote provider and a temporary consent store:

- consent denied: the mock receives zero requests and the panel shows offline mode;
- consent granted: the mock receives between 1 and the call budget requests, usage equals the count, and the log says
  "protocol test, not a real model";
- provider unavailable: the session runs offline.

**Acceptance Scenarios**:

1. **Given** the provider box unticked (the default), **Then** no provider is consulted.

---

### User Story 3 - Cancellation and accessibility (Priority: P2)

The producer cancels a running session, or one that awaits plan approval. No further role runs, and staged changes
stay decidable. Every control has an accessible name, and the panel is reachable as a studio dock.

**Why this priority**: The scope names cancellation; accessible names are a project requirement.

**Independent Test**:

- cancel while the plan awaits approval: the status is cancelled and no analyst ran;
- every button, combo box, spin box, table, log view and label has an accessible name;
- the studio window, constructed but never shown, has a "Composer session" dock with an accessible name.

### Edge Cases

- **Start from plan without a plan**: refused with a reason; nothing starts.
- **Invalid plan**: refused with the first diagnostic.
- **Starting while a session runs**: refused.
- **Approving after a concurrent change**: the state refuses the approval as stale, the panel shows the refusal, and
  the coordinator re-stages or withdraws the change.
- **Revoked consent**: the consent gate stops further requests (MG-171).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The panel MUST start a session from a brief or from the current MGL plan, and run it off the GUI thread.
- **FR-002**: The panel MUST show these after every run and decision:
  - the plan and role order;
  - the findings with bars and tracks;
  - the proposals with their decision, status, pending id and footprint;
  - the run log;
  - the budget usage.
- **FR-003**: Approval and rejection MUST go through the MG-202 state. An approved change MUST update the studio
  composition as one undo step, and the coordinator MUST refresh (re-stage or withdraw) afterwards.
- **FR-004**: The panel MUST be offline by default. A provider MUST be used only when ticked, available and, if it
  requires consent, granted (MG-171). Otherwise the session runs offline, and the panel shows the mode.
- **FR-005**: Cancel MUST stop the session before the next role, including while the plan awaits approval.
- **FR-006**: Every interactive and informational control MUST have an accessible name. Tests MUST run offscreen and
  never show windows or dialogs.

### Key Entities

- **Composer session panel**: controls, the session state and the coordinator, the provider access and consent.
- **Provider access**: provider, consent request, unavailability reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both the offline journeys (plan and brief) and the mock remote journeys (consent denied and granted)
  pass offscreen.
- **SC-002**: The provider receives zero requests in every journey where consent is not granted.
- **SC-003**: 100% of the panel's controls have accessible names.
- **SC-004**: Each approval creates exactly one undo step and advances the state by one sequence.

## Assumptions

- This is an autonomous run: decisions are documented reversible defaults, not owner approvals.
- The session works on its own MGL project, compiled from the plan text or from a small seed plan for briefs. Approved
  changes replace the studio composition as one undo step.
- The studio supplies the provider from the Models panel selection:
  - Claude goes through the MG-171 consent dialog;
  - an approved local endpoint needs no consent.
- Non-goals: editing proposals in the panel, and running critique iteration (MG-219) from the panel.
