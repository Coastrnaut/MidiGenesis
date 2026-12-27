# Feature Specification: Running work follows a network change (MG-4105)

**Feature Branch**: `fix/mg-4105-running-work-offline` (from 8c27d6d4e2, which holds MG-4071 and MG-4104)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4071's inventory, rows (b) and (d). (b) A composer session run already going keeps its provider for all its role and
tool turns when the person changes the network settings; nothing ends it. (d) An open Proof E run or a verb preview made earlier keeps
the Claude API verb route session that MG-4071 dropped; that session sends again on the next Send, because its cancel is cleared at
each send, and its provider judges requests by the network settings it was built with.

## Clarifications

### Session 2026-12-22

- Q: Should any network change end a running composer run, or only one that leaves its provider with other settings? → A: Only when the stored network settings now differ from those the run's provider was built with (FR-001, FR-002).
- Q: Which dropped connections are retired? → A: Retired is a Claude API connection that MG-4071 dropped, or that was replaced, because the network settings changed; one dropped for another reason behaves as today (FR-003). (Wording of reader ae11, 2026-12-23.)
- Q: Is the composer run's stopped request resent or offered again? → A: No; it ends as cancelled (uncertain, may be charged) and the person starts a new run (FR-001).

### Session 2026-12-23

Repair of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: How is a retired connection said without internal names? → A: As in the 2026-12-22 answer above, now worded by the
  reader; FR-003, FR-004 and Edge Cases speak of a Claude API connection, not of an internal route object or function.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A running composer session run ends when networking changes (Priority: P1)

A composer session run is going on a local model approved under Local only. The person chooses Offline in the Models panel. The run
ends at once: the request in flight is stopped, what already arrived (proposals stored so far) is kept, nothing is resent, and the
status says the network settings changed.

**Independent Test**: offscreen studio window, a scripted mock model that holds its answer until cancelled (no network at all);
start a composer session run on it, choose Offline, the run ends within 10 seconds with no further request to the mock.

**Acceptance Scenarios**:

1. **Given** a composer session run is going, **When** Offline is chosen in the Models panel, **Then** the run ends within 10 seconds,
   the mock sees no further request, and stored proposals stay.
2. **Given** a run is going, **When** a change leaves the network settings equal, **Then** the run goes on.
3. **Given** no run is going, **When** the network settings change, **Then** nothing happens (the next run reads the new settings).

---

### User Story 2 - A dropped Claude API verb route never sends again (Priority: P1)

The person made a verb preview (or has a Proof E run open) on the Claude API, then changes the network settings. MG-4071 drops the
kept route; the preview or run still holds it. Pressing Send is refused with a typed code that says the AI settings changed and to
prepare again; nothing is sent.

**Independent Test**: a route session over a scripted mock with a send counter: after it is retired, a send is refused
`route.api.retired`, the counter stays 0; before, a send goes.

**Acceptance Scenarios**:

1. **Given** a route session was dropped after a network change, **When** a kept transport sends through it, **Then** it is refused
   `route.api.retired` and nothing is sent.
2. **Given** the route is retired while a send runs, **Then** that send is cancelled and the next is refused.

### Edge Cases

- A network change written to the settings by another window (not this window's Models panel) does not end a running composer run;
  the next run and the next route read the new settings (MG-4071 FR-001). Named.
- A running factory batch on Claude Code is not ended here (its connections are made per batch); new batches and sends are refused by
  MG-4104. Named for a later id.
- A retired connection stays retired; the next click makes a new Claude API connection (MG-4071).
- Consent is unchanged by the cancel: a grant stays as it was and the next run asks exactly as today.
- A run on the AI song flow's own provider is not judged here: MG-4071 already cancels and drops that kept chain on a network
  change.

## Requirements *(mandatory)*

- **FR-001**: A change of the network settings in the Models panel MUST end a running composer session run whose provider was built
  with other network settings; what arrived is kept, nothing is resent.
- **FR-002**: Equal network settings MUST NOT end a run.
- **FR-003**: A retired Claude API connection (one that MG-4071 dropped, or that was replaced, because the network settings
  changed) MUST refuse every later send with `route.api.retired` (message: "the AI settings changed after this Claude API route
  was made; nothing was sent; prepare the change again").
- **FR-004**: A Claude API connection retired while it sends MUST cancel that send (no resend).
- **FR-005**: Checks use scripted mocks only, no key and no network; a planted fault (the retire not
  honoured; the run not ended) is caught.

## Success Criteria *(mandatory)*

- **SC-001**: A running composer run ends within 10 seconds of Offline, with 0 further requests.
- **SC-002**: Equal settings: the run is not ended (1 of 1).
- **SC-003**: A retired route refuses 1 of 1 sends with `route.api.retired`, 0 sends reach the provider.
- **SC-004**: Both planted faults are caught.

## Assumptions

- The Models panel's change signal is the one MG-4071 uses.
- Built and tested in a later batch (no local build now).
