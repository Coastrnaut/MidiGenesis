# Feature Specification: MG-329 Workbench bridge

**Feature Branch**: `worktree-agent-adf6eb756eeebc91e` (spec directory `329-mg-329-workbench-bridge`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-329 Workbench bridge: Migrate existing MG-293 proposals, preview, compare and audition to workspace APIs. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No regressions; accepted result matches preview hash. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 ownership table ("Composer workbench: proposals become persisted candidates; approve = commit
request; the plan moves into the revision envelope"). autocreator.md section 5 commit protocol step 2 (persist a
validated candidate before showing it as available) and step 3 (approval validates against the current revision and
locks). Reuses the MG-293 core (`orch::wb::offlineProposals`, `preview`, `approvedComposition`), MG-327 document bridge
and MG-328 plan semantics.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where is a previewed candidate persisted? → A: As one revision on its own draft branch
  (`workbench/<proposal>-<base sequence>`, kind agent_patch, author `agent:workbench`), forked from the revision the
  preview was computed against. The workspace refuses agent commits to the main branch, so a preview can never change
  accepted music.
- Q: What is the "preview hash"? → A: The envelope content hash (MG-320) of the candidate version: score with stable
  IDs, plan state and plan, constraints and locks. It is shown with the preview and recorded in the preview record.
- Q: How does acceptance guarantee the match? → A: Approval loads the persisted candidate version, verifies its hash
  equals the preview hash, commits exactly that envelope to the working branch as kind approval prepared against the
  preview's base token, then verifies the committed revision's envelope hash equals the preview hash; any mismatch is
  an error and nothing else is written.
- Q: What about read-only workspaces? → A: Proposals and preview still compute in memory, marked "not saved"; approval is
  refused read-only.
- Q: What does audition play? → A: The persisted candidate's score (hash-verified), or the in-memory preview when not
  persisted; current-version audition plays the head.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What I approve is exactly what I previewed (Priority: P1)

The musician previews a workbench proposal, listens, and approves. The new version of the song is byte-for-byte the
candidate they previewed, identified by the same hash.

**Independent Test**: preview a proposal, record its hash, approve, compare the head's envelope hash.

**Acceptance Scenarios**:

1. **Given** a current preview with hash H, **When** the person approves, **Then** the new head's envelope hash is H.
2. **Given** a preview, **When** the song changed before approval, **Then** approval is refused as stale and nothing is
   written; a new preview is required.
3. **Given** a preview whose persisted candidate was altered or is unreadable, **When** approving, **Then** it is
   refused (hash mismatch) and nothing is written.

### User Story 2 - Previews are saved before they are shown (Priority: P1)

Every successful preview is stored as a candidate version on its own draft branch before it is shown as available, so
it survives closing the studio and is listed with its base revision and hash.

**Acceptance Scenarios**:

1. **Given** a successful preview, **When** it is shown, **Then** a draft branch with one candidate version exists whose
   hash equals the shown preview hash.
2. **Given** an agent-authored candidate, **When** anything tries to commit it to main without the person's approval,
   **Then** it is refused.

### User Story 3 - The workbench keeps working (Priority: P2)

Proposals, revise, compare, audition and plan loading work as before in legacy mode; in workspace mode they use the
document bridge (plan load = explicit compile, MG-328).

### Edge Cases

- Preview refused by the core (locked target, no plan, detached plan): nothing persisted, refusal shown.
- Duplicate preview of the same proposal and base: reuses the existing draft branch name with a numeric suffix.
- Read-only workspace: preview not persisted ("not saved"), approval refused.
- Storage failure while persisting: preview shown as not saved; approval refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In workspace mode each successful preview MUST be persisted as a candidate version (agent_patch on a new
  draft branch forked at the preview base) before the panel marks it available; the preview record holds proposal id,
  transaction digest, base token, candidate revision id and preview hash.
- **FR-002**: Approval MUST commit exactly the persisted candidate envelope (verified against the preview hash) to the
  working branch via the single commit path (kind approval, person) prepared against the preview base token.
- **FR-003**: After approval the committed revision's envelope hash MUST equal the preview hash; otherwise an error is
  reported.
- **FR-004**: Stale previews, lock violations and read-only workspaces MUST be refused with typed reasons and no write.
- **FR-005**: Audition MUST play the candidate identified by the preview record.
- **FR-006**: Legacy-mode workbench behaviour and tests MUST be unchanged.
- **FR-008**: The compare view MUST state the preview hash and whether the candidate was saved (or why not) as plain
  text available to assistive technology; existing workbench keyboard access is unchanged.
- **FR-007**: Candidate persistence and approval logic MUST be Qt-free and covered by core-only tests; no network.

### Key Entities

- **Preview record**: proposal id, transaction digest, base token, candidate branch and revision, preview hash, saved flag.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of approvals in the automated matrix produce a head whose envelope hash equals the preview hash.
- **SC-002**: 100% of stale or tampered previews are refused with the head unchanged.
- **SC-003**: Existing workbench tests pass unchanged (legacy mode).
- **SC-004**: Every shown preview in workspace mode has a persisted candidate (count of previews = count of candidate
  draft branches).

## Assumptions

- Proposals remain offline algorithmic (no provider).
- Candidate retention: candidates are never deleted by this feature (section 5: preserve rejected candidates).

## Non-goals

- Candidate listing UI across sessions (MG-497+ comparison features), merge of candidate branches.
