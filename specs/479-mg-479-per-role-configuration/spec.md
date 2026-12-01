# Feature Specification: MG-479 Per-role configuration

**Feature Branch**: `479-mg-479-per-role-configuration`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-479 Per-role configuration: Select provider, model, task budget and optional role settings. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Validated role capability and explicit consent; no global default override surprise. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-478. The studio already has the 20 role profiles (some never consult
a provider), provider profiles that name one exact provider configuration without secrets (MG-483: kind, endpoint
origin, model), a per-user routing table (MG-484: default, per role, per task), the consent rule (MG-486), person-only
task reassignment (MG-360) and the curated per-role musical tool sets offered to providers (MG-361, propose-only).
What is missing is one place, per song, to choose for a single role which provider and model it uses, how much one of
its tasks may spend, and its optional settings (whether its curated tools are offered), with the role's capability
validated and consent confirmed before a provider that needs it is chosen. This feature adds a durable, versioned
per-song role configuration stored in the song workspace (profile reference and settings only, never a credential),
and an explicit "apply to unfinished tasks" step that goes through the existing person-only reassignment. Saving a
role's configuration changes nothing else: not the per-user default, not other roles, not any existing task.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: How does the song configuration relate to the per-user routing table? → A: It does not change it. The song configuration is applied only by the explicit apply step to one session's tasks (task assignments are what durable sessions use); the per-user routing table keeps routing everything it routed before.
- Q: How is "consent confirmed" captured without a dialog in the core? → A: The caller passes the person's explicit confirmation flag after showing the consent statement (the panel asks with a dialog); the core refuses without it when the consent rule requires consent and records {required, confirmed, at}. Apply rechecks the rule and needs confirmation again.
- Q: Where are configurations stored? → A: As append-only `role.config` events (subject = the workspace id, role in the payload, JSON `mg.role.config/1`) in the song workspace; the newest event per role is the current version; no migration.
- Q: Which loopback consent setting is used? → A: The caller's current consent policy (MG-486 setting); exempt by default.
- Q: Which path applies a configuration to tasks? → A: The MG-461 provider handoff (preview, consent gate for any provider target, session budget check, MG-494 reassignment), reused rather than duplicated; it was merged on main while this feature was specified.
- Q: What request budget means for offline? → A: Offline uses no provider requests; the budget is stored as 0 and tools off.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Give the bass specialist a local model (Priority: P1)

The musician chooses "Bass specialist", picks the configured local server profile (model shown), sets at most 2
provider requests and 1024 output tokens per task, turns on the role's curated tools, reads the preview ("Only Bass
specialist changes; other roles and the default stay offline; existing tasks keep their provider until you apply") and
saves. The configuration is stored with version 1 and survives reopening.

**Why this priority**: Core scope - select provider, model, task budget and optional settings.

**Independent Test**: Save a configuration, reopen the workspace, read it back identical with version 1, author
"user", and the other 19 roles still without a configuration.

**Acceptance Scenarios**:

1. **Given** a valid choice, **When** saved, **Then** version 1 is stored and the preview's statements are recorded.
2. **Given** an identical second save, **Then** nothing new is stored.

---

### User Story 2 - Capability is validated (Priority: P1)

Choosing a provider for a role that never consults providers is refused; a profile that is not configured on this
computer is refused; tools cannot be turned on for a role without curated tools, for offline or for a profile without
tool use; out-of-range budgets are refused, each with a reason in words.

**Why this priority**: Acceptance - validated role capability.

**Independent Test**: A table of invalid configurations each yields its specific refusal and stores nothing.

---

### User Story 3 - Explicit consent (Priority: P1)

Choosing a profile that sends music outside the process under the consent rule (Claude, a remote endpoint, or a local
server when loopback consent is required) shows what would leave the computer and requires the musician to confirm;
without confirmation nothing is stored. Offline and exempt local servers need no confirmation.

**Why this priority**: Acceptance - explicit consent.

**Independent Test**: Saving a Claude-profile configuration without confirmation is refused; with confirmation the
stored record says consent was confirmed by the person at that time.

---

### User Story 4 - No surprise for the global default (Priority: P1)

After saving, the per-user default and every other role are unchanged, and no existing task changes provider. Only the
explicit "apply to unfinished tasks" for one session reassigns that role's unfinished tasks (queued, ready, failed or
interrupted) through the person-only reassignment, listing exactly which tasks
change and which keep their provider (running, waiting, finished, uncertain).

**Why this priority**: Acceptance - no global default override surprise.

**Independent Test**: The routing table and all other roles' configurations are byte-identical before and after a save;
every task keeps its assignment until apply; apply changes exactly the previewed tasks.

### Edge Cases

- Read-only workspace: configurations are shown, saving and applying are refused.
- A stored configuration naming a profile later removed from this computer is shown as "not configured on this
  computer" and apply is refused until the person chooses again; nothing is substituted.
- Saving with an expected version that is no longer current (another window saved) is refused as stale.
- Agents and the system cannot save or apply.
- Offline target: the request budget is not used (stored as 0) and tools are off.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST store, per song and per role, a versioned role configuration: provider profile (offline or
  a profile id), the model of that profile, a task budget (provider requests per task 0..20, output tokens per request
  0 = role default or 256..32768), optional settings (curated tools offered: on/off), author, reason, consent record,
  time; never a credential, key, e-mail or path.
- **FR-002**: The system MUST validate role capability: role is one of the 20 profiles; roles that never consult a
  provider accept only offline; the profile must be configured on this computer; the model must be the profile's model;
  tools only for roles with a curated tool set and profiles that support tool use; budget ranges.
- **FR-003**: The system MUST decide with the existing consent rule whether a profile needs consent and MUST refuse to
  store such a configuration unless the person confirmed consent for it; the record MUST say whether consent was
  required and confirmed.
- **FR-004**: Saving MUST be the person's only, checked against the role's current version (stale refused), and an
  identical configuration MUST store nothing.
- **FR-005**: Saving MUST NOT change the per-user default or role routing, other roles' configurations, any task, any
  song version or any budget ledger record.
- **FR-006**: The preview MUST state, before saving: what changes (this role only), what stays (default and other roles,
  existing tasks), whether consent is needed and what would leave the computer, and every validation problem.
- **FR-007**: Applying to a session MUST go through the existing person-only provider handoff (MG-461, merged on main
  during this feature): its preview lists which of the role's tasks switch and which keep their provider with reasons,
  it rechecks consent for any provider target and the MG-485 session budget, and it reassigns through the MG-494
  switch; applying MUST also record the task request budget and refuse when the configuration is invalid on this
  computer (e.g. profile missing).
- **FR-008**: The panel MUST be keyboard operable with accessible names and state everything in words.

### Non-functional Requirements

- **NFR-001**: The configuration logic MUST be in the Qt-free core; nothing contacts a provider.

### Non-goals

- Editing provider profiles or credentials (MG-482/483 settings), changing the per-user routing table, per-task
  overrides (MG-484), session budgets (MG-485).

### Key Entities

- **Role configuration**: role, provider profile, model, task budget, settings, version, author, reason, consent record, time.
- **Change preview**: problems, consent requirement and statement, scope statements.
- **Apply report**: changed tasks, kept tasks with reasons.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of invalid configurations in the test table are refused with their specific reason and store nothing.
- **SC-002**: 0 configurations needing consent are stored without confirmation.
- **SC-003**: The per-user routing data, other roles' configurations and every task are identical before and after any save (0 differences).
- **SC-004**: Apply changes exactly the previewed tasks; 0 provider requests are made by saving or applying.

## Assumptions

- "Model" is chosen by choosing a provider profile (a profile is one exact provider and model); another model means
  another profile configured in provider settings.
- The task request budget is recorded on each applied task (existing call budget field) and is the limit runners read;
  the session and role spending limits stay in the MG-485 ledger.
- Durable storage uses existing workspace records (events with JSON payloads); no schema migration.
