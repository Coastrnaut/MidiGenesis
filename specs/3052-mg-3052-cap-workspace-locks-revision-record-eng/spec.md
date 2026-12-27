# Feature Specification: Revision record keeps identity across cosmetic renames (MG-3052)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3052: "New capability workspace-locks: revision-record. Identity kept across cosmetic renames; planted run where it does not hold (test must reject)." One acceptance sentence (AC-1, source row CX014-0209).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Are lock flags part of the music identity? → A: No: lock flags (on tracks, sections, notes and chords, and region locks) are left out of the music identity. A version is cosmetic only when its content differs from its first parent's while its music identity, lock hash, constraint hash and plan hash are all equal, so a lock change is never cosmetic only (FR-001, FR-002).
- Q: Where is the identity shown? → A: In `studio revision show` as two added fields, music identity and cosmetic only; `history list` is unchanged (FR-004).
- Q: How is the identity written? → A: As a content hash with its own label ("music"), so it can never be mistaken for the score hash (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A rename is shown as a rename, and the music keeps its identity (Priority: P1)

The musician renames the bass track "Low end", renames the section "Verse" to "Verse 1" and changes the song's title. Each is a
new version, as now. The version's record shows that the music is the same as before: the music identity of the new version
equals its parent's, the change is marked cosmetic only, and every track and note keeps its id, so the comparison with the
parent shows one renamed track and no note added, removed or changed.

**Why this priority**: The whole acceptance sentence.

**Independent Test**: A planted song gets three cosmetic versions (track rename, section rename, title change). Each version's
music identity equals the first; each is marked cosmetic only; the comparison with its parent lists only the renamed item. A
planted version that also nudges one note is not cosmetic and its identity differs; a planted rename that re-creates the track
with new ids is rejected by the oracle.

**Acceptance Scenarios**:

1. **Given** a version and a child that only renames a track, a section or the song, **When** the child's record is read, **Then** its music identity equals the parent's, it is marked cosmetic only, and every track id and note id is the same.
2. **Given** a child that renames a track and also changes one note, **When** its record is read, **Then** its music identity differs from the parent's and it is not marked cosmetic only.

---

### User Story 2 - Identity survives a chain of renames and a round trip (Priority: P2)

After renaming a track twice and back, the music identity of every version in the chain is the same, and the last version's
content equals the first's.

**Why this priority**: Shows the identity is stable across many cosmetic steps, not just one.

**Independent Test**: Rename A to B, B to C, C to A: four versions with one music identity; the last version's stored content
hash equals the first's.

**Acceptance Scenarios**:

1. **Given** a chain of cosmetic renames, **When** the records are read, **Then** all share one music identity.

### Edge Cases

- A rename to a name another track has: allowed as now; identity unchanged; ids decide which track is which.
- A version with no parent (the first): it has a music identity and is never marked cosmetic only.
- A merge version (two parents): cosmetic only is judged against the first parent only.
- Muting, soloing, a program change, a channel change or a lock change are not cosmetic: they change how the song sounds or what may be edited (locks are reported as they are now and are outside the music identity, see Assumptions).
- Stored projects replay unchanged: the identity is computed when read, never stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): Every version MUST have a music identity computed from its music only: everything in the score except the song title, track names, track group labels, section labels and lock flags.
- **FR-002** (AC-1): A version MUST be marked cosmetic only when its content differs from its first parent's while its music identity, lock hash, constraint hash and plan hash all equal the first parent's.
- **FR-003** (AC-1): A cosmetic rename MUST keep every track id and note id; the version comparison with the parent MUST show, for a track rename, exactly one changed track whose only changed field is its name, and for a section or title rename no changed track, and in every case zero added, removed or changed notes.
- **FR-004**: The version's facts shown to the person (the revision record view) MUST include the music identity and the cosmetic-only mark, as additions to the existing facts; nothing is stored, and stored projects replay unchanged.
- **FR-005** (AC-1): The test MUST include planted cases the oracle rejects: a rename that re-creates the track with new ids, and an identity that wrongly includes a name.

### Key Entities

- **Music identity**: a fingerprint of a version's music, independent of names and labels.
- **Cosmetic-only mark**: content changed, music identity unchanged, judged against the first parent.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 cosmetic versions (track, section, title) keep the parent's music identity and are marked cosmetic only; 1 of 1 version with a note change and 1 of 1 lock-only version are not (test `backlog.mg_3052.ac01_identity_kept_across_cosmetic_renames`); `studio revision show` reports both fields with every existing field unchanged (test `backlog.mg_3052.ac01_revision_show_fields`).
- **SC-002**: A chain of 3 renames back to the start shares one identity across 4 versions, and the last content equals the first (test `backlog.mg_3052.ac01_rename_chain_round_trip`).
- **SC-003**: The 2 planted cases are rejected by the oracle in 2 of 2 (test `backlog.mg_3052.ac01_planted_identity_break_rejected`).

## Assumptions

- Cosmetic fields are exactly: song title, track name, track group label, section label. Lock flags are neither (see FR-002). Everything else (notes, chords, meter, tempo, key, programs, channels, mute and solo, controls, engines) is music.
- Locks are part of the version (lock hash) but not of the music identity; a lock change is never cosmetic only because the lock hash differs, and it is reported as a lock change as today.
