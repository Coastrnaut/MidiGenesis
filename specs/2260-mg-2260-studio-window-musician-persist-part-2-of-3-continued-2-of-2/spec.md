# Feature Specification: Promoting a draft makes one version of the song

**Feature Branch**: `feat/specs-done-0101`

**Created**: 2027-01-01

**Status**: Done earlier under MG-368, MG-834 and MG-4704; this spec was written afterwards

**Input**: MG-2260, AC-1: "Merging a collaborative draft is one revision, and main's head equals the draft head afterwards."
[fail: the merge creates several revisions.]

## Background

Nothing is built under this id. MG-368 ("Collaborative mode", passed) brought the promotion of a draft as one version, MG-834
(passed) keeps later work on main, and MG-4704 (pending on 2027-01-01) stores the version and its record in one step. Their
specs are `specs/368-mg-368-collaborative-mode`, `specs/834-mg-834-drafts-and-provenance-promote-merges-approvals-n` and
`specs/4704-mg-4704-promote-draft-through-merge`. This spec states only what MG-2260 asks and where the proof is.

**Words**: *main* is the song itself; the *draft* is the branch an AI session works on; a *version* is one revision in the
song's history; to *promote* is the action Promote draft, which merges the draft into main.

## Clarifications

### Session 2027-01-01

Autonomous run: recommended defaults taken, nobody was asked.

- Q: What does "equals" compare? → A: The stored song (its content hash). The new version has a number of its own and both the old main and the draft as parents.
- Q: And if main moved after the draft began? → A: Still one version, but main keeps its own later edits too, so the two are not equal. Equality would lose that work (research, 2026-12-25).
- Q: Does a test for the older promotion prove this? → A: `core.collaborative_mode` does. The CAP-0225 test of a promotion doesn't compare main with the draft and is not named as proof.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Take the draft over in one step (Priority: P1)

A musician has worked with the AI on a draft and promotes it. The song gets one new version, which is the draft, together with
the record of that decision.

**Why this priority**: several versions, or a version without its record, leave the song half taken over.

**Independent Test**: change a draft, promote it, count main's versions and compare main with the draft.

**Acceptance Scenarios**:

1. **Given** a changed draft and a main that hasn't moved since the draft began, **When** the person promotes the draft,
   **Then** main has exactly one version more, and its song equals the draft's.
2. **Given** the same, **When** storing that version fails, **Then** main is unchanged, and promoting again makes exactly one
   version.
3. **Given** a main that moved meanwhile, **When** the person promotes the draft, **Then** main has the draft's changes and its
   own later edits; locked notes of main stay, and what was left out is named.

### Edge Cases

- The record of the decision can't be stored: the version isn't stored either; both go in one step.
- The draft breaks musical rules: the promotion is held until the person accepts the findings (MG-4704); no version is made.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Promoting a draft MUST add exactly one version to main.
- **FR-002**: If main hasn't moved since the draft began, main's song MUST equal the draft's afterwards.
- **FR-003**: The version and the record of the promotion MUST be stored together or not at all.
- **FR-004**: If main has moved, its later edits and its locked notes MUST be kept, and what was left out MUST be named.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A promotion raises the number of main's versions by exactly 1.
- **SC-002**: With an unmoved main, the content hash of main and draft is the same after the promotion.
- **SC-003**: After a failed store the number of versions and main's head are the same as before.
- **SC-004**: A build that makes two versions, or a main that differs from the draft, makes the check fail.

## Assumptions

- Risk area: lost work, so planted faults count (decision 494).
- A planted-fault log exists for FR-003: `MidiGenesis-tmp/closeout/plant-MG-4704-4704-fr009-record-after-the-commit.log`
  (sha256 a47c05f92c), at 1fcc4d9e9d: with the record in a step of its own `core.collaborative_mode` failed in
  `checkPromotionRecordedWithTheVersion`, and passed again without the fault.
- `MidiGenesis-tmp/closeout/plant-MG-4704-n037.log` (sha256 49a48210f5) is a planted fault for a moved main, near FR-004 (it
  stores a partial merge with two parents); it says nothing about FR-001 and FR-002.
- No log exists for a second version (FR-001) or for an unmoved main that differs from the draft (FR-002). SC-004 is
  therefore open, with a task of its own.
