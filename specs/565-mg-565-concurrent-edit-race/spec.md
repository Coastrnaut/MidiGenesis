# Feature Specification: MG-565 Concurrent edit race

**Feature Branch**: `565-mg-565-concurrent-edit-race`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-565 Concurrent edit race: Manual edit/undo while agent stages and approves candidate. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Stale approval refused or independently revalidated disjoint rebase. Preserve existing functionality and approved Round 3 decisions."

Phase: Usability and fault-injection testing. Builds on MG-322 (compare-and-commit with stale refusal), MG-324 (single
writer queue), MG-329 (document bridge), MG-363 (candidate storage and approval against the base token), MG-365
(conflict resolution: re-validated rebase or staged conflict), MG-366 (manual edit synchronization) and MG-379 (durable
undo). A race verification on a real song file; any defect found is repaired test-first.

## Clarifications

### Session 2026-12-01

Answered autonomously with documented, reversible defaults (no owner blocker).

- Q: What are the two step sequences that are interleaved? → A: Musician: observe, edit a lead note, observe, edit a bass note, undo; assistant: stage a suggestion that changes the bass note of bar 4, then the musician's approval of it. All 21 orderings, each with the musician's bass edit on bar 7 (disjoint) or on bar 4 (colliding).
- Q: How does a musician's edit become stale? → A: The edit is prepared on the version the musician last observed and committed against that version's token; if anything was committed in between it is refused and the view refreshes (as the studio autosave does).
- Q: What happens after a refused direct approval? → A: The stored suggestion is checked against the current version (re-validated and stored again on it when disjoint, then the musician's approval of the re-validated suggestion is committed; or a conflict is staged with reasons and nothing is applied).
- Q: How are concurrent runs produced? → A: Two real threads submit their steps to the single writer with random delays of 0..3 ms from seeded generators; 40 runs with seeds 565000..565039, each on a fresh copy of the song.
- Q: Who checks the outcome? → A: An independent read-only connection walks the whole history after each run and applies FR-001..FR-006 per version.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My edits are never overwritten by an approval prepared earlier (Priority: P1)

The musician keeps editing and undoing while an assistant prepares a suggestion on what the song looked like a moment
ago, and the musician then approves that suggestion. The approval never brings back music the musician has since
changed: either it is refused as out of date, or the suggestion is checked again against the current song and applied
only when it touches nothing the musician changed.

**Why this priority**: Losing manual work to a stale approval is the central risk of human-AI co-editing.

**Independent Test**: Run every ordering of the musician's and the assistant's steps on a fresh copy of the song and check
the full version history with an independent reader.

**Acceptance Scenarios**:

1. **Given** a suggestion prepared on version N, **When** the musician changes the song and then approves, **Then** the
   direct approval is refused and nothing is stored.
2. **Given** the refused suggestion touches notes the musician did not change, **When** it is checked again, **Then** it is
   stored again on the current version and its approval adds exactly the suggestion's change to the current music.
3. **Given** the musician changed the same note, **When** it is checked again, **Then** it is staged as a conflict for
   review and never applied.
4. **Given** the musician's own edit was prepared on an older version, **When** it is committed, **Then** it is refused as
   out of date (the musician's view refreshes) and nothing is stored.

### User Story 2 - The same holds when things really happen at the same time (Priority: P2)

The musician and the assistant act from separate threads at unpredictable moments. Across many runs with recorded random
seeds, every history obeys the same rules.

### Edge Cases

- Approval right after an undo that removed the music the suggestion was based on.
- Undo after an approval (undoes the approval; allowed).
- Approval with no candidate yet (nothing happens).
- Two gestures prepared on the same version (the second is refused).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every stored version MUST have been committed on the version that was current at the moment of commit (no
  write on an out-of-date base).
- **FR-002**: An approval MUST store exactly its parent's music plus the suggestion's change; it MUST NOT revert or alter
  any other note.
- **FR-003**: An approval MUST NOT apply a change to a note the musician changed after the suggestion's base.
- **FR-004**: A refused direct approval MUST lead to an independent re-check: re-validated and approved when disjoint, or
  staged as a conflict with reasons when overlapping; never applied automatically without the musician's approval step.
- **FR-005**: Every manual edit MUST change only what the musician changed; undo MUST equal its recorded target.
- **FR-006**: The number of stored versions MUST equal the number of successful commits (refusals store nothing).
- **FR-007**: Deterministic schedules MUST cover every interleaving of the two step sequences with disjoint and colliding
  edits; randomized concurrent runs MUST record their seeds.

### Key Entities

- **Step**: observe, manual edit (lead or bass), undo, stage suggestion, approve.
- **Schedule**: an ordering of steps of both actors; deterministic or seeded random.
- **History rule**: FR-001..FR-006 checked per version by an independent reader.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 rule violations across all 42 deterministic schedules (21 orderings x disjoint/colliding).
- **SC-002**: 0 rule violations across at least 40 randomized concurrent runs with printed seeds.
- **SC-003**: Both outcomes occur at least once: a re-validated disjoint approval and a staged conflict.

## Assumptions

- The person's approval is a person action (the assistant never commits to the main line); the assistant only prepares
  suggestions on its own draft line.
- One writer per song (MG-324): concurrency is between submitters to the same writer, as in the studio.
- No studio window is opened; the edit and approval paths are the shared workspace paths every front end uses.

## Non-goals

- Automatic merging of conflicting music; multi-process writers to one song file (refused by the project lock, MG-325).
