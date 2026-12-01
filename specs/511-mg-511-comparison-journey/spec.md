# Feature Specification: MG-511 Comparison journey

**Feature Branch**: `worktree-agent-ac3a196cae6b5c601` (spec directory `511-mg-511-comparison-journey`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-511 Comparison journey: Compare, listen, revise, promote and resume after restart. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Exact candidate bytes, approvals and user preferences preserved. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: the phase gate of "Musical candidate comparison and audition" (MG-497..MG-511). autocreator.md section 1
(audition alternatives, close the application, return days later and continue), section 5 (all validated candidates,
decisions and the user's brief survive restart independently of transcripts; no automatic network on reopen) and
section 6 (accept/reject/revise, A/B audition, the person decides). It exercises, on one real song file, the merged
comparison features MG-497 (browser), MG-498 (note diff), MG-500 (A/B plan), MG-502 (metrics), MG-503 (annotations),
MG-504 (preferences), MG-505 (offline revision), MG-506 (ranking) and this agent's MG-507..MG-510.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Which of MG-497..MG-506 are available? → A: All ten were merged on main before this feature (`git merge main`
  2026-12-01, merge commit on this branch); the journey covers browse, note diff, A/B switch plan, metrics, annotations,
  preferences, offline revision and ranking. The side-by-side roll (MG-499) and loop region (MG-501) are GUI/transport
  features covered by their own tests and not repeated in the core journey.
- Q: How is "exact candidate bytes" demonstrated? → A: Before closing, every candidate record blob, patch blob and
  candidate version envelope is read raw (bytes) and hashed; after reopening (normal and read-only) the same reads return
  byte-identical data and `loadCandidate` verifies each.
- Q: How are "approvals" demonstrated? → A: The decision rows (kind, base, result, actor, rationale) and branch records are
  captured as text before closing and compared after reopening; the browser rows (status, base moved) are compared too.
- Q: Which "user preferences" are covered? → A: Annotation history, active preference choices and resets, preference
  summary, revision request views, ranking fingerprint (inputs hash), MG-509 rejection disposition and one saved view
  preference (MG-404) - all compared after reopening.
- Q: Should the comparison panels be placed in the Studio 2.0 shell and the A/B controller wired to the transport now? →
  A: Not required by this journey (verified at the workspace level on a real file); recorded as divergences for the lead
  per the coordinator's note, with the candidate decisions window reachable from Edit > Candidate decisions....

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare, listen, revise, decide (Priority: P1)

A musician has two candidates for the bass of the intro. They browse them, look at the note differences and the metrics
side by side, plan an A/B switch at the same musical position, annotate one, record which they prefer, ask for an offline
revision of the preferred one (a child candidate), rank the three, keep the preferred one as a named alternative, accept
part of the revision into the song, reject the other candidate (music kept) and export the alternative.

**Why this priority**: The phase's purpose is this end-to-end loop; each step exists separately but must compose on one
song without contradictions.

**Independent Test**: Run every step on one real song file with scripted (mock-labelled) candidates and no provider; each
step's output is checked against the stored records.

**Acceptance Scenarios**:

1. **Given** two stored candidates, **When** the musician compares them, **Then** the browser lists both as undecided, the
   note diff lists the added note of each, and the metric comparison has one column per candidate plus the reference.
2. **Given** the A/B plan, **Then** the switch lands on the same tick in both versions.
3. **Given** an offline revision request of the preferred candidate, **Then** a child candidate of the same task exists and
   the parent is unchanged.
4. **Given** the decisions (keep as alternative, partial acceptance, rejection), **Then** main changed only through the
   person's partial acceptance and the rejected candidate's music is still stored.

---

### User Story 2 - Resume after restart with everything intact (Priority: P1)

The musician closes the application and reopens the song later. Every candidate is byte-identical, every approval and
decision is still there, their annotations, preferences and view settings are as they left them, and nothing is sent
anywhere on reopen.

**Acceptance Scenarios**:

1. **Given** the song closed after the journey, **When** reopened, **Then** every candidate record, its patch and its
   candidate version load and hash to the same identities as before closing (exact bytes).
2. **Given** the reopened song, **Then** the decision history (promote decision, approve decision of the partial
   acceptance), the alternative and its origin, the rejection, the browser statuses and main's head are identical.
3. **Given** the reopened song, **Then** annotations (all versions), active preferences, the revision request and its
   child, the ranking fingerprint and the saved view preference are identical, and no provider attempt exists.
4. **Given** a second, read-only opening, **Then** all of the above read the same and every write is refused.

### Edge Cases

- A candidate whose base moved because of the partial acceptance: the browser marks the base as moved; it is not stale-
  deleted.
- Export after reopen produces a manifest naming the same version identities as before.
- The journey must hold with transcripts disabled (no raw text needed to resume).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The journey MUST compose the merged comparison features (browse, note diff, A/B plan, metrics, annotations,
  preferences, offline revision, ranking) and MG-507..MG-510 on one song file in one session.
- **FR-002**: Every musical change to main MUST be the person's compare-and-commit; assistants only propose.
- **FR-003**: After closing and reopening the song file, every candidate's stored bytes (record, patch, version) MUST be
  identical and verify.
- **FR-004**: After reopening, every approval and decision (promotion, partial acceptance, rejection), the alternative and
  its origin and main's head MUST be identical.
- **FR-005**: After reopening, the person's preferences (annotations with history, preference choices and resets,
  revision requests, ranking inputs, view preferences) MUST be identical.
- **FR-006**: Reopening MUST NOT contact any provider or create any attempt; read-only reopening MUST read the same and
  refuse writes.
- **FR-007**: Gaps between the journey and the studio (panels not yet placed in the Studio 2.0 shell, A/B audition not yet
  wired to the main transport) MUST be recorded as explicit divergences, not hidden.

### Non-functional Requirements

- **NFR-001**: No provider calls; candidates are scripted and labelled mock; no listening or human-evaluation claims (the
  A/B step is a logical plan check, the WAV is a synthetic preview).
- **NFR-002**: Evidence (red log, Release build, journey test, Qt-free core build, divergence notes) under
  `.autonomy/evidence/MG-511/`.

### Key Entities

- **Journey fingerprint**: the set of identities captured before closing (candidate record/patch/version hashes, decision
  rows, branch records, annotations, preferences, revision requests, ranking fingerprint, view preference, rejection fold,
  origin) compared after reopening.

### Non-goals

- New comparison features; placing the comparison panels in the shell or wiring A/B to the transport (recorded as
  divergences for the lead).
- Real audio playback, real provider revision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the fingerprint entries are identical after a normal reopen and after a read-only reopen.
- **SC-002**: 0 provider attempts exist after the journey and after reopening.
- **SC-003**: main changes exactly once during the journey (the partial acceptance), by the person.

## Assumptions

- MG-497..MG-506 are on main (merged before this feature); their APIs are used as merged.
- The journey is verified in a test on a real SQLite song file (closed and reopened), not through a GUI script.
