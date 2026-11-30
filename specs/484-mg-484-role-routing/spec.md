# Feature Specification: MG-484 Role routing

**Feature Branch**: `484-mg-484-role-routing`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-484 Role routing: Select Claude, local Qwen or offline per role and override per task. Acceptance: Correct dispatch with recorded profile/model; unavailable choice fails safely."

**Dependency and divergence**: The predecessor MG-483 (provider profile IDs) is done in this branch, on top of MG-482. MG-481 is pending. All three are moved forward as P0 provider-pipeline prerequisites under autocreator.md section 7. The durable task DAG (MG-357+) does not exist yet. This feature therefore provides the routing table, the safe dispatcher and its records as Qt-free contracts. Durable task storage and the full routing UI come later (MG-485..MG-496, MG-357+).

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults. None of them is an owner approval.

- Q: Should an unavailable remote choice fall back to offline automatically? → A: No automatic fallback of any kind at dispatch. The dispatch fails with a reason, and the caller (the user, via the coordinator) decides whether to rerun that task offline or switch it. An offline fallback is not a remote fallback, but a silent fallback would hide that the chosen model was never used.
- Q: Where is the table persisted? → A: Per-user settings group `routing/` (JSON, version 1) until the workspace exists (MG-317+). It holds only role IDs, task IDs and `pp_` profile IDs.
- Q: Does a task override need the role to allow providers? → A: Yes. A provider target on an offline-only role is refused at every level (default, role, task). The default applies only to roles that may use a provider; offline-only roles always resolve offline.
- Q: Which model is sent? → A: The profile's model. Whatever model the request carried is replaced, and the record keeps both the requested (profile) model and the provider-reported model.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose a provider per role (Priority: P1)

A musician wants the harmony and melody specialists on Claude, the percussion specialist on the local Qwen server, and every other role offline (native algorithms). They assign each of the 20 existing roles to offline or to a configured provider profile (MG-483), with a default for unassigned roles. The default is offline.

**Why this priority**: Per-role provider choice is an approved Round 3 decision. Everything downstream (budget per role, progress map) depends on it.

**Independent Test**: Build a table with role assignments and a default, and resolve every role. Each resolves to its assigned target or, if unassigned, the default. Unknown role IDs are refused.

**Acceptance Scenarios**:

1. **Given** harmony_specialist → Claude profile and no assignment for bass_specialist, **When** both are resolved, **Then** harmony resolves to the Claude profile (source "role") and bass resolves to the default (offline, source "default").
2. **Given** a role that never consults a provider (for example `reviewer` or `coordinator`), **When** a provider profile is assigned to it, **Then** the assignment is refused with a typed error. Offline is always allowed.
3. **Given** an unknown role ID, **When** it is assigned, **Then** it is refused.

---

### User Story 2 - Override one task (Priority: P1)

For one specific task (for example a chorus melody), the musician overrides the role's choice, say to the local model or to offline. Only that task changes. The override takes precedence over the role assignment, which takes precedence over the default.

**Independent Test**: With a role assignment and a task override, the task resolves to the override (source "task"), and other tasks of the same role resolve to the role assignment.

---

### User Story 3 - Dispatch records what was really used, and an unavailable choice fails safely (Priority: P1)

When a role task is dispatched, the record states the role, the task, where the choice came from (task, role or default), the profile ID, the provider kind, the requested model and the model the provider reported. If the chosen profile is missing (not configured on this computer) or unavailable (not configured, consent declined, gate closed), the dispatch fails with a clear reason. It never falls back silently to another remote provider and never switches to another profile on its own. Offline routes are recorded as offline and send nothing.

**Independent Test**: Dispatch through mock providers keyed by profile. The mock for the chosen profile receives the request with the profile's model, and the record holds profile and model. With the chosen profile unavailable, no mock receives anything, the record shows the failure, and another available remote profile is not used.

**Acceptance Scenarios**:

1. **Given** a role routed to profile P (model M) and an available provider for P, **When** dispatched, **Then** only P's provider receives the request, the request's model is M, and the record holds P, kind, M and the reported model.
2. **Given** a role routed to P, P unavailable and another remote profile Q available, **When** dispatched, **Then** nothing is sent to any provider, and the record shows `routing.profile_unavailable` with P (not Q).
3. **Given** a role routed to a profile missing from the registry, **When** dispatched, **Then** nothing is sent and the failure message is the actionable missing-profile text (MG-483).
4. **Given** an offline route, **When** dispatched, **Then** nothing is sent and the record says offline (the caller runs the native algorithm).

---

### User Story 4 - Choices persist (Priority: P2)

The routing table survives a restart, stored in per-user settings as profile IDs and role IDs only (no secrets). The studio exposes the loaded table. Editing UI comes later; this feature wires only persistence and the window accessor.

### Edge Cases

- Task IDs: 1..128 characters `[A-Za-z0-9._:-]`; others are refused.
- Clearing a role or task assignment falls back to the next level.
- A table imported from JSON with an unknown role, a malformed profile ID or a provider-only route on an offline-only role is refused as a whole, never partially applied.
- At most 1024 task overrides (`routing.too_many`).
- The provider returns a different model than requested: both are recorded, and the response is not rejected (the adapter already labels it).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free routing table MUST hold a default target, per-role targets for the 20 built-in role profiles and per-task overrides. A target is offline or a provider profile ID.
- **FR-002**: Resolution precedence MUST be task override > role > default, and MUST report the source.
- **FR-003**: Roles whose profile says they never use a provider MUST accept only offline.
- **FR-004**: Dispatch MUST resolve the profile from the MG-483 registry, check availability, set the request model to the profile's model, send to exactly the provider for that profile, and record role, task, source, profile ID, kind, requested model, reported model, provider name, mock flag, outcome and failure code.
- **FR-005**: A missing or unavailable profile MUST fail with `routing.profile_missing` or `routing.profile_unavailable`. Nothing is sent, and no other provider is substituted.
- **FR-006**: Offline routes MUST send nothing and be recorded as offline.
- **FR-007**: The table MUST round-trip through JSON (role and profile IDs only) and be persisted in per-user settings by the Qt layer. The main window MUST load and expose it.
- **FR-008**: The core contracts MUST NOT construct or reach a network provider themselves. Providers are supplied by the caller (from the MG-482 factory).

### Key Entities

- **RouteTarget**: offline, or a profile ID.
- **RoutingTable**: default, role → target, task → target.
- **RouteDecision**: source, target, the resolved profile (if any), failure.
- **DispatchRecord**: what was used, for provenance.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of dispatches in the tests send to exactly the provider of the resolved profile, with that profile's model, and record it.
- **SC-002**: 0 requests are sent in every unavailable, missing or offline scenario, and 0 substitutions happen.
- **SC-003**: All 20 built-in roles can be resolved, and the offline-only roles refuse provider routes.
- **SC-004**: The routing table survives a restart without secrets in settings.

## Assumptions

- "Available" is decided by the caller (configured, gate open, consent obtainable). The core receives an availability function and never probes a network.
- The coordinator's existing single-provider dispatch is not rewired here. That is the task-DAG work (MG-357+), which will call the dispatcher. This feature delivers and tests the dispatcher.
- No editing UI is added in this feature, so there is no keyboard or accessibility impact. The score, locks and revisions are untouched.
