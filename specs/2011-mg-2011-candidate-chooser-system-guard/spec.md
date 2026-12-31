# Feature Specification: A rejected candidate cannot be promoted (MG-2011, CAP-0436)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2011 "candidate chooser, system: guard". AC-1: a rejected output cannot be promoted: promote on a rejected candidate returns a refusal and leaves main unchanged. Test `backlog.cap_0436.ac01_refuse_promotion_disabled_rejected_o`; planted fault: a rejected candidate is promoted.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: Which actions count as "promote"? → A: Promotion of a saved candidate version into a branch: staging it and accepting it (these are the only steps that change main). Keeping a rejected candidate as a named alternative stays allowed, as the passed MG-509 contract defines (it never changes main); refusing that too would change a gated contract and needs an owner ruling. Approving a task candidate in the approval inbox is a different action with its own final reject decision and is not changed here.
- Q: What does the refusal say? → A: One code for both steps, and the message "version <id> was rejected; reinstate it before promoting it".
- Q: Should staging a rejected candidate return a preview with a warning instead? → A: No; staging is refused too, so no merge is ever offered for a rejected candidate.

### Session 2026-12-23

- Q: Which code and message does the refusal give (independent reader aa4d)? → A: `ws.promote.rejected` with the message
  "version <id> was rejected; reinstate it before promoting it".
- Q: Does the guard contact any provider (independent reader aa4d)? → A: No: the guard runs offline, with no provider or
  network call.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Promotion of a rejected candidate is refused (Priority: P1)

The person rejected a candidate (the rejection keeps its material, and can be withdrawn). Later a promotion of that same candidate is asked for, by a stale screen, a CLI call, a script or the person by mistake. Today promotion into a branch does not look at the rejection and succeeds. With this feature the system refuses every promotion of a candidate into a branch (staging it and accepting it) whose current disposition is rejected, says why and how to withdraw the rejection, and nothing changes: main, every branch and the history stay exactly as they were.

**Why this priority**: it is the whole capability; a rejected output reaching the song breaks the person's decision.

**Independent Test**: reject a candidate, then try both promotion steps (stage a merge into main; accept a promotion staged before the rejection); each returns the rejection refusal; main's version token and every branch record are unchanged and no record was added. Reinstate the candidate and promote again: it succeeds.

**Acceptance Scenarios**:

1. **Given** a rejected candidate, **When** it is kept as a named alternative, **Then** it is kept as today (MG-509: the rejection stays; main is not touched).
2. **Given** a rejected candidate, **When** its promotion into main is staged, **Then** the refusal is returned before any merge is offered.
3. **Given** a promotion staged before the rejection, **When** the person accepts it after the rejection, **Then** the acceptance is refused and main is unchanged.
4. **Given** a rejected then reinstated candidate, **When** it is promoted, **Then** it succeeds as today.
5. **Given** the planted fault that skips the guard, **When** the test runs, **Then** a rejected candidate is promoted and the test fails.

### Edge Cases

- Rejection and promotion race: the check is made inside the same save as the promotion, so a rejection saved first always wins.
- A candidate never rejected, or reinstated: unchanged behaviour.
- Read-only workspace: the existing read-only refusal comes first; nothing is stored.
- Older projects with no rejection records: no candidate counts as rejected; they replay unchanged.
- Merging another alternative branch that is not a candidate promotion is not affected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both promotion steps into a branch (stage a promotion, accept a staged promotion) MUST refuse a candidate whose current disposition is rejected with `ws.promote.rejected` and the message "version <id> was rejected; reinstate it before promoting it".
- **FR-002**: On accept, the disposition MUST be read in the same save as the promotion, so no rejection saved earlier can be bypassed.
- **FR-003**: A refusal MUST store nothing: main, all branches, decisions, records and names are unchanged.
- **FR-004**: The check MUST not depend on who asks (person, CLI, MCP, script or system); refusals of non-person callers that exist today stay first.
- **FR-005**: Reinstated and never-rejected candidates MUST promote exactly as today.

### Key Entities

- **Disposition**: the fold of a candidate's rejection and reinstatement records (newest wins).

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 promotion steps (stage, accept) refuse a rejected candidate; 0 records added; main token identical before and after.
- **SC-002**: a reinstated candidate promotes on the first try.
- **SC-003**: existing promotion tests pass unchanged.

## Assumptions

- Rejection records are the existing reject-and-retain records (MG-509); this feature adds no new record kind.
- The studio's disabled Promote action for rejected candidates is a split for the studio window slot (MG-2011 part 2, src/gui); this feature is the core guard.
  It needs an id of its own, not allocated yet (2026-12-31). Until then the window still offers a rejected candidate and gives the
  refusal of FR-001 only when the person promotes it or accepts a part of it. "Keep" stays on: keeping is allowed (scenario 1).
- About 1.5 hours. No metric registry rows; nothing the CHART reads.
- The guard runs offline: no provider or network call.
