# Feature Specification: A draft that locks something can be merged, and the preview says what happens (MG-4155)

**Feature Branch**: `fix/draft-merge-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Research RP-220, RP-543 and RP-213. The person locks a track (or a note, a chord or a section) in a draft and then
merges the draft into the song. The preview shows no conflict and takes the track, but the same merge with apply is
refused with "lock changes need kind lock_change" (exit 7). This happened in 24 of 24 songs, and no answer or option
gets past it. MG-3563 promises that every part a merge does not take is either taken, offered or named.

## Clarifications

### Session 2026-12-22

- Q: When the song and the draft both changed the same lock, but differently, what does the merge do? → A: For a lock this cannot happen: a lock is set or not set, so when both versions changed it, they changed it the same way, and nothing new comes from the draft. Nothing is named then (analyze I1).
- Q: Does an answer to a conflict (take the draft's value) bring the draft's lock along? → A: No. Every value taken from the draft, whether directly or by an answer, comes with the song's lock flag; the lock stays named.
- Q: Is the lock difference counted against the common version or against the song? → A: Against the common version, as every other merge decision is; when the draft's flag equals the common version's, nothing is named.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The preview tells the truth about a merge that brings a lock (Priority: P1)

The person worked on a draft and locked the bass there. They preview the merge into the song. What the preview
promises must be what apply does: if the preview shows no conflict, apply stores the merge; if something cannot
come, the preview says so.

**Why this priority**: today a clean preview is followed by a refusal that no option can pass, so the draft's work
cannot reach the song at all.

**Independent Test**: a draft whose only lock difference is a locked bass track plus an edited lead note. Preview
the merge, then apply it with the token the preview gave. Apply stores a version, and the stored version equals
the previewed one.

**Acceptance Scenarios**:

1. **Given** a draft that locked a track and changed a note elsewhere, **When** the person previews and then applies
   the merge, **Then** both show the same result and apply stores it (AC-1).
2. **Given** the planted fault "the merge takes the draft's lock as it did before this feature", **Then** the test
   fails because apply is refused after a clean preview.

---

### User Story 2 - The lock is named as left out and the rest comes (Priority: P1)

A merge never changes a lock by itself. The draft's lock change (a lock set or cleared on a track, note, chord or
section) is left out and named in the merge report with the reason "lock not merged". All other changes of the
draft merge as before. The person can set the lock on the song afterwards with the normal lock command.

**Why this priority**: this is how MG-3563 already treats region locks. It keeps the rule "only the person's own
lock change changes a lock", and the rest of the draft is not held back.

**Independent Test**: the same draft. The report lists `lock:track:<number>` with reason `lock_not_merged`, the lead
note is taken, and the bass in the song stays unlocked.

**Acceptance Scenarios**:

1. **Given** a draft that locked a track, a note, a chord and a section, **When** it is merged, **Then** each of the
   four is named once as left out and all other changes are taken (AC-2).
2. **Given** a draft that unlocked a track that is locked in the song, **When** it is merged, **Then** the lock stays
   and is named as left out. A note change inside that track is still a "locked" conflict, as today.
3. **Given** a new track or note that is locked in the draft, **When** it is merged, **Then** it arrives unlocked and
   its lock is named.

---

### User Story 3 - The same in the studio window, on the command line and over MCP (Priority: P2)

Every way of merging gives the same answer: the studio window's merge, `midigenesis_ws merge` (preview and
`--apply`), the MCP tool `song.merge`, and a promotion of a draft.

**Independent Test**: one fixture, merged once through each way. The stored versions have the same score hash and
the reports have the same left-out list (AC-3).

**Acceptance Scenarios**:

1. **Given** the fixture, **When** it is merged on the command line, over MCP, and through the shared merge action
   that the studio window calls, **Then** the three stored versions are equal and each report names the lock.

---

### User Story 4 - A lock on the song still protects its notes (Priority: P1)

A track locked in the song still keeps its notes. A draft that changed a note of that track still gives a "locked"
conflict with only "keep current", as today (AC-4).

**Acceptance Scenarios**:

1. **Given** the song's bass is locked and the draft changed a bass note, **When** the merge is previewed, **Then** that
   note is a "locked" conflict and apply without an answer is refused with "conflicts"; the song's bass is unchanged.

### Edge Cases

- A lock change both in the song and in the draft (both set the same lock): nothing new from the draft, so nothing
  is named.
- Region locks keep their MG-3563 handling (named as `region_lock:<id>`).
- A draft whose only change is a lock: the merge takes nothing and names the lock. Apply is never refused with
  `ws.service.locked`; it stores a version or reports "nothing changed" exactly as a merge that takes nothing does today.
- Stored songs and drafts replay unchanged. Merges without lock changes give the same result and report as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): A merge preview and its apply MUST agree. A preview that shows no conflict is followed by a
  stored version, given the same versions and the token from the preview.
- **FR-002** (AC-2): A merge MUST NOT set or clear a lock on a track, note, chord or section. Each lock difference that
  comes only from the merged-in version is named once in the report's left-out list as `lock:<kind>:<identity>` with
  the reason `lock_not_merged`, and the item's other changes are merged as before. A value taken by an answer to a conflict also comes with the song's lock flag.
- **FR-003**: A new item that is locked in the merged-in version MUST arrive unlocked, and its lock is named.
- **FR-004** (AC-3): The studio window, the command line, the MCP tool and a promotion MUST give the same stored version
  and the same left-out list for the same versions.
- **FR-005** (AC-4): A lock in the target version MUST protect its material exactly as before this feature.
- **FR-006**: Merges without lock differences MUST give the same result and report as before (replay unchanged). No
  provider calls; no metric registry rows.

### Key Entities

- **Lock difference**: a lock flag of a track, note, chord or section that the merged-in version set or cleared
  since the common version.
- **Left-out entry**: part and reason in the merge report (MG-3563), here `lock:<kind>:<identity>` and
  `lock_not_merged`.

## Success Criteria *(mandatory)*

- **SC-001**: In the fixture, 1 of 1 preview without conflicts is followed by 1 stored version (today 0 of 1).
- **SC-002**: The four lock kinds are each named once, and 100% of the draft's other changes are in the stored version.
- **SC-003**: Every door of FR-004 (studio window, command line, MCP, promotion of a draft the person made) gives
  1 distinct score hash and the same left-out list for the fixture.
- **SC-004**: The planted fault (today's lock handling) makes the AC-1 test fail; the target-lock case is unchanged.

## Assumptions

- AC-2 offers two outcomes. This spec takes "named as left out", as MG-3563 does for region locks and as the
  MG-385 contract says ("locks are changed only by unlocking first"). Merging the lock after a yes would need a lock
  change inside a merge commit in the service, which is a larger change and owned elsewhere. It can follow later as
  its own id.
- The person sets the lock afterwards with the normal lock command; the report sentence says so.
