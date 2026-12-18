# Feature Specification: A merge brings the other version's song-wide parts, or names each one it leaves out

**Feature Branch**: `feat/mg-3562-3564-merge`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3563. A merge leaves out region locks, motifs, engine records and tempo, metre and key changes of the other version without saying so. Acceptance: a merge keeps or offers each of these from the other version and names every one it leaves out.

## What happens today

Read from the code at 73240b667.

A merge compares three versions of a song (the common one, the current one and the other one) item by item: tracks, notes, chords, sections, intent constraints and the plan. Everything else of the song comes from the current version only. So when only the other version changed the tempo, the metre, the key or a key change, added or changed a motif, or set a region lock, the merged song has none of it, and neither the window nor the command nor the report says so.

Engine records (which engine wrote which bars of a track) already follow the tracks that a merge takes (MG-2232, MG-3557). A track that comes from the other version can still arrive without the record it has there, also without a word.

The same merge serves "Merge from branch" in the studio, `studio branch merge`, `midigenesis_ws merge`, the MCP tools `song.merge` and `song.promote`, and candidate promotion.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (autonomous run; recorded as lead-decision defaults in the commit).

- Q: Which parts are taken without a question? → A: A part that only the other version changed since the common version, when the merge covers the whole song (no chosen tracks, no bar range), and when it leaves the locked music of the current version as it is: the tempo (all tempo changes together), the key (the key, whether it is declared, and the key changes together), and each motif by its name. Motifs are taken in any scope: a motif definition changes no note.
- Q: And the metre? → A: Never taken; always named when the other version changed it. A change of metre moves every bar line after it, so the sections and bar-based records of the current version would land in other places. The person changes the metre in the target version.
- Q: And region locks? → A: Never taken; always named when the other version added, changed or removed one. Locks change only by the person's own lock change; a merge that changed a lock would be refused as a whole (`lock changes need kind lock_change`).
- Q: What if both versions changed the same part differently? → A: The current version's part stays and the other one's is named ("both changed"). A question in the window for these parts is out of scope here; the person can make the change in the target version afterwards.
- Q: Which engine records count as left out? → A: A track of the merged song that has an engine record in the other version and none in the merged song, where the track or its notes came from the other version. Records that the merge computes from both versions (the bars of each) are not "left out".
- Q: Where is the list shown? → A: In the merge report of every door (`left_out`, each with the part and the reason), in the plain-text report of `midigenesis_ws merge`, and in the status line of the studio's merge window.
- Q: Do the MCP tools `song.merge` and `song.promote` show the list too? → A: Yes: they return the same merge report, so `left_out` is part of it, and their output schemas name it.
- Q: In which order are the parts named? → A: Sorted by name, so equal versions give equal reports.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The tempo, key and motifs of the other version come along (Priority: P1)

A musician tries a faster tempo and a new key on a branch, writes a motif there, and merges the branch into the main version.

**Why this priority**: today these changes vanish in the merge without a word; the merged song is not what the person made.

**Independent Test**: three planted versions where only the other one changed tempo, key and a motif; merge the whole song.

**Acceptance Scenarios**:

1. **Given** a branch that changed only the tempo, **When** it is merged into the main version, **Then** the merged song has the branch's tempo and the report lists the tempo as taken.
2. **Given** a branch that changed the key and added a key change, **When** it is merged, **Then** the merged song has both and the report lists the key as taken.
3. **Given** a branch that added a motif and changed another, **When** it is merged, **Then** both motifs are in the merged song as on the branch and each is listed as taken.
4. **Given** a merge of only one track or a bar range, **When** the branch changed the tempo or key, **Then** they are not taken and each is named as left out ("outside the merged part").

### User Story 2 - Every part that does not come along is named (Priority: P1)

**Why this priority**: the acceptance asks that nothing is left out silently.

**Independent Test**: planted versions with a changed metre, a new region lock, a tempo changed on both sides, a key change in locked bars and a track whose engine record cannot come along.

**Acceptance Scenarios**:

1. **Given** a branch that changed the metre, **When** it is merged, **Then** the metre of the current version stays and the report names "metre" with the reason that a change of metre is not merged.
2. **Given** a branch that added a region lock, **When** it is merged, **Then** the merge is stored, the lock is not in the merged song and the report names the lock with its id.
3. **Given** both versions changed the tempo differently, **When** they are merged, **Then** the current tempo stays and "tempo" is named as changed on both sides.
4. **Given** the current version has a locked section and the branch changed the key, **When** they are merged, **Then** the key is not taken and is named as touching locked music.
5. **Given** nothing of these parts changed on the branch, **When** it is merged, **Then** the list of parts left out is empty.

### Edge Cases

- The other version removed a motif that the current version did not change: the removal is taken (the motif is gone) and listed as taken.
- The other version's tempo equals the current one's although both differ from the common one: nothing to do, nothing named.
- A promotion of a candidate uses the same rules (it is a merge).
- The plain-text output of `midigenesis_ws merge` names the left-out parts in one line each.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A merge MUST compare, besides its items, the tempo, the metre, the key (with key changes), every motif by name, every region lock by id, and the engine record of every track that came from the other version.
- **FR-002**: The tempo and the key MUST be taken when only the other version changed them, the merge covers the whole song, and the merged song still leaves the locked music of the current version as it was (same rule as the save).
- **FR-003**: A motif MUST be taken (added, changed or removed) when only the other version changed it, in every scope.
- **FR-004**: The metre and region locks of the other version MUST NOT be taken.
- **FR-005**: Every part of FR-001 that the other version changed and the merged song does not have MUST be named in the merge report with its name (`tempo`, `metre`, `key`, `motif:<name>`, `region_lock:<id>`, `engine_record:<track number>`) and one reason: `both_changed`, `outside_scope`, `locked`, `metre_not_merged`, `lock_not_merged`, `engine_record_lost`.
- **FR-006**: Every part taken under FR-002 and FR-003 MUST be listed with the merge's taken items (`tempo`, `key`, `motif:<name>`).
- **FR-007**: The list of parts left out MUST be shown by every door: the JSON report (`left_out`), the plain text of `midigenesis_ws merge`, and the status line of the studio's merge window.
- **FR-008**: A merge in which the other version changed none of these parts MUST behave and report exactly as before (empty `left_out`).
- **FR-009**: The list of parts left out MUST be sorted by name.

### Key Entities

- **Part left out**: the name of the part and the reason it did not come along.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted cases, 100% of the parts that only the other version changed are either in the merged song or named.
- **SC-002**: In the planted cases, 0 parts are named that the merged song has as in the other version.
- **SC-003**: A merge whose other version added a region lock is stored, with the current version's locks unchanged and the new lock named.

## Assumptions

- Chart commands and the Music lane do not merge workspace versions, so chart MIDI bytes and Music-lane numbers do not move.
- The existing merge items (tracks, notes, chords, sections, constraints, plan) and their questions are unchanged.

## Limits

- No questions in the window for these parts; parts changed on both sides keep the current version's value and are named.
- Other metadata of the song (labels, remembered numbers, sound marks) is not part of this feature.
