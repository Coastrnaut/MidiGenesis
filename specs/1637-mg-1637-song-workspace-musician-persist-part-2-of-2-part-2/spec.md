# Feature Specification: Reference licence declarations saved and exported with the song

**Feature Branch**: `feat/g007-workspace`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1637 (ledger AC-2): "A reference's licence declaration (who declared, URL and date) is saved with the song
and exported with it." Test `backlog.cap_0229.ac02_licence_declaration_persisted`. Fail: the declaration is lost on save.
Source idea: keep each reference and licence declaration with declarer, source URL and date in the workspace and export
it with the song (a datasheet-style origin record).

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Is the declaration written into the exported MIDI file too? → A: No. A standard MIDI file has no agreed place for
  it; the MIDI export stays byte-identical. The project file, song text, archive and bundle carry it.
- Q: Who counts as "the person" on the command line? → A: The command line acts for the person (as for every other
  command-line edit); the assistant tool server acts as an agent and is refused.
- Q: Is the date checked against today? → A: No; any real calendar date is accepted (a declaration may be recorded
  later than it was made).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Record where a reference came from and under which licence (Priority: P1)

A musician used a reference while making a song (for example a public-domain melody or a loop pack they hold a licence
for). They record a declaration: what the reference is, its licence, who declares it, the source address and the date.
The declaration becomes part of the song's next stored version and stays with every later version, the project file,
the archive and the exports.

**Why this priority**: without a saved record the origin of a reference is lost on save, and a song cannot be shared with
its origin attached.

**Independent Test**: record a declaration in a song workspace, read the newest version back, save and reopen the
project file, export the song; the declaration is equal in each.

**Acceptance Scenarios**:

1. **Given** a song workspace, **When** the person records a declaration, **Then** a new version stores it, and reading
   the song back gives the same reference, licence, declarer, address and date.
2. **Given** a song with a declaration, **When** it is saved as a project file and opened again, **Then** the
   declaration is unchanged.
3. **Given** a song with a declaration, **When** it is exported as a project file, a song text (JSON) or a bundle,
   **Then** the export carries the declaration; the bundle's manifest lists it on its own.
4. **Given** a later edit of the notes, **When** it is stored, **Then** the declaration is still there.
5. **Given** two declarations, **When** both are recorded, **Then** both are kept in the order recorded.

---

### User Story 2 - Only valid declarations by the person are stored (Priority: P2)

**Why this priority**: an origin record is only useful when its fields are complete and it was made by the person.

**Acceptance Scenarios**:

1. **Given** a declaration with an empty field, an address that is not a web address (http or https), or a date that is
   not a real calendar date, **When** it is recorded, **Then** it is refused with a message naming the field and nothing
   is stored.
2. **Given** a declaration prepared against a version that is no longer the newest, **When** it is recorded, **Then** it
   is refused as out of date and nothing is stored.
3. **Given** an assistant (agent) tries to record a declaration, **When** it is recorded, **Then** it is refused: only the
   person declares licences.
4. **Given** the song has locked material, **When** a declaration is recorded, **Then** it is stored (a declaration
   changes no note, chord or track) and the locks are unchanged.

### Edge Cases

- A song made before this feature has no declarations: listing shows none, and every export is as before.
- The same reference declared twice is kept twice (a newer declaration does not erase the earlier one); there is no
  removal in this feature.
- At most 64 declarations per song; the 65th is refused.
- A stored declaration that was damaged by hand in a project file is reported as unreadable when listed; the song still
  opens.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A declaration MUST hold: reference (1..200 characters), licence (1..300), declared by (1..100), source
  address (an http or https address, at most 2000 characters, no spaces) and date (a real calendar date, YYYY-MM-DD);
  no field may contain control characters.
- **FR-002**: Recording a declaration MUST store exactly one new version of the song that differs from the previous one
  only by the added declaration (notes, locks and the attached or detached state of its plan are unchanged), through the song workspace, with the version the person read; an out-of-date version is
  refused.
- **FR-003**: Only the person may record a declaration; an assistant is refused and nothing is stored.
- **FR-004**: Declarations MUST be kept, in order, in every later version, in the project file, in the song text (JSON)
  export, in the portable archive and in the export bundle; the bundle's manifest MUST list them.
- **FR-005**: The command line MUST list the declarations of a branch and record a new one with all five fields and the
  base version, in text and JSON.
- **FR-006**: Songs without declarations MUST export exactly as before; the MIDI file export never carries declarations.
- **FR-007**: At most 64 declarations per song.

### Key Entities

- **Reference licence declaration**: reference, licence, declared by, source address, date.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 4 of 4 places (new stored version, reopened project file, song text export, bundle manifest) the five
  fields are equal to what was recorded; the portable archive carries the stored versions unchanged (MG-353), so it
  carries them too.
- **SC-002**: 0 versions stored by any refused declaration (invalid field, out of date, assistant, 65th).
- **SC-003**: An export of a song without declarations has no declaration entry, so its bundle manifest and song text
  are byte-identical to the same export before this feature.

## Assumptions

- The record's test name `backlog.cap_0229.ac02_licence_declaration_persisted` is used for the new check.
- The declaration is the person's statement; MidiGenesis does not check the address or the licence online (offline
  default) and never fetches the address.
- Removing or editing a declaration is left to a later id; history keeps every version anyway.

## Dependencies

MG-322 (workspace service), MG-353 (portable archive), MG-1060 (provenance rights in song metadata).
