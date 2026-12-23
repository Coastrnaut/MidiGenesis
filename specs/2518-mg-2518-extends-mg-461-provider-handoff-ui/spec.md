# Feature Specification: Handed-off work launches on its approved route, and its first result says so (MG-2518)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2518-mg-2518-extends-mg-461-provider-handoff-ui`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2518 (R8-245; unit CX015-0116; covered codex-wave-010:95), a rule-8 addition to the passed MG-461
provider handoff UI, started under owner decisions 311 and 323. AC-1: completed-task preservation must hold on the
complete launching path, not only in the synthetic profile assertion (residual after MG-461). AC-2: the provenance of
the first result produced after a handoff names the new provider and the exact approved scope, and excludes the stale
route.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Where is the approval record kept? → A: As one append-only session event `orch.handoff.applied` (subject = the
  session), written after the last task moved; no new table or migration.
- Q: What does the scope fingerprint cover? → A: SHA-256 of the canonical JSON of the scope only (session, role, task
  keys requested, target profile and model, moved tasks with assignment version, base revision and context
  fingerprint, budget label); the approval id and time are outside it.
- Q: Which approval stamps a launched result? → A: The route always comes from the current assignment. The newest
  approval that lists the task stamps the result only when its recorded assignment version and profile equal the
  current ones; otherwise the result carries no handoff block. A caller that names an approval that does not match is
  refused as a stale route.
- Q: May the approval record name the old profile? → A: Yes, as audit history (`from_profile` per moved task); the
  result's provenance references the approval only by id and fingerprint and never copies the old profile.
- Q: Which callers use the launch step in this feature? → A: The core and the tests; the studio's session continuation
  switches to it in the GUI split; the studio CLI has no session continuation today and only reads approvals.

## Background

MG-461 lets the musician move the unfinished tasks of a role to another provider (or to offline work) after a context
preview. Its test proves that the stored assignment changes for the unfinished task and not for the done or running
ones. It never starts a task afterwards: there is no shared step that starts a session task on the route its current
assignment names, so nothing proves that a done task is never sent again when the session continues, that the next
request really goes to the new provider and not to the old one, or that the result it produces can be traced back to
the handoff the person approved. MG-1289 shows the pattern with a scripted runner that lives only in its test.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Continuing after a handoff never re-sends finished work (Priority: P1)

The musician hands the unfinished bass tasks to a local model and continues the session. The session starts every task
that is not finished on its assigned route through one launch step. The done task is never started again and nothing is
sent for it; the running task is left alone; the moved task is started on the new provider; the old provider receives
nothing.

**Why this priority**: AC-1; "no resending completed tasks" must hold on the path that actually sends, not only in the
stored assignment.

**Independent Test**: a planted session with one done, one running and one queued task of a role, a handoff of the role
to provider B (old route A), and scripted providers A and B that count sends; continuing the session starts only the
queued task, on B; A's count stays 0 and the done task has no new request.

**Acceptance Scenarios**:

1. **Given** a done task, **When** the session is continued after a handoff, **Then** the launch step refuses to start
   it (it is done; its result is kept and it is never sent again) and no request is created for it.
2. **Given** a running or waiting-for-review task, **When** the session is continued, **Then** it is not started again.
3. **Given** the moved task, **When** it is launched, **Then** exactly one request goes to the new provider and none to
   the old one.
4. **Given** a task with a request of unknown outcome, **When** launching is attempted, **Then** it is refused until the
   person decides that request, and nothing is sent.
5. **Given** a planted run in which the launch step reads the old route (the MG-461 behaviour without this feature),
   **When** the test runs, **Then** it fails (the old provider's count is real).

---

### User Story 2 - The first result after a handoff names its route and the approved scope (Priority: P1)

After the moved task's first result arrives, the musician opens its provenance. It names the new provider profile and
model, the handoff the person approved (its approval id and the exact scope: which session, role and tasks moved, to
which profile and model, from which base and context), and the task's assignment version. It does not name the old
provider as the route.

**Why this priority**: AC-2; without it a result cannot be traced to the person's decision, and a result produced on a
stale route would look the same as one produced on the approved route.

**Independent Test**: after the handoff of story 1, the stored candidate of the moved task carries the new profile,
the approval id, the assignment version and the approved scope hash, equal to the stored approval record, and no field
of its provenance names the old profile.

**Acceptance Scenarios**:

1. **Given** an applied handoff, **When** it is stored, **Then** one approval record holds the exact approved scope and
   its fingerprint, and the person can read it back.
2. **Given** the first result of a moved task, **When** its provenance is read, **Then** it names the new profile and
   model, the approval id, the assignment version and the scope fingerprint of that approval.
3. **Given** that provenance, **When** it is searched for the old profile, **Then** the old profile does not appear.
4. **Given** a task whose assignment changed again after the approval (another handoff or a reassignment), **When** it
   is launched under the earlier approval, **Then** the launch is refused as a stale route and nothing is sent.
5. **Given** a task launched without any handoff (its creation assignment), **When** its result is stored, **Then** its
   provenance is exactly as before this feature (no handoff block; older records keep their bytes).
6. **Given** a planted run in which the result is stored with the MG-461 provenance (no handoff stamp, or the route
   taken from the old profile), **When** the test runs, **Then** it fails.

### Edge Cases

- Handoff to offline: the launch starts the native engine; no provider is resolved, consent is not asked, and the
  result's provenance names `offline` with the approval.
- A target profile that the host cannot resolve to a configured provider: the launch is refused (provider not
  configured); there is no fallback to another provider or to offline.
- Consent for the new provider is withdrawn after the handoff: the launch rechecks consent before the first call and
  refuses without it; nothing is sent.
- A handoff applied partly (a failure mid-way, MG-461 rule): the approval record lists only the tasks that actually
  moved; tasks not moved keep their old route and launch under no approval.
- The budget is exhausted between handoff and launch: the existing budget refusal applies at send time; nothing is sent.
- Two handoffs of the same task: only the newest approval matches the current assignment; launching under the older
  one is refused as stale.
- Mock providers: results are labelled mock and never counted as a real model's results.
- A workspace written before this feature: tasks have no approval records; they launch on their assignment with the
  old provenance (old route).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST have one launch step that starts a session task on the route its current assignment
  names; every session continuation uses it instead of a private runner (the studio's continuation moves to it in the
  GUI split).
- **FR-002**: The launch step MUST refuse done tasks (never sent again), in-progress tasks (running, waiting for
  review), and tasks with a request or tool-loop turn of unknown outcome; a refusal sends nothing and creates no
  request.
- **FR-003**: The launch step MUST resolve the route only from the current assignment, through the host's provider
  configuration; a route the host cannot resolve is refused with no fallback and no provider switch.
- **FR-004**: The launch step MUST recheck consent for a provider route before the first call on that route and refuse
  without it; offline routes need no consent.
- **FR-005**: Applying a handoff MUST store one approval record per apply (event `orch.handoff.applied`): approval id, actor (the person), time,
  session, role, task keys requested, the target profile and model, for every moved task its id, new assignment
  version, previous profile, base revision and context fingerprint, the budget label, and a fingerprint of that scope
  (SHA-256 of its canonical JSON, approval id and time excluded).
- **FR-006**: The first and every later result of a task launched under an approval MUST carry in its provenance the
  route profile and model, the approval id, the assignment version and the approval's scope fingerprint.
- **FR-007**: The provenance route fields MUST name only the route actually used; the profile that the task had before
  the handoff MUST NOT appear in the result's provenance.
- **FR-008**: A launch that names an approval whose recorded assignment version or profile for that task differs from
  the current one MUST be refused as a stale route; nothing is sent. Without a named approval, the newest matching
  approval stamps the result and a non-matching one stamps nothing.
- **FR-009**: Stored fields added by this feature MUST be optional: tasks without an approval record launch on their
  assignment and their results carry the pre-feature provenance, byte for byte; MG-461 tests MUST pass unchanged.
- **FR-010**: Neither the approval record nor provenance may hold prompts, responses, credentials, account e-mail or
  paths; the context is referenced by its fingerprint only.
- **FR-011**: Tests MUST use scripted providers and planted workspaces only (zero outbound connections, 0 USD), and
  each acceptance test MUST include a planted case with the MG-461 behaviour (no launch step or old route read) that
  fails.
- **FR-012**: The approval record and a result's handoff provenance MUST be readable through the existing read-only
  studio CLI (`handoff show` prints the approval; candidate provenance output shows the handoff block); both send and
  change nothing.

### Key Entities

- **Handoff approval**: the person's applied handoff with its exact scope and scope fingerprint.
- **Launch**: one start of a session task on its current assignment's route; refused or started.
- **Handoff provenance**: optional block of a result's provenance: approval id, assignment version, scope fingerprint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted session, continuing after a handoff sends 0 requests for done and in-progress tasks and 0
  requests to the old provider, in 100% of runs.
- **SC-002**: The moved task's first result carries a handoff block equal to its approval record in 100% of runs, and
  the old profile appears 0 times in its provenance.
- **SC-003**: A launch under a superseded approval is refused in 100% of runs with 0 sends.
- **SC-004**: Results of tasks launched without a handoff are byte-identical to pre-feature records; all MG-461 tests
  pass unchanged.

## Traceability

- AC-1 → User Story 1, FR-001..FR-004, FR-011, SC-001 (test `backlog.r8_245.ac01`).
- AC-2 → User Story 2, FR-005..FR-008, FR-010..FR-012, SC-002, SC-003 (test `backlog.r8_245.ac02`).
- Old route → FR-009, SC-004.

## Assumptions

- The host supplies the mapping from a provider profile id to a configured provider (as the studio does today); the
  launch step never builds a provider or reads a credential itself.
- The role's work for a launched task (what it asks and how it turns the answer into a result) is the existing role
  job; the launch step owns only route, refusals, consent recheck and provenance stamping.
- The studio's handoff dialog showing the approval and the result's handoff provenance, and the studio's session
  continuation calling the launch step, are a GUI split for the studio window slot.
- Dependencies: MG-461 (pass), MG-494 resume router, MG-360 task assignment, MG-363 candidate store, MG-486 consent
  gate (host), MG-485 budget ledger.
