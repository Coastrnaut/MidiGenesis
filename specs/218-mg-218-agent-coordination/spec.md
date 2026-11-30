# Feature Specification: MG-218 Agent coordination

**Feature Branch**: `worktree-agent-ac14d72a933857341` (spec directory `218-mg-218-agent-coordination`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-218 Agent coordination: Define 20 meaningful role profiles including reviewer, rhythmic analyst, harmonic analyst and mix/texture reviewer; sequential default, bounded parallel optional. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Role contracts, deterministic merge rules and conflicting proposal tests. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline by default, deterministic, bounded).

- Q: Which roles can the coordinator run, and what does each produce in a session? → A: plan: `lead_composer` (plan revision from the brief); analysis: `harmonic_analyst` (theorist + harmony reviews), `rhythmic_analyst` (rhythm + percussion reviews), `mix_texture_reviewer` (orchestration + bass reviews) — findings only; proposal: `music_theorist` (revise_chord proposal from its review), `transition_specialist` (bridge of the first boundary with a finding, best candidate); critique: `independent_critic` (findings); revision: `revision_specialist` (patches for the critic's findings); review: `reviewer` (the merge). Default session order: harmonic_analyst, rhythmic_analyst, mix_texture_reviewer, music_theorist, transition_specialist, independent_critic, revision_specialist, reviewer (lead_composer prepended when a brief is given). Other registered roles stay callable directly and are listed as not runnable by the coordinator.
- Q: What exactly is a footprint and when do two proposals overlap? → A: from a private dry run and an MGL diff against the base: one cell per (track, 1-based bar) for every added/removed/modified note, `track:<name>` for track property changes (overlaps every cell of that track), `chord@<bar>` for changed chords, `plan:<pointer>` for changed plan paths of a transaction; plan revisions and reverts are whole-score. Two footprints overlap when either is whole-score or they share a cell, a chord bar, a plan pointer, or one has the whole track of the other's cell.
- Q: What are the budget defaults and ranges? → A: maxSteps 16 (1..32), provider calls per role 1 (0..4), per session 4 (0..32), output tokens per session 8192 (0..65536), proposals per role 4 (1..8), per session 16 (1..32), findings per session 256 (1..1024); a role is given min(per-role, remaining session calls) and runs offline at 0; once session output tokens are spent, later roles run offline.
- Q: How is the run log bounded and kept free of secrets? → A: at most 512 entries (one final "log truncated (n dropped)" marker); each message cut to 300 bytes; messages failing the MG-203 minimization check (path-like or secret-like text) are replaced with "[redacted]"; entries carry no prompts, no answers and no provider credentials; offline logs are deterministic (no timestamps).
- Q: How does re-staging after an approval work? → A: `refresh()` looks at every session proposal whose pending change is still pending but based on an older sequence: transactions whose footprint does not overlap the diff between their base snapshot and the current snapshot are rejected in the state ("superseded") and staged again with the same operations on the current score (new pending id, logged "restaged"); overlapping ones and plan revisions are rejected and logged "withdrawn: overlaps approved change" or "withdrawn: plan revision is not rebased". The coordinator never approves.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Twenty documented role contracts (Priority: P1)

The producer opens the list of composer roles and sees 20 distinct roles. Each role states what it is responsible
for, what it reads (its inputs), what it produces (its outputs), the stage of a session it belongs to and its limits
(what it never does, its budget). Among them are a reviewer, a rhythmic analyst, a harmonic analyst and a mix/texture
reviewer. Every role is backed by an existing analysis or generation capability; none is an empty placeholder.

**Why this priority**: The scope names "20 meaningful role profiles" and the acceptance names "role contracts".

**Independent Test**: the registered roles number at least 20, have unique valid ids, and each has a title, at least
one responsibility, input, output and limit and a known stage; the four named roles exist; every role the
coordinator can run is registered.

**Acceptance Scenarios**:

1. **Given** the role registry, **When** it is listed, **Then** it has at least 20 entries including `reviewer`, `rhythmic_analyst`, `harmonic_analyst` and `mix_texture_reviewer`, each with non-empty responsibilities, inputs, outputs and limits.
2. **Given** an analysis-only role (analyst, reviewer, critic), **Then** its contract says it proposes no change.

---

### User Story 2 - A coordinated session with user approval (Priority: P1)

The producer starts a session on the current composition (optionally from a brief). The coordinator runs the roles in
a fixed, documented order: the lead composer (only with a brief), the analysts, the proposing specialists, the
independent critic, the revision specialist and finally the reviewer, which merges the proposals. Each proposal that
survives the merge is staged in the shared composition state; nothing reaches the score until the user approves it.
A brief-driven plan is staged first and the session waits for the user's decision before analysing the new score.

**Why this priority**: The scope is coordinating the roles; user approval of every change is a project rule.

**Independent Test**: after a session, the score is unchanged, every merged proposal is pending in the state with its
role as author, and the run log lists the roles in the documented order; the same inputs give the same log, findings,
proposals and decisions.

**Acceptance Scenarios**:

1. **Given** a brief, **When** the session runs, **Then** only the lead composer's plan is staged and the session reports that it awaits approval; after the user approves (or rejects) it, the next run continues with the analysts on the then-current score.
2. **Given** the same state, configuration and seed, **When** two sessions run, **Then** their run logs, findings, proposals and decisions are identical.
3. **Given** optional bounded parallel analysis (2..4 workers), **Then** the outcome equals the sequential run.

---

### User Story 3 - Deterministic merge of conflicting proposals (Priority: P1)

Two roles propose changes to the same bars of the same track. The reviewer applies documented merge rules in a fixed
order: an invalid proposal (failing its dry run or the lock invariant) is rejected with the reason; a proposal whose
footprint (tracks x bars, chords, whole-score plan changes) overlaps an earlier kept proposal is deferred as a conflict
naming the earlier proposal and the overlapping cells ("first wins"); everything else is kept and staged. When the user
approves one change, the others staged on the older score are refused by the state as stale; the coordinator re-stages
those whose footprint the approved change did not touch and withdraws the rest with the reason.

**Why this priority**: The acceptance names "deterministic merge rules and conflicting proposal tests".

**Independent Test**: two crafted transactions regenerating the same track and bars from different roles: the earlier
one (stage order, then submission order) is kept, the later one is a conflict naming the cells; a proposal on another
track is kept; swapping submission order inside one stage swaps the winner deterministically; after approving one
change a non-overlapping stale one is re-staged and an overlapping one is withdrawn.

**Acceptance Scenarios**:

1. **Given** overlapping proposals, **Then** exactly one is staged and the other is reported as a conflict with the overlapping track and bar cells.
2. **Given** a proposal that would change a locked note, **Then** it is rejected and never staged.
3. **Given** a stale proposal after an approval, **When** the coordinator refreshes, **Then** a non-overlapping proposal is staged again on the current score (still awaiting approval) and an overlapping one is withdrawn.

---

### User Story 4 - Budgets, cancellation and an auditable run log (Priority: P2)

The producer limits a session: role steps per session, provider calls per role and per session, output tokens per
session and proposals per role and per session. Roles beyond the step budget are skipped and logged; once the provider
budget is spent the remaining roles run offline; proposals over the limit are dropped and logged. The producer can
cancel; the coordinator stops before the next role. The run log records each role start, finding counts, proposals,
merge decisions, staging, budget events and the final status; it is bounded in entries and entry size and never
contains secrets or file paths.

**Why this priority**: Budgets and auditability make autonomous coordination safe; required by the provider policy.

**Independent Test**: a step budget of 2 runs exactly two roles and reports budget exhaustion; a zero provider budget
makes a mock provider receive no request; cancelling before the run stages nothing; a log of a long session stays
within its entry bound and every entry within its size bound; injected secret-like text is redacted.

**Acceptance Scenarios**:

1. **Given** a provider call budget of 1 per session and a mock provider, **Then** at most one request reaches the provider and every later role runs offline (logged).
2. **Given** cancellation, **Then** the status is `cancelled` and no further role runs.

### Edge Cases

- Empty score (no notes): analysts report their own errors as log entries; the session completes with no proposals.
- No brief and no lead composer step: the session starts with the analysts.
- A role reports an error (e.g. no drums for the percussion check inside the rhythmic analyst): logged, the session continues.
- Plan revisions and reverts have a whole-score footprint and conflict with every other proposal.
- The state's pending limit is reached: the proposal is reported as not staged with the state's error.
- A configured role id that is unknown or not runnable: the session refuses to start (`orch.coord.bad_config`).
- Budget values out of range (negative, zero steps, more than 32 steps): `orch.coord.bad_config`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The role registry MUST hold at least 20 distinct role profiles, each with id, title, stage, responsibilities, inputs, outputs and limits, and flags for proposing changes and optional provider use; it MUST include `reviewer`, `rhythmic_analyst`, `harmonic_analyst`, `mix_texture_reviewer` and `coordinator`.
- **FR-002**: The coordinator MUST run configured roles in the documented stage order (plan, analysis, proposal, critique, revision, review), roles within a stage in configuration order, and MUST refuse unknown or non-runnable roles.
- **FR-003**: Every proposal MUST carry its role as author, its rationale and a footprint computed from a private dry run; the coordinator MUST NOT approve, and the score MUST change only through user approval in the shared state.
- **FR-004**: Merge rules MUST be deterministic: order by stage, then role order, then submission order; reject invalid proposals; defer proposals overlapping an earlier kept footprint (first wins) with the overlapping cells; stage the rest.
- **FR-005**: After an approval the coordinator MUST re-stage stale session proposals whose footprint does not overlap changes made since their base, and withdraw the others with the reason; plan revisions are never re-staged.
- **FR-006**: Budgets MUST bound role steps (1..32), provider calls per role and per session, output tokens per session, proposals per role and per session and findings per session; exhausted budgets are logged.
- **FR-007**: Cancellation MUST be honoured before every role step and be safe from another thread.
- **FR-008**: The run log MUST be bounded (entries and bytes per entry), deterministic for offline runs, and redact secret-like and path-like text.
- **FR-009**: Optional bounded parallel analysis (1..4 workers) MUST run analysis roles offline on the same snapshot and produce the same outcome as the sequential run.
- **FR-010**: With a brief, the plan stage MUST stage only the lead composer's plan and wait for the user's decision before later stages run.

### Key Entities

- **Role profile / contract**: id, title, stage, responsibilities, inputs, outputs, limits, proposes changes, may use provider.
- **Session configuration**: roles, optional brief, budgets, parallel workers, seed, provider and model.
- **Session finding**: role, code, severity, bars, tracks, text.
- **Session proposal**: id, role, stage, change request, footprint, merge decision, pending id, status.
- **Run log entry**: sequence, role, stage, event, message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 20 or more role profiles, each with all contract fields filled (100%).
- **SC-002**: In conflict tests, exactly one of two overlapping proposals is staged in 100% of runs, and the winner follows the documented order.
- **SC-003**: No session changes the score without an approval (score revision unchanged after every session in tests).
- **SC-004**: Two identical offline sessions produce byte-identical run logs; sequential and parallel analysis produce identical outcomes.
- **SC-005**: Provider requests never exceed the configured call budget; the run log never exceeds its entry bound.

## Assumptions

- Autonomous run: decisions are documented reversible defaults, not owner approvals.
- Roles are the existing MG-203..MG-217 capabilities; the five new profiles are backed by them (harmonic analyst: theorist + harmony reviews; rhythmic analyst: rhythm + percussion reviews; mix/texture reviewer: orchestration + bass reviews; reviewer: the merge; coordinator: the sequencing).
- Offline and deterministic by default; provider use is optional, per role and bounded.
- Non-goals: autonomous approval, unbounded loops (MG-219), context compression (MG-220), the studio panel (MG-221).
