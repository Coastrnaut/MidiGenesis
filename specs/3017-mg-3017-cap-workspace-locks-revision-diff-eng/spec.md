# Feature Specification: Locked material and requested changes in the version diff (MG-3017)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3017: "New capability workspace-locks: revision-diff. Requested events change; locked track events identical; planted run where it does not hold (test must reject)." The ledger states this sentence four times (AC-1 to AC-4, source rows CX015-0110, CX015-0397, CX015-0443 and CX016-0009); it is one capability here, and FR-001 to FR-006 cover all four.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Does a changed locked item make the diff command fail? → A: No. The diff is a report: the item is shown "changed" and the exit code stays as today; refusing locked edits remains the commit path's job (FR-005).
- Q: When is a moved note "inside" the request? → A: When its older or its newer version is inside, the same rule as the declared scope of MG-655 (FR-004).
- Q: Which locks count? → A: Track locks, note locks, chord locks and section locks of the older version; a locked section protects every note sounding in its bars (the MG-655 grain). Region locks of the MGL constraints are out of scope (FR-001, FR-003).
- Q: How are the request options written? → A: `--request-tracks` with comma-separated track numbers (as `studio branch merge --track`) and `--request-bars FROM-TO`, 1-based inclusive (FR-005).
- Q: Do controller events have identity? → A: No stable id; they are compared in order with all fields, and the count of differing events is the size of the multiset difference (FR-001, FR-002).

### Session 2026-12-30

Research's sentences of 2026-12-25 (ledger note of MG-3017), taken over as given, and four defaults of the builder where they leave a gap
(reversible, no owner question).

- Q: Is a note that was made again with a new id a change? → A: No, when an equal note went away on the same track (FR-004)
- Q: How is a locked section found when two have one name? → A: By its own bars, never by its name (FR-003)
- Q: What does "changed" speak of? → A: Of notes and controller events only; changed track settings are listed by name (FR-001)
- Q: Are region locks checked? → A: No, they are only counted (FR-001)
- Q: Does the request name changes that aren't notes or controller events? → A: Yes, in `other_changes` (FR-004)
- Q (builder): Is a lock mark that was set or taken off a change of the music? → A: No. An item that was only unlocked is "identical"; the
  lock change itself is counted by the existing `counts.locks`, and a track lists it in `settings_changed`. `other_changes` names it, because
  that list is empty only when nothing else changed.
- Q (builder): Is a release velocity of 0 against 64 a change? → A: No, both are written as 64; the comparison says so already (MG-4161)
- Q (builder): Which notes are paired when several are equal? → A: As many as both sides hold, in id order; the counts don't depend on it
- Q (builder): Do changed title, plan or other song settings appear in `other_changes`? → A: No, research's list is closed; the existing
  counts `song` and `plan` name them

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See that locked parts came through untouched (Priority: P1)

The musician locked the drums and the bass, then asked for the lead in bars 9 to 16 to be rewritten. They compare the
version before with the version after and the report says, for each locked track, "identical" (every note and every
controller event the same) or "changed" with how many events differ. Locked notes, chords and sections on other tracks are
reported the same way.

**Why this priority**: The second half of every acceptance sentence: locked track events identical.

**Independent Test**: Two versions where only the lead changed and the drums and bass are locked: both locked tracks are
"identical". A planted version where one drum controller event moved while the drums are locked: the report says
"changed, 1 event", and an oracle that expects "identical" rejects it.

**Acceptance Scenarios**:

1. **Given** a locked track whose notes and controller events are the same in both versions, **When** the versions are compared, **Then** the lock section shows that track as identical with 0 changed events.
2. **Given** a locked track where one note or one controller event differs in any field, **When** the versions are compared, **Then** the track is shown as changed with the number of differing events, split into notes and controller events.
3. **Given** locked notes on an unlocked track, a locked chord or a locked section, **When** the versions are compared, **Then** each is shown identical or changed in the same way.
4. **Given** a track that was locked in the older version and unlocked in the newer one, **When** compared, **Then** the lock change is reported and the track's events are still checked against the older version.

---

### User Story 2 - See that the requested change happened, and only there (Priority: P1)

The musician names what they asked to change (tracks and a bar range). The report says whether events inside that request
changed (the request took effect) and whether any event outside it changed (the change spilled over).

**Why this priority**: The first half of every acceptance sentence: requested events change.

**Independent Test**: A request "lead, bars 9-16" with a version pair where only those notes changed: requested changed yes,
outside 0. A planted pair where nothing in the request changed: requested changed no, and an oracle that expects a change
rejects it. A planted pair where a pad note in bar 3 also changed: outside 1, named.

**Acceptance Scenarios**:

1. **Given** a request and a version pair where events inside it changed, **When** compared with the request, **Then** the report shows the request took effect with the count of changed events inside it.
2. **Given** a version pair where nothing inside the request changed, **When** compared, **Then** the report shows the request did not take effect (0 changed inside).
3. **Given** a version pair where events outside the request changed, **When** compared, **Then** the report shows the count outside and names up to 20 of them by track and bar.
4. **Given** no request, **When** compared, **Then** the report has no request section and is otherwise unchanged.
5. **Given** four lead notes of the request that were made again with new ids and equal content, **When** compared, **Then** changed inside is 0
   and the request did not take effect.
6. **Given** a version pair whose tempo changed as well, **When** compared with a request, **Then** `other_changes` names the tempo.

### Edge Cases

- Two locked sections with one name: each has its own entry, checked by its own bars.
- A locked track, note, chord or section that was only unlocked: identical.
- A song whose region locks can't be read: their number is given as unknown (null), not as 0.

- Identical versions: every locked item identical, request (if given) did not take effect, nothing outside.
- No locked material in the older version: an empty lock section, not an error.
- A locked track removed in the newer version: shown as changed, "removed".
- A request naming a track that exists in neither version, or a bar range that is empty or reversed: refused as a usage error, nothing compared.
- A version that cannot be read: the existing diff errors, unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1..AC-4): The comparison of two versions MUST list every track locked in the older version with "identical" or "changed"; identical means every note (all fields but the lock mark, by stable id) and every controller event (all fields; counted as a multiset difference, as controller events carry no id) are equal. `state` speaks of notes and controller events only. A field `settings_changed` lists changed track settings by name (locked, muted, solo, group, name, program, channel, other); a track with only such changes is identical with `settings_changed` filled. The report has `region_locks_not_checked`, the number of region locks of the older version, or null when they can't be read.
- **FR-002** (AC-1..AC-4): A changed locked track MUST give the number of differing notes and of differing controller events, and "removed" when the track is absent from the newer version.
- **FR-003**: Locked notes on unlocked tracks, locked chords and locked sections of the older version MUST be reported identical or changed in the same way (notes by id, chords by start, sections by start bar; a locked section is changed when its own fields or any note sounding in its bars changed). Each locked section is checked by its own bars, never by its name. With two locked sections named Chorus at bars 9 and 25 and one changed note in bar 26, section 9 is identical and section 25 is changed with 1 note.
- **FR-004** (AC-1..AC-4): When the person names a request (tracks, a bar range or both), the comparison MUST report the number of changed events inside it (a moved note is inside when either of its versions is; a request with only tracks covers the whole song on those tracks, one with only bars covers every track in those bars), whether the request took effect (at least one), and the number of changed events outside it with up to 20 named by track and bar. Before counting, a removed note and an added note on the same track that are equal in start, duration, pitch, velocity, release velocity and articulation are paired and count as no change, both inside and outside the request and for locked tracks, notes and sections. Four lead notes made again with new ids and equal content give `changed_inside` 0 and `took_effect` false. The request section has `other_changes`, the names of what else changed (tempo, metre, key, chords, sections, tracks); it is empty when nothing did. `changed_outside` counts notes and controller events only, and its description says so.
- **FR-005**: The lock and request sections MUST be offered by `studio branch diff` (request options `--request-tracks` and `--request-bars FROM-TO`) and keep every existing field and exit code of its report unchanged; without a request there is no request section.
- **FR-006**: The comparison MUST be read-only: no version, record or event is stored; old songs and their versions are read exactly as before.
- **FR-007**: Every list of the report MUST be in a fixed order: lock entries by kind (track, note, chord, section) then identity ascending; named outside events by track then bar ascending.

### Key Entities

- **Lock check**: per locked item, the identity, identical or changed, and the differing counts.
- **Request check**: the request, changed inside, took effect, changed outside and the named outside events.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted pair with two locked tracks untouched and one requested track edited, the report gives identical for both locked tracks and "took effect, 0 outside" (test `backlog.mg_3017.ac01_requested_changed_locked_identical`).
- **SC-002**: A planted pair with one locked controller event moved, and one in which only its value differs, is reported changed with 1 event, so it reads as a lock violation (test `backlog.mg_3017.ac02_planted_locked_change_rejected`).
- **SC-003**: A planted pair where the request did not change is reported "did not take effect"; a note of the requested track outside the requested bars is named outside (test `backlog.mg_3017.ac03_planted_request_unchanged_rejected`).
- **SC-004**: The diff report of a pair without locks or request is byte-identical to the report before this feature apart from the empty lock section and `region_locks_not_checked`.
- **SC-005**: Four notes made again with new ids are no change; a comparison by id only fails the test (test `backlog.mg_3017.ac04_new_ids_same_music`).
- **SC-006**: Two locked sections with one name are told apart, and both are identical when nothing is edited; a lookup by name fails the test (test `backlog.mg_3017.ac05_two_sections_one_name`).

## Assumptions

- "Events" are notes and controller events (program, controller, pitch bend, pressure) of a track; chords and sections are checked only where they are locked; with a request, `other_changes` names them when any of them changed.
- The bar range is 1-based and inclusive, as in the other studio commands, and is turned into positions with the older version's bar grid; a note is inside when its start lies in the range.
- The lock state is read from the older version: what was locked when the change was asked for.
