# Feature Specification: Check a song against the brief form (MG-1968)

**Feature Branch**: `feat/g012-mgl`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "Song brief form check: check a song against the brief form. AC-2: The check confirms key, tempo and metre exactly, section count in range and length within tolerance. Test ai.brief_form_check [fail: A wrong metre passes.]" Source CAP-0411 (part 2), actor system, artifact MGL plan and diagnostics.

## Clarifications

### Session 2026-12-19

- Q: What is the song's length? → A: The time in seconds from the start to the song's end (the later of the last note end and the last section end), through the song's own tempo map.
- Q: Are mode names compared literally? → A: Case-insensitively, with minor = aeolian and major = ionian treated as the same mode; any other difference fails.
- Q: Which error codes does a bad brief form get? → A: `brief_form.field` (unknown field), `brief_form.type` (wrong JSON type), `brief_form.value` (bad key, metre, range or number), `brief_form.empty` (no checkable field), `brief_form.schema` (a schema other than mg.brief_form/1).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song has the form the brief asked for (Priority: P1)

A person (or an AI run) asks for a song in D minor at 96 BPM in 3/4, with 4 to 6 sections and about three minutes long. When a song comes back, the product checks it against that brief form and says, field by field, whether it was met: key, tempo and metre must match exactly; the number of sections must be within the range; the length must be within the tolerance. A song in 4/4 when 3/4 was asked fails on the metre.

**Why this priority**: It is the whole capability; a form mismatch is the most basic brief failure.

**Independent Test**: Planted songs are checked against planted brief forms (`ai.brief_form_check`); a wrong metre fails.

**Acceptance Scenarios**:

1. **Given** a brief form (D minor, 96 BPM, 3/4, 4..6 sections, 180 s) and a song that matches it, **When** checked, **Then** every stated field is `pass` and the result is `pass`.
2. **Given** the same brief and a song in 4/4, **When** checked, **Then** `meter` is `fail` (requested 3/4, delivered 4/4) and the result is `fail`.
3. **Given** a song at 97 BPM, **Then** `tempo` fails; in D major, **Then** `key` fails; with 3 sections, **Then** `sections` fails; at 230 s, **Then** `length` fails.
4. **Given** a brief form that states only the tempo, **When** checked, **Then** the other fields are `not_stated` and never make the result fail.

### Edge Cases

- A song that changes metre after the opening: the metre must equal the brief at every metre of the song; one different metre fails.
- A song that changes tempo later: only the opening tempo is compared; the number of tempo changes is reported.
- A song without a declared key or opening tempo (imported MIDI without those events): the field fails with delivered "not declared".
- A brief form with no field, an unknown field, a bad key or metre text, min greater than max, or a negative length: refused with a clear error code.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A brief form MUST be readable from a JSON object `mg.brief_form/1` with optional fields `key` ("D minor"), `tempo` (BPM), `meter` ("3/4"), `sections` ({`min`, `max`}, either may be left out), `length_seconds` and `length_tolerance_seconds`; at least one of key, tempo, meter, sections or length_seconds; unknown fields refused.
- **FR-002**: The check MUST compare the song's declared opening key (tonic and mode) with the brief key exactly.
- **FR-003**: The check MUST compare the song's opening tempo with the brief tempo at MIDI resolution (the same microseconds per quarter note).
- **FR-004**: The check MUST compare every metre of the song with the brief metre; any difference fails.
- **FR-005**: The check MUST count the song's sections and pass when the count is within the stated min..max (inclusive).
- **FR-006**: The check MUST compare the song's length in seconds with the target and pass when the difference is at most the tolerance (default 10% of the target).
- **FR-007**: Each field MUST report `pass`, `fail` or `not_stated` with the requested and delivered values; the result is `fail` when any field fails, else `pass`.
- **FR-008**: The check MUST be deterministic, offline and Qt-free, and change no existing output.

### Key Entities

- **Brief form**: key, tempo, metre, section range, target length, length tolerance (each optional).
- **Form verdict**: overall status, fields (field, status, requested, delivered), tempo changes count.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted songs, every one-field mismatch (key, tempo, metre, sections, length) is reported as exactly that field failing.
- **SC-002**: A wrong metre never passes, including a metre change later in the song.
- **SC-003**: Unstated fields never make the result fail.

## Assumptions

- "Exactly" for tempo means the same MIDI tempo value (microseconds per quarter note), the resolution a song can hold.
- The key compared is the song's declared key, not a key estimated from the notes (the notes-only verdict stays the adherence instrument's job, MG-1054).
- The check is a library function; wiring it into a CLI command or MCP tool is not part of this id.
- The related Music ids grouped with this one (brief adherence group) keep their own acceptance.
