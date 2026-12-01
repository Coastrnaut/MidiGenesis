# Feature Specification: MG-385 Three-way conflict UI contract

**Feature Branch**: `worktree-agent-aec94cfe4f4226745` (spec directory `385-mg-385-three-way-conflict-ui-contract`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-385 Three-way conflict UI contract: Define base/current/incoming views and manual resolution options. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Deterministic conflict set and refusal when ancestor unavailable. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 (three-way diff with common ancestor; no automatic merge of conflicting
material) and section 3 (human control: correction, dismissal, granular feedback; Amershi et al. guidelines). Builds on
MG-384 (staged merge with conflicts holding base, current and incoming values). The contract is shared by every front
end; the studio shows it in an accessible dialog.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: What makes the conflict set deterministic? → A: Rows follow MG-384's order (kind, then identity, numeric identities
  numerically) and their texts are pure functions of the three values; the test builds rows repeatedly (100 times for one
  fixture, twice for each of 200 seeded merges) and requires identical keys, order and texts.
- Q: When is the ancestor "unavailable"? → A: When the two versions have no common ancestor in the revision graph (for
  example a branch whose history was imported separately) or when the ancestor's stored content cannot be read and
  verified; also when a caller supplies no base. In each case the merge is refused (no ancestor) and no rows exist.
- Q: Which resolution options exist per row? → A: Keep current (always, default), take incoming, take base, manual value;
  plan rows and lock rows allow keep current only (plans are never merged; locks change only by unlocking first).
- Q: Are resolutions persisted before the merge is committed? → A: No. Resolving returns a new staged merge in memory; only
  the person's commit writes (one merge version with two parents and a merge decision).
- Q: What is the minimal studio surface? → A: A merge dialog: source (other branch or named version), scope (whole song,
  active track, bar range), Prepare, a table of rows (item, why, base, current, incoming, choice) and Merge; every control
  keyboard reachable with an accessible name.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See each conflict as base, current and incoming (Priority: P1)

For every conflict of a staged merge the musician sees a row with a plain title (e.g. "Note 42 on track Bass"), why it
conflicts, and the three values side by side: what it was in the shared ancestor (base), what it is on the target
branch (current) and what the alternative has (incoming). Items that do not exist on a side read "(absent)".

**Why this priority**: The person cannot decide without seeing all three versions.

**Independent Test**: A staged merge with one conflict of each kind; rows are produced in the same order every time with
the three texts matching the values.

**Acceptance Scenarios**:

1. **Given** a staged merge with conflicts, **When** the rows are built twice, **Then** they are identical (same keys,
   order and texts).
2. **Given** a note deleted on the current side, **When** shown, **Then** its current text is "(absent)".

---

### User Story 2 - Resolve each conflict explicitly (Priority: P1)

Per row the musician chooses keep current, take incoming, take base, or enters a manual value. Plan and lock rows only
allow keep current. When every row is resolved, the merge can be committed (MG-384); nothing is written before that.

**Independent Test**: Resolve one fixture with each choice; the resulting staged envelope contains exactly the chosen
values; missing, duplicate, unknown or disallowed choices are refused; a choice that would change locked material is
refused.

**Acceptance Scenarios**:

1. **Given** all rows resolved, **When** resolution is applied, **Then** no conflict remains and the commit succeeds.
2. **Given** a row left unresolved, **When** applied, **Then** refused naming the row; nothing changes.
3. **Given** take incoming on a lock row, **When** applied, **Then** refused (option not allowed).

---

### User Story 3 - No ancestor, no merge (Priority: P1)

When the common ancestor is unavailable (versions without a shared history, or its stored content cannot be read), no
conflict view is offered and the merge is refused with a plain explanation.

**Independent Test**: A branch whose history does not meet the target's (fabricated second root) and a pure call without
a base: both refused with "no ancestor"; nothing written.

**Acceptance Scenarios**:

1. **Given** no common ancestor, **When** a merge is requested, **Then** it is refused (no ancestor) before any rows exist.

### Edge Cases

- Manual value of the wrong kind (e.g. a chord value for a note row): refused.
- Manual note placed on a track that is not in the result: refused.
- Resolving a staged merge whose target moved: allowed (nothing written); the commit is refused as stale.
- Keyboard-only use of the studio dialog: every row, choice and the apply action are reachable by keyboard with
  accessible names; values are text, not colour.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each conflict MUST be presented as a row with a unique key, title, reason, base/current/incoming text and
  the allowed options.
- **FR-002**: Rows MUST be deterministic for equal inputs (order and text).
- **FR-003**: Options: keep current, take incoming, take base, manual; plan and lock rows allow keep current only.
- **FR-004**: Applying resolutions MUST require exactly one resolution per conflict and refuse unknown, duplicate,
  missing or disallowed ones.
- **FR-005**: Applying writes nothing; it returns a new staged merge whose envelope contains the chosen values with locks
  re-checked; a choice that changes locked material is refused.
- **FR-006**: Without a common ancestor no rows exist and the merge is refused.
- **FR-007**: The studio offers the merge (into the active branch) with an accessible conflict dialog that implements
  this contract; default choice is keep current.
- **FR-008**: Texts contain only musical values, ids and names (no paths, prompts or credentials).
- **FR-009**: Building rows and resolving involve no provider or network and write nothing.

### Key Entities

- **Conflict row**: key, kind, title, reason and reason text, base/current/incoming text, options.
- **Resolution**: key, choice, optional manual value.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100 repeated builds of the rows of a fixture are identical; 200 seeded merges produce identical rows on
  repeat.
- **SC-002**: 100% of invalid resolution sets in the fixture are refused with nothing changed.
- **SC-003**: Every no-ancestor case is refused (2 of 2 fixtures).
- **SC-004**: Resolving all conflicts of a fixture to keep current yields a commit whose content equals the conflict-free
  staged merge plus current values (exact hash).

## Assumptions

- The default for every row is keep current (no automatic overwrite).
- The studio dialog presents rows in a list with three read-only text columns; visual merge of piano-roll overlays is a
  later feature.
- No storage change; resolutions are not persisted until the merge is committed.

## Non-goals

- Automatic resolution heuristics; merging plans; visual note-level merge editor.
