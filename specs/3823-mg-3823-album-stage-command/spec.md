# Feature Specification: Album stage command

**Feature Branch**: `feat/g-album-stage`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3823, split from MG-1161 (album stage contract). "The released command for the album-stage record of MG-1161, with
the hook fingerprints, the holdout path rule and the judged key relation."

## Clarifications

### Session 2026-12-21 (reversible defaults, no question asked)

- Q: Do the new fields go into the passed record version or a new one? → A: Into a new one, `mg.album.stage/2`, as MG-1161 FR-011
  demands. The reader accepts both versions.
- Q: Which keys decide a declared key relation? → A: The keys stated by the songs, which the record lists. So the result can be
  checked from the record alone. `studio album relations` judges the key estimated from the notes; it stays as it is.
- Q: Which figures are hooks? → A: Those of the hook links between songs (MG-1879): six notes, stated at least twice, no album
  motif, the four most frequent.
- Q: Which help shows the fields? → A: `studio album stage --help`, as text, and the same texts in the command catalogue.
- Q: What does the holdout rule cover? → A: The project, the song file and the output file, by name. The folder is never opened to
  find out.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write the record of an album with the released program (Priority: P1)

A researcher checks declared album constraints against the songs that were made. They may use released programs only. With one
command they get the album-stage record of an album revision: what the album declares, what the songs hold, and per join between
two songs whether the declared tempo band and key relation hold.

**Why this priority**: without a command the record exists only inside tests, and nobody can cite it.

**Independent Test**: run the command on a stored album, write the record to a file and read the file with the record reader.

**Acceptance Scenarios**:

1. **Given** a project with an album, **When** the command runs with an output file, **Then** the file holds one record that the
   record reader accepts, and it describes the album revision that was asked for.
2. **Given** an album with an older revision, **When** that revision is named, **Then** the record describes the older revision.
3. **Given** the same album and program, **When** the command runs twice, **Then** both files are equal byte for byte.
4. **Given** a join with a declared key relation, **When** the realised keys keep it, **Then** the record says `holds`; **When**
   they do not, **Then** it says `violated`; without a declared relation it says `undeclared`.
5. **Given** two songs with the same hook, one a whole tone higher, **When** the record is written, **Then** both songs list the
   same hook fingerprint. A song with another hook lists another one.

---

### User Story 2 - Know what every field means (Priority: P1)

The researcher asks the command for help and reads, in plain words, what each field of the record means.

**Why this priority**: the record is evidence; a reader must know what each value is.

**Independent Test**: list every field of a real record and look each one up in the help.

**Acceptance Scenarios**:

1. **Given** the released program, **When** the help of this command is shown, **Then** it has one line for every field that a
   record can hold, and no line for a field that does not exist.

---

### User Story 3 - The sealed holdout stays sealed (Priority: P1)

The command refuses every path inside the sealed holdout folder before it reads or writes anything.

**Why this priority**: a holdout album that is read once can never serve as a holdout again.

**Independent Test**: give a made-up path that has the folder's name; no real holdout folder is touched.

**Acceptance Scenarios**:

1. **Given** a project path or an output path inside a folder with the holdout's name, **When** the command runs, **Then** it is
   refused, the reason names the holdout rule, nothing is opened and nothing is written.

### Edge Cases

- The workspace has no album: refused as by the other album commands.
- A song of the album has no version yet: its realised part is `missing`, and so are the results of its joins.
- A declared relation `free`: nothing is demanded, so the key result is `undeclared`, never `holds`.
- A song has no figure that is stated twice: its list of hook fingerprints is empty.
- A figure of an album motif is no hook: motifs are meant to return.
- The output file exists: refused unless overwriting is asked for.
- A trial run (`--dry-run`) writes no file.
- A record written by an older program version: still readable and never rewritten.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST offer `studio album stage`, which builds the album-stage record of the newest album revision, or of
  the one named with `--album`, and shows it in its answer.
- **FR-002**: With `--out FILE` the command MUST write the record in its one canonical form, so that the record reader accepts the
  file as it is.
- **FR-003**: The record MUST hold per realised song the fingerprints of its hooks. A fingerprint MUST NOT change when the song is
  transposed or its tempo changes, and MUST differ for another figure.
- **FR-004**: The record MUST hold per join the result of the declared key relation: `holds`, `violated`, `undeclared` or
  `missing`. It is judged on the last key of the first song and the first key of the next song, as listed in the record.
- **FR-005**: The record MUST hold per song the declared and the realised title.
- **FR-006**: The new fields MUST have a new record version. Records of the first version MUST stay readable, unchanged.
- **FR-007**: The reader MUST refuse a record whose key result does not follow from its keys, or that lacks a new field.
- **FR-008**: The command's help MUST explain every field of the record in plain words. The explanations MUST be checked against
  a real record in both directions.
- **FR-009**: The command MUST refuse project, song and output paths inside the sealed holdout folder or its backup before it opens
  or writes anything. Upper and lower case, relative paths and both kinds of slashes MUST make no difference.
- **FR-010**: The command MUST NOT change the album or the songs, MUST NOT contact a provider or a network, and MUST NOT make a
  quality claim.

### Key Entities

- **Hook**: a figure of six notes that its song states at least twice and that no album motif holds; at most four per song.
- **Hook fingerprint**: a short code of the figure's intervals and timing steps.
- **Key result**: the outcome of one join's declared key relation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the fields of a real record have a line in the help; a planted missing line is noticed.
- **SC-002**: 100% of the tested spellings of a holdout path are refused; a planted accepted path is noticed.
- **SC-003**: A written record is read back and gives the same bytes.
- **SC-004**: A hook copied a whole tone higher gives the same fingerprint in both songs, and other hooks give others.
- **SC-005**: The stored record of the first version reads and writes back unchanged.

## Assumptions

- The hook is the one the product already uses for hook links between songs (MG-1879). The comparison against a threshold stays
  with the near-duplicate guard; the record only lists fingerprints.
- The holdout rule is tested with a made-up folder name only.
- Depends on MG-1161. The 14 planted cases are MG-3824.
