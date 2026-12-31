# Feature Specification: Proposal decision and change kind shown apart (MG-3014)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3014: "New capability workspace-locks: proposal-status. Staged, accepted, note-changed and sound-changed states shown apart; planted run where it does not hold (test must reject)." The ledger states this sentence seven times (AC-1 to AC-7, source rows CX015-0091, CX015-0107, CX015-0112, CX016-0054, CX016-0099, CX016-0127 and CX016-0148); it is one capability here, and FR-001 to FR-006 cover all seven.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Which version is a proposal compared with to find its change kind? → A: The base revision its staged record names (the main head the role run started from); when a record has none, the candidate's first parent (FR-002).
- Q: Is a track rename a sound change? → A: No. A rename alone is "other": it changes neither which notes play nor how they sound (FR-002).
- Q: Does the change kind say whether the proposal still fits the current song? → A: No. Staleness is MG-3050's `studio proposals check`; this report only says what the candidate changes against its own base (out of scope).
- Q: Must the list compute the change kind for every proposal? → A: Yes, for every proposal the list returns after the `--state` filter; reading stays within the existing proposal limits (FR-006).
- Q: Does the musical tool server get a proposal read? → A: No. It has none today (the studio role runs stage proposals; the person decides in the studio or by command); the shared report serves `list`, `show` and the studio window (FR-005).

### Session 2026-12-30 (research's sentences, RAA; the finding was read again against ede17c2281)

- Q: Is the generator that wrote a part a sound change? â†’ A: No. `engine` only says which generator wrote the part, and no renderer uses it; it is "written_by" among the other changes. The group label is "track_groups" (FR-002).
- Q: May "other" come without a name? â†’ A: No. The source route and notes with only a new number are named; two versions that are not identical never read "nothing" (FR-002, FR-003).
- Q: Is a tempo change just "song"? â†’ A: No. Changed song settings are listed by name (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tell a waiting proposal from an accepted one, and a note change from a sound change (Priority: P1)

An assistant role has proposed several changes to the song. The musician lists the proposals and sees, for each one, two
separate facts: its decision (still waiting, accepted into the song, or rejected) and what it changes compared with the
version it was made on (the notes, only the sound of a track such as its instrument, channel, controllers or mute, both,
or nothing). A proposal that only swaps the bass instrument is never shown as if it rewrote the bass line, and a waiting
proposal is never shown as if it were already in the song.

**Why this priority**: It is the whole acceptance (AC-1 to AC-7).

**Independent Test**: A song with four proposals: one waiting that changes notes, one waiting that changes only a track's
instrument, one accepted that changes both, and one rejected that changes nothing. The list shows four different
combinations, each matching what was planted; a planted report that merges the decision and the change kind into one word,
or calls the instrument swap a note change, is rejected by the test.

**Acceptance Scenarios**:

1. **Given** a waiting proposal whose candidate changes notes only, **When** the musician lists proposals, **Then** it shows decision "staged" and change "notes".
2. **Given** a waiting proposal whose candidate changes only a track's instrument, channel, controllers, mute or solo, **When** it is listed, **Then** it shows decision "staged" and change "sound", with the changed sound fields named.
3. **Given** a proposal that was accepted, **When** it is shown, **Then** its decision is "accepted" with the version it was accepted into, and its change kind is still the one of the candidate against its base, not of anything committed later.
4. **Given** a rejected proposal, **When** it is shown, **Then** its decision is "rejected" and its change kind is still reported, so the musician can see what was turned down.
5. **Given** a proposal whose candidate cannot be read (missing or damaged stored version), **When** it is shown, **Then** its decision is shown as recorded and its change kind is "unknown" with the reason; it is never guessed as "notes" or "nothing".

---

### User Story 2 - Same answer on every surface (Priority: P2)

A script reads the proposals through `studio proposals list` and `show`, and the musician in the studio window. Both see the
same decision and the same change kind for the same proposal, because both read one shared report.

**Why this priority**: The rule of a single durable workspace: one answer, read from the stored versions, not computed
differently per surface.

**Independent Test**: Read one song's proposals through `list` and through `show` for each id; the decision and change fields
are byte-identical, and they equal the shared report computed directly from the workspace.

**Acceptance Scenarios**:

1. **Given** the same song, **When** its proposals are read by `list` and by `show`, **Then** both give the same decision and change kind for each proposal.
2. **Given** the studio window's proposal list (a split for the studio window slot), **When** it shows a proposal, **Then** it uses the same two fields, as two separate labels.

### Edge Cases

- A song without proposals: an empty list, as before.
- A proposal record written before this feature (no stored change kind exists in any record; it is always computed) reads with the old fields unchanged and the new fields added.
- A candidate that only changes chords, sections, song settings or locks and no notes or sound: change "other", with the changed categories named; never "nothing".
- A note change on a track whose sound also changed: change "both".
- A record that names no base revision and whose candidate has no first parent: change "unknown" with the reason "no base version".
- Reading the report stores nothing: no version, event, decision or refusal record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1..AC-7): Every proposal report MUST carry its decision (staged, accepted or rejected, from the latest decision record, as today) as one field and its change kind as a separate field; neither is derived from the other.
- **FR-002** (AC-1..AC-7): The change kind MUST be computed by comparing the stored candidate with the base revision its staged record names (its first parent when the record names none), by stable note and track identity: "notes" when any note is added, removed, moved or altered and no track sound field changed; "sound" when only track sound fields changed. Sound fields are channel, controls, program, muted and solo. A changed engine is the other category "written_by", a changed group "track_groups"; neither makes a proposal sound or both; "both" when both changed; "other" when only chords, sections, song settings, rules, locks, the plan or track names changed; "nothing" is given only when both content hashes are equal; when no difference is named but the hashes differ, the kind is other with the name "unnamed"; "unknown" with a reason when either side cannot be read.
- **FR-003** (AC-1..AC-7): The report MUST give the counts behind the change kind: notes changed, tracks whose sound changed with the changed sound fields named (tracks by id, fields by name, both ascending), and the other categories changed (by name, ascending). Other also names source_route and renumbered_notes. Changed song settings are listed by name (tempos, meters, key, key_changes, ppq, title, setting names) in song_fields, ascending.
- **FR-004**: For an accepted proposal the report MUST also name the version it was accepted into; the change kind still describes the candidate against its base.
- **FR-005**: `studio proposals list` and `studio proposals show` MUST give identical decision and change fields, from one shared report. The musical tool server has no proposal read today and this feature adds none. The studio window's proposal list shows the same two fields as separate labels (a split for the studio window slot).
- **FR-006**: The report MUST be read-only: it stores nothing, changes no version, no record and no refusal, and every existing field and refusal code of the proposal commands stays as it is. The new fields hold revision ids, counts and field names only: no task text beyond what the report already shows, no transcript, no credential. A filter by decision (`--state`) keeps working as before, and the change kind is computed for every proposal the filtered list returns.

### Key Entities

- **Proposal decision**: staged, accepted or rejected, the time and, when accepted, the version it went into.
- **Proposal change**: the kind (notes, sound, both, other, nothing, unknown), the counts behind it and, when unknown, the reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a planted song with one proposal of each decision and each change kind, 100% of the reported pairs match what was planted (test `backlog.mg_3014.ac01_decision_and_change_apart`). The planted song also holds a proposal with an unreadable candidate and one with no base version; each reads unknown with its own reason.
- **SC-002**: One and the same sound change that waits, was accepted and was rejected has the same change field each time, also after a later version of main; a report that lets the decision or a later version into the change fails (test `backlog.mg_3014.ac02_planted_collapse_rejected`).
- **SC-003**: `list`, `show` and the shared report give the same decision and change fields for every proposal of the planted song (test `backlog.mg_3014.ac03_surfaces_agree`).
- **SC-004**: The number of versions and events of the workspace is the same before and after reading the report, and a proposal record written before the feature reads with every old field unchanged.

## Assumptions

- Out of scope: whether a waiting proposal still fits the current song (MG-3050 `studio proposals check`).

- "Sound" means the track fields that change how existing notes sound and not which notes play: instrument (program), channel, controller events, mute and solo. Track name changes alone are "other" (cosmetic). The drum track follows the same rule: changed drum notes are "notes".
- The studio window's two labels (last sentence of FR-005) need an MG id of their own; none exists yet. Until one is allocated that sentence stays open.
- The base of a proposal is the version its record names (base revision); the candidate is the stored candidate version.
- No new stored field: the change kind is computed on every read, so old projects and records replay unchanged.
