# Feature Specification: MG-466 Composer journey gate

**Feature Branch**: `worktree-agent-a417727c7a80cfd3a` (spec directory `466-mg-466-composer-journey-gate`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-466 Composer journey gate: Create full draft, review, switch provider, revise region,
close/reopen and export. Acceptance: Offline/mock end-to-end; real API and listening separately verified if authorized."

**Design basis**: autocreator.md section 7 (vertical slice: create workspace -> edit -> generate candidate -> persist ->
kill -> reopen -> audition -> approve -> export; "Gate from clean merged main ... real vs mock/human outcomes"), section 6
(provider per role, no silent fallback, resume without automatic network) and the composer features MG-447..MG-465 that
are merged into this branch.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. Owner
blockers recorded, not worked around: the real API check of the composer journey and listening are owner-pending.

- Q: Where does the journey run - core services or the studio window? → A: In the Studio 2.0 studio window attached to a
  real song workspace folder (so close/reopen is a real window close and reattach), driving the durable services the
  composer panels use; the window parts with panels (brief, offline fallback, cost and tokens, approvals) are checked
  through those panels.
- Q: What is the "switch provider" step? → A: The MG-461 provider handoff of a failed remote task to another provider
  profile with the consent check reported as succeeded (no request is sent), plus the MG-462 offline choice for a second
  failed task.
- Q: What is "revise region"? → A: An MG-453 region instruction saved on main for one track and section bars, then a
  scripted candidate for that region (MG-363 storage) approved by the person; the check compares notes outside the region.
- Q: What does "mock" cover? → A: No provider is constructed for requests at all; budget rows for the provider attempts
  are scripted ledger rows (a mock spend record). The gate asserts 0 provider audit rows (nothing was sent).
- Q: How is the report kept? → A: The test writes a JSON report (steps, fingerprint, mock statement, owner-pending real
  checks, divergences) to the build artifacts folder; the evidence folder keeps a copy.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The whole composer journey works offline and with mock providers (Priority: P1)

A musician writes a song brief, has a full-song draft made on a draft branch (native engines, offline), reviews it
(what changed against main, symbolic measures) and approves it into main; a role task that was assigned to a provider
fails and the musician switches the unfinished work to another provider (mock) and, for another task, continues offline;
they revise one region (a written instruction for bars of a section, then a candidate for that region that they approve);
they close the song, reopen it - everything is still there and nothing is sent on reopen - and export it as MIDI and as a
portable archive.

**Why this priority**: This is the gate.

**Independent Test**: One automated journey over a real song workspace file with scripted mock providers only; every
step checks its durable effect; after close/reopen the state fingerprint is identical; exports parse back.

**Acceptance Scenarios**:

1. **Given** a brief, **When** the draft is created, **Then** the brief is saved before the run, the draft is a full song
   (all planned sections and tracks) on a draft branch and main is unchanged until approval.
2. **Given** the draft, **When** the musician reviews and approves, **Then** main equals the draft and one approval
   decision is recorded.
3. **Given** a failed remote task, **When** the musician switches it to another provider with consent confirmed, **Then**
   the assignment changes and nothing is sent; a second failed task continues offline by an explicit choice.
4. **Given** a region instruction, **When** a candidate for that region is approved, **Then** only notes inside the region
   change.
5. **Given** the song is closed and reopened, **Then** main, branches, decisions, candidates, assignments, brief,
   instruction and budget view are identical, the resume overview lists nothing unresolved, and no provider call happens.
6. **Given** the reopened song, **When** exported, **Then** the MIDI file parses back to the main score's notes and the
   archive verifies.

---

### User Story 2 - Real-provider and listening checks are kept separate (Priority: P1)

The gate never claims that a real model or a person's listening was involved. Its report states that providers were
scripted mocks, that the real API check and listening are owner-pending, and lists any composer feature not exercised.

**Independent Test**: The report printed by the gate contains the mock statement, real checks marked pending, and zero
network requests.

### Edge Cases

- A composer feature that is not merged is listed as a divergence instead of being simulated.
- Approval prepared against a stale main is refused (covered by MG-375; re-checked here once).
- Export to an existing archive file name is refused (MG-353 rule).

## Requirements *(mandatory)*

- **FR-001**: The gate MUST run the six journey steps over one real song workspace file in order, each checking its
  durable effect.
- **FR-002**: Only offline engines and scripted mock providers MUST be used; the gate MUST assert zero real provider calls.
- **FR-003**: The close/reopen step MUST compare a fingerprint of main, branch heads, decisions, candidates, assignments,
  brief, region instruction and budget view before and after.
- **FR-004**: Reopening MUST NOT send anything (resume overview read-only; mock call counts unchanged).
- **FR-005**: Exports MUST be verified by parsing back (MIDI notes equal main's) and by archive verification.
- **FR-006**: The gate report MUST label mocks, state real API and listening as owner-pending, and list unexercised or
  unmerged composer features.
- **FR-007**: The gate MUST also drive the composer through the Studio 2.0 window for the parts that have panels
  (brief tab, approvals tab, offline fallback tab, cost tab), by keyboard-reachable controls.

## Success Criteria *(mandatory)*

- **SC-001**: 6/6 journey steps pass in one run.
- **SC-002**: Fingerprint identical across close/reopen (all compared fields).
- **SC-003**: 0 real provider calls; 0 calls on reopen.
- **SC-004**: Exported MIDI note count equals main's; archive verifies.

## Assumptions

- "Full draft" is the MG-375 offline full-song workflow (seven tracks, 160 bars).
- "Review" is the version diff plus approval of the final draft; the approval inbox panel is exercised in the window.
- Real API and listening checks are owner-pending and not run.

## Non-goals

- Real provider runs, listening tests, performance measurement.
