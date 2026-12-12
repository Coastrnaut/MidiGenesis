# Feature Specification: agent_slot refuses to reset an existing branch with unmerged commits

**Feature Branch**: `chore/mg-ledger-batch-amend` (shared with the batch chore and MG-3434, lead brief 2026-12-12)
**Created**: 2026-12-12
**Status**: Draft
**Input**: Ledger MG-3441. Lesson 2026-12-12: preparing a slot reset feat/mg-1248-1252-metrics (a87843031) to main; the
work was restored from the reflog. A slot preparation must never silently discard an agent's unmerged commits.

## Clarifications

### Session 2026-12-12

Autonomous run (lead brief): defaults recorded as reversible lead decisions.

- Q: With the reset flag, does the preparation reset the unmerged branch to main or check it out as it is? → A: It
  resets the branch to main (the previous behaviour); the flag exists to allow exactly that (lead brief "unless
  -DRESET_BRANCH=ON is passed"). AC-2's "or when the flag is given" is read as "the preparation proceeds".
- Q: Is a branch whose tip equals main "contained in main"? → A: Yes; any branch with no commit outside main is
  contained and is checked out at its own commit (equal to or behind main).
- Q: Is a branch that is currently checked out in another worktree handled by this feature? → A: No; git itself
  refuses that checkout as before, and the refusal happens after the unmerged-commit check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An agent's unmerged branch is never moved (Priority: P1)

The lead prepares a build slot with a branch name that already exists and holds commits main does not contain. The
preparation stops with a message naming the branch and how many commits main lacks; the branch, the slot and its
files stay exactly as they were.

**Why this priority**: losing an agent's committed work is the failure that triggered the feature.

**Independent Test**: plant a branch with one unmerged commit, prepare a slot with it, compare the branch tip and the
slot state before and after.

**Acceptance Scenarios**:

1. **Given** branch B with one commit main lacks, **When** the lead prepares a slot with BRANCH=B and no reset flag,
   **Then** the preparation exits non-zero, the message names B and "1 commit(s)", and B's tip and the slot state are
   unchanged.
2. **Given** the same branch, **When** the lead passes the reset flag (RESET_BRANCH=ON), **Then** B is moved to main and
   checked out in the slot, as before this feature.

### User Story 2 - Merged and new branches keep working (Priority: P1)

**Independent Test**: prepare a slot with a branch main already contains and with a new branch name.

**Acceptance Scenarios**:

1. **Given** branch C whose commits main already contains, **When** the lead prepares a slot with BRANCH=C, **Then** C is
   checked out at its own commit (not moved) and the message says the existing branch was kept.
2. **Given** no branch named N, **When** the lead prepares a slot with BRANCH=N, **Then** N is created at main and checked
   out, as before.

### Edge Cases

- The slot does not exist yet: the refusal happens before the slot worktree is created, so nothing is created.
- The slot has uncommitted changes: the existing uncommitted-changes refusal still applies. The unmerged-branch check
  runs first (before the slot is created or inspected), so a dirty slot with an unmerged BRANCH reports the
  unmerged-branch refusal; either way nothing changes.
- BASE other than main: "main" above means BASE throughout.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Preparing a slot with BRANCH naming an existing branch that has commits BASE does not contain MUST be
  refused (non-zero exit) with a message naming the branch and the number of such commits, unless RESET_BRANCH=ON.
- **FR-002**: The refusal MUST happen before any git change: the branch tip, the slot's branch, commit and files, and
  the worktree list are unchanged.
- **FR-003**: With RESET_BRANCH=ON such a branch MUST be reset to BASE and checked out (the previous behaviour).
- **FR-004**: An existing branch that BASE already contains MUST be checked out at its own commit, not moved.
- **FR-005**: A branch name that does not exist MUST be created at BASE and checked out (unchanged behaviour).
- **FR-006**: A CTest case MUST plant a branch with one unmerged commit and fail if the preparation moves it
  (`governance.r6_agent_slot_cmake`).
- **FR-007**: With RESET_BRANCH=ON the preparation MUST print the branch's old commit id before it moves the branch, so
  the commits can be found again.
- **FR-008**: A slot on a detached HEAD whose commits no branch, remote branch, tag or BASE contains MUST be refused
  before any git change, when it is prepared and when it is released, with the commit id, the number of commits and the command that keeps them on a branch.

### Key Entities

- **Slot branch**: the branch named by BRANCH; "unmerged" means it has at least one commit not reachable from BASE.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted test, the unmerged branch's tip is byte-identical (same commit id) before and after a
  refused preparation, and the slot state string is unchanged.
- **SC-002**: The existing slot tests (`governance.r6_agent_slot_cmake`, `governance.r6_agent_slot_refusals`) pass,
  updated only where they relied on silently resetting an unmerged branch (now with RESET_BRANCH=ON).

## Assumptions

- AC-2's "or when the flag is given" is read as: with the flag, the preparation proceeds (it resets the branch to BASE,
  as the lead's brief says "refuse to move ... unless -DRESET_BRANCH=ON is passed").
- The CLAUDE.md slot command stays valid: preparing a new branch is unchanged.
