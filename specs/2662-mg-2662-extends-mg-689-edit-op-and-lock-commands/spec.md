# Feature Specification: MG-2662 Edit-op commands: same refusal on both routes, sibling notes intact

**Feature Branch**: `feat/r7-g004-studio-cli`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2662 extends the passed MG-689 (`studio edit apply`, `studio lock add|remove|list`). AC-1 both routes reject the same invalid example without state change; schema file equality does not test validation execution. AC-2 only the target id changes, an old sibling stays intact and a stale base is rejected; the alternative full-score replacement path is separate. AC-3 dry-run and hashes do not prove exact targeted deletion. AC-4 the normal fixture checks precisely changed ids; lock-name, stale-base, golden and named-run observations extend that oracle. Locks must still refuse."

## Clarifications

### Session 2026-12-21

- Q: What counts as "the same refusal class" on the two routes, given they report different error codes? → A: A fixed mapping per example: pitch out of range (CLI `studio.validation.ops`, studio path `pianoroll.edit_out_of_range`), unknown note (CLI `studio.validation.ops` naming the id, studio path `pianoroll.note_missing`), locked track (CLI `ws.service.locked` exit 7 naming the track, studio path `pianoroll.track_locked` or a bridge commit refused with `ws.service.locked`). Recommended default, autonomous run.
- Q: How is "no state change" measured on the studio path? → A: The working score is unchanged after the refused edit and the workspace head (revision id and content hash) is unchanged, so no version is created; on the CLI copy the store's full state is unchanged (MG-689's state comparison). Recommended default.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The CLI and the studio refuse the same bad edit the same way (Priority: P1)

A script author and a person in the studio both try an edit that is not allowed (a pitch outside 0..127, a note that does not exist, a note on a locked track). Both are refused, nothing changes on either side, and the refusal is the same kind of error.

**Why this priority**: AC-1 is a residual of MG-689: its checks run each route separately and compare the schema file text, which cannot show that the two routes judge the same invalid example the same way.

**Independent Test**: For each invalid example, run it through the CLI and through the studio's piano-roll edit path on identical copies of the same song: both refuse, neither copy's stored state changes, and the refusal class matches.

**Acceptance Scenarios**:

1. **Given** two identical copies of a song, **When** a transpose that would push a note above pitch 127 is applied through the CLI and through the studio path, **Then** both refuse and both copies are byte-identical to before.
2. **Given** the same copies, **When** an edit names a note id that does not exist, **Then** both routes refuse and nothing is written.
3. **Given** copies with a locked track, **When** an edit targets a note on that track, **Then** both routes refuse naming the lock (CLI exit 7, `ws.service.locked`), and nothing is written.
4. **Given** an op that breaks the published op-file schema (pitch 200, unknown op, extra field), **When** the CLI runs it, **Then** it is refused by the running validation (message names the schema rule) with nothing written; this executes validation, unlike a file comparison.

---

### User Story 2 - Only the named note changes, its identical sibling stays (Priority: P1)

A song holds two notes that look the same (same track, pitch, onset, length, velocity) but have different ids. Removing or modifying one by id changes only that note; the sibling keeps its id and content. A stale base revision is refused.

**Why this priority**: AC-2; MG-689's fixture has no look-alike notes, so it cannot show that edits go by id rather than by content.

**Independent Test**: Seed a look-alike pair, apply `remove` and `modify` by the target id, and diff by note id.

**Acceptance Scenarios**:

1. **Given** look-alike notes A and B, **When** `remove` names A, **Then** the diff by id is exactly {A} and B is unchanged.
2. **Given** the same pair, **When** `modify` names B, **Then** the diff is exactly {B} and A is unchanged.
3. **Given** a base revision that is no longer the head, **When** the edit is applied, **Then** it is refused as stale (exit 7, `ws.service.stale`) and nothing is written.
4. **Given** any targeted edit, **When** it is committed, **Then** every untouched note keeps its id and content, and track ids, track order and sections are unchanged (a targeted edit, not a full-score replacement), and the version is recorded as a manual edit.

---

### User Story 3 - Existing oracles named (Priority: P2)

AC-3 and AC-4 are already met by MG-689's checks; this feature names the tests that prove them.

**Acceptance Scenarios**:

1. **Given** each op type, **When** it is applied, **Then** the changed ids equal the diff by id and the targets exactly (core.r6_studio_edit_ops eachOpOnlyTargets; remove deletes exactly its target).
2. **Given** locked track, note, section and region fixtures, **When** an op touches them, **Then** exit 7 names the lock and nothing is written; stale base refused; the CLI equals the studio path's hash (core.r6_studio_edit_ops, cli.r6_studio_edit).

### Edge Cases

- An invalid op that is second in a file: nothing of the first op is written either (atomic).
- A look-alike pair where the target is removed and the sibling then edited in the same file: each op still names its own id.
- The studio path refuses before committing, so no version is created; the CLI refuses before writing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A check MUST apply each invalid example of a fixed set (pitch out of range by transpose, unknown note id, note on a locked track) through both the CLI and the studio piano-roll edit path on identical copies, and MUST fail unless both refuse, both copies' stored state is unchanged (CLI: full store state; studio path: working score, head revision id and content hash), and the refusal codes match the fixed mapping in Clarifications (range, not found, locked).
- **FR-002**: A check MUST run the CLI on schema-breaking op files and require refusal by running validation with nothing written.
- **FR-003**: A check MUST seed look-alike notes and require that `remove` and `modify` by id change exactly the target id, leaving the sibling's id and content unchanged.
- **FR-004**: A check MUST require that a targeted edit keeps all untouched note ids and content, track ids and order, and sections, and records a manual-edit version.
- **FR-005**: A stale base revision on the look-alike fixture MUST be refused with nothing written.
- **FR-006**: AC-3 and AC-4 MUST be proven by named existing tests (core.r6_studio_edit_ops: each op changes exactly its target ids, locked units refuse naming the lock, stale base refused, a file whose second op is invalid writes nothing, CLI equals the studio path; core.r6_studio_locks; cli.r6_studio_edit on the real executable).
- **FR-007**: No lock check, refusal or exit code of MG-689 changes; no product behaviour changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 invalid examples are refused by both routes with 0 bytes changed on either copy.
- **SC-002**: For look-alike pairs, 100% of remove and modify edits change exactly 1 note id (the target).
- **SC-003**: Planted fault: a refusal on one route turned into an accepted edit (or an edit that matches by content instead of id) makes the new check fail.
- **SC-004**: Existing MG-689 tests stay green; no golden changes.

## Assumptions

- "Both routes" means the scriptable CLI (`studio edit apply`) and the studio's own edit path (piano-roll edit applied to the document bridge's score and committed as one gesture), as in MG-689's equality check.
- "Alternative full-score replacement path separate" means a targeted edit never re-creates the score: identities outside the targets are kept.
- No product code is expected to change; if a check finds a real defect, it is fixed in the CLI or edit path without weakening any lock check.
