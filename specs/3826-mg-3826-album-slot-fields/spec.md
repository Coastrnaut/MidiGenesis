# Feature Specification: Album slot fields

**Feature Branch**: `feat/g-album-stage`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3826: "each album slot can state brightness, metre, form template, length, album motif and transform; each stated field
is checked on the song and reported as pass, fail or not measured; an album without these fields is stored and read back byte for
byte."

## Clarifications

### Session 2026-12-21 (autonomous, reversible defaults)

- Q: Does "length" mean bars or minutes? → A: Bars. A planned time in minutes would change with the tempo, which the slot states already.
- Q: May a length be a little off? → A: No. The musician states a whole number of bars and reads the found number when it differs.
- Q: Must the section names match the form template too? → A: No, the types and their order only; names and bar counts are the song's own.
- Q: Which transform results when a song states a motif in several forms? → A: The stated form must be among them; the report lists all.
- Q: Where is the report shown? → A: In the album check of the studio commands. The older `midigenesis_ws album check` stays as it is.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Say what a slot needs and see whether the song does it (Priority: P1)

A musician plans an album: the opener is bright, in 4/4, 88 bars, and states the album motif upside down. After writing the song they
ask the album check, which says for each of these wishes whether the song meets it, misses it or cannot be measured yet.

**Why this priority**: this is the feature.

**Independent Test**: store an album with all six fields for one slot, add a song that meets them and one that misses each, and read
the check.

**Acceptance Scenarios**:

1. **Given** a slot with all six fields and a song that meets them, **When** the album is checked, **Then** each field is `pass`, with
   the wanted and the found value.
2. **Given** a stated field that the song misses, **When** the album is checked, **Then** that field is `fail`, the other fields keep
   their result and the album check as a whole is `fail`.
3. **Given** a slot without a song, **When** the album is checked, **Then** each stated field is `not_measured`, never `pass`.

---

### User Story 2 - Old albums stay as they are (Priority: P1)

An album that states none of these fields is stored, read and checked exactly as before.

**Why this priority**: stored albums are the user's work.

**Independent Test**: read an album without the fields, write it, compare the bytes; compare the check's answer.

**Acceptance Scenarios**:

1. **Given** an album without the fields, **When** it is stored and read back, **Then** the bytes are the same.
2. **Given** the same album, **When** it is checked, **Then** the answer has no part about slot fields.
3. **Given** an album with some fields, **When** it is stored and read back, **Then** exactly the stated fields are there.

### Edge Cases

- A song that changes its metre meets a stated metre only when every metre in it is the stated one.
- A song without a pitched note has no brightness: `not_measured`.
- An album motif with fewer than three pitched notes cannot be searched: motif and transform are `not_measured`.
- A song without sections cannot be compared with a form template: `not_measured`. Its length is still measured.
- A value outside the rules (an unknown template, a motif that the album does not have, a transform without a motif) is refused when
  the album is stored, with the slot and the field named.
- Removing a motif from the album while a slot still states it is refused.
- When an album is put in another order, a slot's fields go with its song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every slot of an album MUST be able to state each of the six fields of the table on its own.
- **FR-002**: A value that the table does not allow MUST be refused before anything is stored.
- **FR-003**: Each stated field MUST be reported as `pass`, `fail` or `not_measured`, with the wanted value, the found value and, for
  `not_measured`, the reason. A field that is not stated MUST NOT be reported.
- **FR-004**: A `fail` MUST make the outcome of the album check `fail`. `not_measured` MUST NOT, and MUST NOT count as kept.
- **FR-005**: An album without the fields MUST keep its stored bytes, and its check answer MUST stay the same.
- **FR-006**: Adding a song to a planned slot and putting the album in another order MUST keep the stated fields.
- **FR-007**: The report MUST say that it compares a plan with a song and is no judgement of quality.

| Field | Allowed values | Kept when |
|---|---|---|
| `brightness` | `dark`, `middle`, `bright` | the mean pitch of all pitched notes, each weighted by its length, is below 52 (dark), from 52 to below 62 (middle), or 62 and above (bright) |
| `metre` | a metre such as `7/8` | the song starts in it and never leaves it |
| `form_template` | the main name of one of the program's form templates; its other names are refused, so that one album has one spelling | the types of the song's sections are those of the template, in order |
| `bars` | 1 to 2048 | the song has exactly this many bars |
| `motif` | the name of a motif of the album | the motif is found in a pitched part of the song |
| `transform` | `prime`, `transposition`, `inversion`, `retrograde`, `retrograde_inversion`, `scaled`; only together with `motif` | the motif is found in this form |

The forms: `prime` at its own pitch, `transposition` the same steps at another pitch, `inversion` upside down, `retrograde` backwards,
`retrograde_inversion` both, `scaled` any of them with all note distances longer or shorter by one factor.

### Key Entities

- **Slot fields**: up to six stated values of one album slot.
- **Slot report**: per slot and stated field: wanted, found, outcome, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the six fields, one song that meets it gives `pass` and one that misses it gives `fail`.
- **SC-002**: 100% of the stated fields of a slot without a song are `not_measured`.
- **SC-003**: An album without the fields has the same stored bytes and the same check answer as before the change.
- **SC-004**: A check that reports a missed field as `pass` is noticed by the test.

## Assumptions

- No measure of brightness existed in the program. The mean pitch is a stand-in: notes have no sound colour. The two limits are
  a first default, not calibrated on songs.
- A slot is an entry of the album's track list, so its fields move with its song (the entry also holds title, key and tempo).
- The fields are written in the album file (`studio album create --file`, `midigenesis_ws album set --file`). A form in the studio
  window is not part of this feature.
- The plan for generating a song from these fields is not part of this feature; it checks songs that exist.
- Depends on MG-2599 (album motif rule) and MG-630 (motif search).
