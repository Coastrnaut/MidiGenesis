# Feature Specification: ABC octave clefs, header values and large files are refused with their place

**Feature Branch**: `fix/recheck-import-1`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4064 (dependency MG-1600; re-check report MG-1600 G2, G3, G4). An ABC voice line `V:1 treble-8` (a usual
tenor or guitar voice; ABC 2.1 section 4.6 lets `clef=` be left out) imports every note an octave too high, with only a
"voice setting(s) left out" note, while `V:1 clef=treble-8` and `K:C treble-8` are refused. A bad header value such as
`M:4/3` is refused without the line it stands on. `mgl import` reads a file of up to 16 MiB before it refuses one above
the 1 MiB import limit.

## Clarifications

### Session 2026-12-22

- Q: Should an octave clef be refused or imported an octave lower (or higher) with a note? → A: Refused, for both
  spellings, as the MG-1600 contract refuses octave and transpose settings and as `clef=treble-8` is refused today
  (recommended: the conservative choice, no guessed pitch).
- Q: Does letter case matter for the octave rule? → A: No; any word that ends in `+8` or `-8` is refused, whatever the
  case of the clef name (recommended: the suffix alone changes the octave).
- Q: Which code and message does the size refusal use? → A: The import's existing size refusal ("the input is <n> bytes;
  limit is 1048576", code mgl.schema.too_large) and exit 4, only moved before the text is read (recommended: no new code).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An octave clef never shifts the song silently (Priority: P1)

A guitarist imports a tune whose voice line reads `V:1 treble-8`. The written music sounds an octave lower than written.
Today the import drops the word and every note comes out an octave too high; the spelling `clef=treble-8` is refused.

**Why this priority**: a silent octave error makes the imported part wrong with no warning.

**Independent Test**: import the tune with each spelling through `midigenesis mgl import`; both are refused with the same
message and the line; `V:1 treble` still imports.

**Acceptance Scenarios**:

1. **Given** a tune with `V:1 treble-8` on line 6, **When** it is imported, **Then** the import is refused with
   "'treble-8' changes the octave the voice sounds in and is not supported" naming line 6, and nothing is written.
2. **Given** the same tune with `V:1 clef=treble-8`, **When** it is imported, **Then** it is refused with the same message
   (with the word as written) and the same line.
3. **Given** `V:1 bass+8`, `V:1 treble+8` or `V:1 bass-8`, **When** imported, **Then** each is refused the same way.
4. **Given** `V:1 treble` or `V:1 clef=bass`, **When** imported, **Then** the tune imports as today.

---

### User Story 2 - A refused header value names its line (Priority: P2)

A person writes `M:4/3` by mistake on line 3. Today the import refuses it with the metre message but no place, so the
person must search the file.

**Why this priority**: every other refusal of the import names its place (MG-1600 FR-003); the header values do not.

**Independent Test**: import a tune with `M:4/3` on line 3; the refusal names line 3. Import a note list with
`"meter":[4,3]`; the refusal names `/meter`.

**Acceptance Scenarios**:

1. **Given** an ABC tune with `M:4/3` on line 3, **When** it is imported, **Then** the metre refusal names line 3.
2. **Given** a tune whose `Q:` value is refused by the plan's checks or whose `K:` value is refused by the reader, **When** imported, **Then** the refusal names
   the line of that field.
3. **Given** a note list with `"meter":[4,3]`, **When** imported, **Then** the refusal names the place `/meter`.

---

### User Story 3 - A file above the limit is refused before it is read in full (Priority: P3)

A person passes a 2 MiB file by mistake. The import limit is 1 MiB.

**Why this priority**: memory and time stay small, and the refusal says why at once.

**Independent Test**: `midigenesis mgl import` of a 2 MiB `.abc` file is refused by its size with the validation exit code,
before its text is read.

**Acceptance Scenarios**:

1. **Given** a 2 MiB `.abc` file, **When** it is imported, **Then** the import is refused with "the input is <n> bytes;
   limit is 1048576", exit 4, and nothing is written.
2. **Given** a file of exactly 1 MiB or less, **When** it is imported, **Then** the size check passes as today.

### Edge Cases

- `treble-8` written in upper or mixed case (`Treble-8`): refused the same way (the `+8`/`-8` ending decides).
- An octave word in a `K:` field (`K:C treble-8`): refused as today.
- `middle=` and other layout words of `V:` lines: imported as today.
- A JSON note list above the limit: refused by size in the same way (the check comes before the format is read).
- A file that is missing or unreadable: reported as today (no size refusal).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a `V:` line, any word that ends in `+8` or `-8`, with or without `clef=`, MUST refuse the import with
  "'<word>' changes the octave the voice sounds in and is not supported" and the line of the `V:` field; nothing is
  written.
- **FR-002**: Clef and layout words without an octave (`treble`, `bass`, `alto`, `tenor`, `perc`, `none`, `middle=`,
  `stafflines=`, `stem=`) MUST import as today.
- **FR-003**: A refusal that the plan's header checks give for an ABC header value (`M:`, `Q:`) MUST name the line of
  that field, and so MUST the reader's own refusal of a `K:` value; one given for a note list's `meter`, `tempo`, `key` or `ppq` MUST name its JSON place (`/meter`, `/tempo`,
  `/key`, `/ppq`). (`L:` is checked by the reader itself, whose refusals already name the line; so is every bad `K:` value,
  which therefore never reaches the plan's check.) As built, a well-formed mode without a scale in a note list is refused
  at the path `/key/mode`: its message does not begin with `/key:`, but the printed line shows the path.
- **FR-004**: `mgl import` MUST refuse a file larger than the import limit (1 MiB, 1048576 bytes) from its size, before its
  text is read, with the import's size message ("the input is <n> bytes; limit is 1048576", mgl.schema.too_large) and the
  validation exit code (4); nothing is written.
- **FR-005**: Imports that are accepted today MUST give the same plan text after the change.
- **FR-006**: The rules MUST be stated in the import's user reference (docs/mgl/README.md) and this feature's contract.
- **FR-007**: The checks run offline with no provider call and no spend, and include one test through the real
  `midigenesis mgl import` command with the planted fault `bare-octave-ignored` refused by the check: the check is given
  the result the old rule gives for `V:1 treble-8` (exit 0 and a plan written) and must fail on it.

### Key Entities

- **Octave word**: a clef word of a `V:` line ending in `+8` or `-8`.
- **Header place**: the line of an `M:`, `Q:`, `K:` or `L:` field, kept for its refusals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 octave spellings (`treble-8`, `clef=treble-8`, `bass+8`, `treble+8`, `bass-8`) are refused with the
  line; 0 notes are written for any of them.
- **SC-002**: 2 of 2 plain clefs (`treble`, `clef=bass`) still import with the same plan text as today.
- **SC-003**: `M:4/3` on line 3 is refused naming line 3; `"meter":[4,3]` is refused naming `/meter` (2 of 2).
- **SC-004**: A 2 MiB file is refused by its size (exit 4) without its text being read; a 1 MiB file passes the size check.
- **SC-005**: The planted fault `bare-octave-ignored` is refused by the check (1 of 1).

## Assumptions

- Refusing octave clefs, not importing them an octave lower, follows the MG-1600 contract ("octave or transpose settings"
  are refused) and the existing `clef=treble-8` refusal; carrying octave clefs is a possible later feature.
- The 1 MiB limit is the import limit of an MGL document named in the MG-1600 contract; it is not changed.
- MG-1600's spec folder is gated and is not edited; the rules go into this feature's contract and the user reference.
- The person reaches all three through `midigenesis mgl import`; that is the user's way tested.
