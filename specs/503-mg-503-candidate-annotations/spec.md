# Feature Specification: MG-503 Candidate annotations

**Feature Branch**: `503-mg-503-candidate-annotations`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-503 Candidate annotations: Save user notes, favorites and tags locally. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Annotations survive restart and do not mutate score. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-502 (compare metrics). Builds on stored candidates (MG-363). While
comparing alternatives the musician wants to jot down what they think of each one ("great groove, too busy in bar 3"),
mark favourites and tag candidates ("keeper", "darker") so they can find them again days later. Annotations are the
person's own records: only the person writes them, they are saved in the song workspace on this computer, they never
change the music, the candidate or any version, and they are never sent to a provider or included in any request unless
the person explicitly chooses to include a note in a later request (MG-505). They survive closing and reopening the song.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Where are annotations stored? → A: In the song workspace as append-only person records (the annotation text as a content-addressed record plus one annotation event per save, keyed by the candidate's task), with no new tables and no schema migration; the latest event per candidate wins.
- Q: Does clearing erase earlier text? → A: No. Clearing stores an empty latest version; earlier versions remain in the song's history, backups and exports made before, and the panel says so. Secure erasure is a follow-up, not in scope.
- Q: Do annotations go into portable archives? → A: Yes, as part of the song's records (like other person records); they are local files the person makes, never sent to a provider.
- Q: How is "survive restart" demonstrated? → A: Reopening the in-memory workspace in the Qt-free check and reopening a real song file in a separate check (including a read-only open).
- Q: Can an annotation outlive its candidate? → A: Candidates are never deleted by this feature; an annotation of an unknown record is refused when saving.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Note, favourite and tag a candidate (Priority: P1)

The musician selects a candidate, types a note, ticks Favourite, enters the tags "keeper, darker" and presses Save. The
candidate list shows a star and the tags; the note is shown next to the candidate.

**Why this priority**: Core scope - notes, favourites and tags.

**Independent Test**: After saving, reading the candidate's annotation returns exactly the cleaned note, the favourite
flag and the normalized tags; the song's versions, branch heads, candidate records and stored music are unchanged.

### User Story 2 - Annotations survive restart (Priority: P1)

The musician closes the song and reopens it the next day (also in a read-only second window): every annotation, its
version number and time are still there.

**Why this priority**: Acceptance - annotations survive restart.

**Independent Test**: Reopening the workspace (in memory and on a real song file) lists the same annotations; a read-only
window shows them but refuses changes.

### User Story 3 - Find candidates again (Priority: P2)

The musician filters the candidates of a task by tag or shows favourites only.

**Why this priority**: Makes annotations useful across many candidates.

**Independent Test**: For a fixture of three candidates with different tags, the tag filter and the favourites filter
return exactly the expected candidates.

### User Story 4 - Change or clear an annotation (Priority: P2)

The musician edits the note or clears the annotation; the latest version is what is shown. The panel says that earlier
versions remain in the song's history and backups.

**Why this priority**: Correction without surprise.

**Independent Test**: Saving twice yields version 2; clearing yields an empty latest version; saving identical content
again stores nothing new.

### Edge Cases

- Only the person annotates: an agent or system actor is refused.
- Unknown or damaged candidate: refused, nothing stored.
- Note longer than 2000 bytes, control characters other than line breaks, key-shaped secret text: refused with the reason.
- More than 16 tags, a tag longer than 32 characters or with characters other than letters, digits, space, '-' and '_': refused; tags are lower-cased, trimmed, de-duplicated and sorted.
- Read-only workspace: reading works, saving refused.
- Saving the same content as the latest version: no new record (idempotent).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Only the person MAY save an annotation for a stored candidate: a note (0..2000 bytes), a favourite flag and 0..16 tags.
- **FR-002**: Notes MUST be validated (length, no control characters except line breaks and tabs, no key-shaped secrets); tags MUST be normalized (trimmed, lower case, unique, sorted) and validated (1..32 characters of letters, digits, space, '-' or '_').
- **FR-003**: Each save MUST be stored durably in the song workspace as a new numbered version of that candidate's annotation, with its time and the actor "user"; saving content equal to the latest version MUST store nothing.
- **FR-004**: Saving an annotation MUST NOT change any song version, branch head, lock, candidate record, candidate music, task, decision or proposal.
- **FR-005**: The latest annotation of each candidate, its full version history, the annotations of a task, the favourites of a task and the candidates of a task with a given tag MUST be readable, also after reopening and on read-only workspaces.
- **FR-006**: Clearing MUST store an empty latest version (no note, not favourite, no tags); the person MUST be told that earlier versions stay in the song's history and in backups or exports made before.
- **FR-007**: Annotations MUST NOT appear in any role context, payload or provider request built by existing features; they are included only when the person explicitly includes them in a later request (MG-505).
- **FR-008**: An annotation panel MUST let the person view, edit, save and clear the annotation of a candidate and filter a task's candidates by tag or favourites, keyboard operable with spoken names.

### Non-functional Requirements

- **NFR-001**: Core part has no Qt and no network; nothing is sent anywhere.
- **NFR-002**: Records hold no credentials, paths or raw provider text.

### Non-goals

- Shared or synced annotations; annotations on notes or bars inside the music (region instructions exist, MG-453); secure erasure of earlier versions (follow-up).

### Key Entities

- **Candidate annotation**: candidate record, note, favourite, tags, version, time, actor.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After reopening (in memory and on a real song file, also read-only), 100% of saved annotations (latest and history) are listed identically.
- **SC-002**: Saving annotations changes 0 versions, branch heads, candidate records and candidate music bytes.
- **SC-003**: 100% of invalid inputs in the validation table are refused with nothing stored.
- **SC-004**: 0 annotation texts appear in the role context built for the candidate's task.
- **SC-005**: Every panel control is reachable by keyboard and has a spoken name.

## Assumptions

- Annotations are kept per candidate record (not per task) and keyed by the record hash.
- Existing candidate storage, role context and approval tests remain the regression proof.
- The panel is standalone (undocked) until the shell hosts it.
