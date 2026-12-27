# Feature Specification: A compiled version keeps its exact input, source identity and played-event digest (provenance audit: revision record)

**Feature Branch**: `feat/r7-g029-song` (spec folder `specs/3053-mg-3053-cap-provenance-audit-revision-record-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3053. New capability provenance-audit: revision-record. Source CX014-0222: For project recall, retain exact compiled input plus portable source identity and canonical event digest. AC-1: compiled input, source id and event digest stored; oracle passes when that holds; a planted run where it does not must be rejected. An MGL compile that names its source identity records, with the version in the same transaction, the exact compiled input text, the source identity and a canonical digest of the played note events; a compile without a source identity is stored exactly as before (new-songs-only); reading the version gives the three values back and a changed stored byte is reported; the digest can be recomputed from the stored score. Qt-free workspace core. No provider call, no metric rows."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, a documented reversible default, not an owner approval.

- Q: Do controller events (sustain, pitch bend) count in the played-event digest? → A: No; the ask compares note and velocity changes, so the digest covers notes, timing resolution and each track's channel and instrument only.
- Q: Which ways of compiling can name a source in this feature? → A: The workspace's single plan-compile path (the request a compile is made from); a `studio plan apply --source-id` option and an MCP field are a follow-up split, since they change public command catalogues.
- Q: Does the version record itself (the stored revision row) change? → A: No; the values are stored in the version's commit record (the event written in the same transaction), as earlier additions were, so the song file format does not change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recall exactly what a version was compiled from (Priority: P1)

A musician compiles an MGL plan into a new version of the song and names where the plan came from (a file name or
any label they choose). Later, on this machine or another, they open that version's history and find the exact text
that was compiled, the source name, and a digest of the notes it plays, so they can recall the project precisely and
tell whether a restored score still plays the same notes.

**Why this priority**: It is the whole ask (AC-1): the three values stored with the version.

**Independent Test**: Compile a plan naming a source; read the version's history: the stored input equals the
compiled text byte for byte, the source name is the given one, and the digest equals the digest computed again from
the version's stored score.

**Acceptance Scenarios**:

1. **Given** a song and an MGL plan, **When** the plan is compiled naming the source "verse-plan.mgl", **Then** the new
   version's history holds the exact plan text, the source "verse-plan.mgl" and an event digest, and the digest equals
   the one computed from the version's score.
2. **Given** the same plan compiled without naming a source, **When** the version is read, **Then** it holds no recall
   values, and its stored history is the same as before this feature (stored and older projects replay unchanged).
3. **Given** a recorded version, **When** one byte of its stored input text is changed in the store, **Then** reading
   the version reports the history as damaged instead of returning the changed text.

---

### User Story 2 - Tell a played change from a byte change (Priority: P2)

The musician compares a restored score with the recorded digest. Changes that do not alter the played notes (track
names, note ids) leave the digest the same; a changed pitch, start, length, velocity, channel or instrument changes it.

**Why this priority**: The ask compares the played notes apart from the byte hash; the digest must follow the notes
only.

**Independent Test**: Compute the digest of a score, rename a track and renumber note ids (same digest), then change
one velocity (different digest).

**Acceptance Scenarios**:

1. **Given** a score, **When** a track is renamed or note ids are renumbered, **Then** the digest is unchanged.
2. **Given** a score, **When** one note's pitch, start, length or velocity, or a track's channel or instrument, changes,
   **Then** the digest changes.

### Edge Cases

- A source name that is empty, longer than 128 bytes, or holds control characters is refused before anything is
  stored (`ws.service.recall`).
- Recall values are accepted only for an MGL compile; any other kind of change naming them is refused
  (`ws.service.recall`) with nothing stored.
- An input text over 1 MiB is refused (`ws.service.recall`); the plan compiler's own limits still apply first.
- A plan that declares locks is stored as two versions (MG-1236 path); only the compiled version (the first) carries
  the recall values.
- A score with no notes has a digest too (of its tracks and timing alone).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An MGL compile that names a source identity MUST record, in the same transaction as the new version
  (in its commit record; the stored version row and the song file format are unchanged),
  the exact compiled input text, the source identity, a hash of the input text and the canonical event digest of the
  version's score.
- **FR-002**: A compile that names no source identity, and every other kind of change, MUST be stored exactly as
  before: no recall values, the same stored history (new-songs-only).
- **FR-003**: Reading a version's history MUST return the recorded input text, source identity and event digest;
  a stored input whose hash no longer matches, a recall entry on a version that is not a compile, or a malformed
  entry MUST be reported as damaged history, never returned.
- **FR-004**: The canonical event digest MUST be computed from the played notes only: ticks per quarter note, each
  track's position, channel and instrument, and each note's start, length, pitch and velocity, in a fixed order; track
  names, note ids, locks, controller events and other labels MUST NOT change it.
- **FR-005**: The digest MUST be recomputable from a stored score, so a restored score can be compared with the
  recorded value.
- **FR-006**: Invalid recall values (empty, over 128 bytes or control characters in the source; input over 1 MiB;
  recall on a non-compile change) MUST be refused with `ws.service.recall` and nothing stored.
- **FR-007**: Test `backlog.mg3053.ac01_compile_recall_stored` MUST pass and MUST fail under a planted fault (the
  recall entry not written).

### Key Entities

- **Compile recall**: input text (exact bytes compiled), input hash, source identity (a portable name, 1..128 bytes),
  event digest; stored with the version's commit record.
- **Canonical event digest**: a hash of the score's played notes in a fixed order (FR-004).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a compile naming a source, 3 of 3 values read back exactly, and the digest equals the recomputed
  value.
- **SC-002**: A compile without a source stores a history byte-identical to one made before this feature (0 new
  fields).
- **SC-003**: 1 changed stored byte in the input text is reported as damaged history in 100% of reads.
- **SC-004**: 2 played-neutral edits keep the digest; 6 played edits (pitch, start, length, velocity, channel,
  instrument) each change it.

## Assumptions

- Command-line and MCP options to name the source are a follow-up split (they change public catalogues).
- The source identity is a label the caller gives (a file name or any portable name); no path is required or checked.
- Renderer and schema versions are already recorded with each version (MG-645, MG-2609); this feature does not repeat
  them. Replay packages and cross-runtime comparison on a receiving machine are outside this scope.
- No metric registry rows (owner decision 325) and no provider call.
