# Feature Specification: Musical, DAW and cost baselines

**Feature Branch**: `round8/mg-1005-1010-census` (group G2; spec folder `specs/1010-mg-1010-musical-daw-cost-baselines`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1010 (Round 8, handle F06-b, group G2, wave 1). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F06-AC04 (now, development input), R8F06-AC05 (after
the paid window, owner session) and R8F06-AC06 (after the X06 closeout), round8-master-plan.md section 6. Predecessor
MG-1009 (repeatable baseline). The musical baseline is the parity arm for the later musical features F13..F20.

**Staging.** This feature ships the musical baseline (AC04) now, on development input only. The DAW baseline (AC05)
runs after the paid window in an owner session with a real host; the cost baseline (AC06) runs after X06 on authorized
RC1 records. Until then their records state `not evaluated` with the reason. No provider call, no DAW host run, no
real_validation, no paid or registered run and no holdout access happens in this feature.

## Clarifications

### Session 2026-12-09

- Q: Which requested tempo and key does each development case use? → A: lofi_hiphop 82 BPM A:minor, pop 104 C:major,
  rnb 92 D:dorian, rock 128 E:minor, trap 140 F#:minor (seed 2026), in the committed case table.
- Q: What scale is a note measured against when the generator changes key inside the song? → A: Always the requested
  key; a generated key change shows up as out-of-scale notes. The file's key-signature and text events are generator
  metadata and are not read.
- Q: Does a large deviation fail the baseline? → A: No. The baseline records, it does not judge: any measured case
  exits 0; only a failed case (generation or reading) or an input error makes the run fail.
- Q: Where do the case table and the AC04-AC06 status record live? → A: Committed under
  `tests/governance/r8/musical_baseline/` (cases.tsv, status.tsv); generated MIDI and the record stay in the build tree.
- Q: How are note-name spellings with flats handled? → A: The case table uses sharp or natural spellings only (the CLI
  accepts them); the measurement accepts C, C#, Db, D, D#, Eb, E, F, F#, Gb, G, G#, Ab, A, A#, Bb, B.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Musical baseline with objective deviations (Priority: P1)

A musical engineer needs to know, before Round 8 changes the generators, how far today's output is from what was asked:
the requested tempo and key next to the tempo and pitches that are really in the file. The engineer runs the musical
baseline: each development case is generated offline with a requested tempo and key, the notes and tempo are read from
the MIDI file by the independent file-format reader (never from the plan, the project file or other metadata the
generator wrote about itself), and one record lists, per case, the request, the measured values and the deviations. No
single quality score is produced and nothing is claimed about how it sounds.

**Why this priority**: R8F06-AC04 is the musical reference that F13..F20 are compared with; without measured
deviations a later "improvement" could not be told from a change of request.

**Independent Test**: Run the musical baseline on the five development cases: each row pairs the request with measured
tempo, in-scale fraction and out-of-scale pitch classes; a planted file with a known tempo and known off-scale notes
gives exactly the expected deviations; the record has no quality score and says the material was not auditioned.

**Acceptance Scenarios**:

1. **Given** the built command-line tool and the five development cases (genre presets with a requested tempo and
   key), **When** the musical baseline runs, **Then** each case is generated once offline and its row lists the
   requested tempo and key, the file's tempo values, the tempo deviation in percent, the pitched note count, the
   fraction of pitched notes inside the requested scale and the out-of-scale pitch classes with their counts.
2. **Given** a planted MIDI file with a tempo of 100 BPM and 10 pitched notes of which 2 are off the requested scale,
   **When** it is measured against a request of 120 BPM in that key, **Then** the row shows a tempo deviation of
   -16.667% and an in-scale fraction of 0.800 with the two off-scale pitch classes named.
3. **Given** any record, **When** it is read, **Then** it contains no overall quality score, rank or grade, and its
   listener scope line reads `not auditioned (no listening in this baseline)`.
4. **Given** a file without any tempo event, **When** it is measured, **Then** the tempo is recorded as the MIDI default
   120 BPM marked `default (no tempo event)`, not as missing data treated as a match.
5. **Given** a case whose generation fails or whose file the independent reader cannot read, **When** the baseline
   runs, **Then** the case is recorded `failed (<why>)` and the run exits non-zero.

---

### User Story 2 - DAW baseline staged for an owner session (Priority: P2)

The owner later imports the current sample into a real DAW and records what happened. Until that session, the
baseline must say plainly that no host was used.

**Why this priority**: R8F06-AC05 needs a real host and the owner; fabricating it is forbidden, so the record of
"not evaluated" is the deliverable now.

**Independent Test**: The baseline status record lists AC05 as `not evaluated (after the paid window, owner session
with a real host)` and names the operator checklist fields the session will fill.

**Acceptance Scenarios**:

1. **Given** no owner session has happened, **When** the status record is read, **Then** AC05 is `not evaluated` with
   the reason, and no host name, version or result appears.
2. **Given** the operator checklist fields (host and version, import method, export artifact hash, note and timing
   differences, unsupported metadata, operator), **When** a later session fills them, **Then** an unavailable host is
   recorded `unverified`, never as a pass.

---

### User Story 3 - Cost baseline staged after X06 (Priority: P3)

After the X06 closeout the owner wants the per-attempt and per-success cost of the RC1 runs, with retries and uncertain
charges shown. Until X06 the record must say it has not been computed.

**Why this priority**: R8F06-AC06 depends on closed RC1 records; computing it earlier would read incomplete or
restricted data.

**Independent Test**: The status record lists AC06 as `not evaluated (after X06 closeout; authorized RC1 spend and
attempt summaries only)`.

**Acceptance Scenarios**:

1. **Given** X06 has not closed, **When** the status record is read, **Then** AC06 is `not evaluated` with the reason
   and no spend figure appears.
2. **Given** the later computation, **When** a charge cannot be matched to an attempt, **Then** it is recorded
   `uncertain`, never dropped or counted as zero.

### Edge Cases

- A requested key that names an unsupported mode is an input error (exit 2), not a silent major scale.
- Drum notes (MIDI channel 10) are not pitched and are excluded from the scale measurement; their count is recorded.
- A file with no pitched notes records note count 0 and in-scale fraction `n/a`.
- Several tempo events are all listed; the deviation uses the first tempo in effect at tick 0 and the record notes how
  many tempo changes follow.
- The same case listed twice in the case table is an input error (exit 2).
- The measured file must be the one just generated; a stale file left from an earlier run is removed before
  generation.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The musical baseline MUST generate each development case once, offline (no provider, no network, no
  paid call), with the case's preset, requested tempo, requested key and seed 2026.
- **FR-002**: The development cases MUST be the five development genre presets with their requested tempo and key:
  lofi_hiphop 82 A:minor, pop 104 C:major, rnb 92 D:dorian, rock 128 E:minor, trap 140 F#:minor, named in the committed
  case table `tests/governance/r8/musical_baseline/cases.tsv`; no holdout or registered experiment input is read.
- **FR-003**: Tempo and notes MUST be read from the generated MIDI file by the independent file-format reader (MG-861
  oracle reader); the project file, plan or any generator metadata MUST NOT be read.
- **FR-004**: For each case the record MUST list: case, preset, requested tempo, requested key, measured first tempo
  (BPM, three decimals, or `default (no tempo event)`), tempo change count, tempo deviation in percent (three
  decimals), pitched note count, drum note count, in-scale fraction (three decimals or `n/a`), out-of-scale pitch
  classes with counts (`NAME:count` joined by `;` in pitch-class order, sharp names, `-` when none), and status
  `measured` or `failed (<why>)`.
- **FR-005**: Supported modes MUST be major, minor, dorian, phrygian, lydian, mixolydian, locrian and harmonic_minor;
  other modes are an input error.
- **FR-006**: The record MUST NOT contain an overall quality score, rank or grade, and MUST state the listener scope
  `not auditioned (no listening in this baseline)`.
- **FR-007**: The record MUST name the build identity (the tool's `--version --json` line and binary SHA-256) as in
  MG-1009, so musical baselines of different builds are never presented as one.
- **FR-008**: A status record MUST list AC04 as measured (with the record's name) and AC05 and AC06 as `not evaluated`
  with their reasons until their sessions happen.
- **FR-009**: The DAW baseline (AC05) MUST NOT be run or simulated in this feature; its later record fields are named:
  host and version, import method, export artifact SHA-256, note differences, timing differences, unsupported metadata,
  operator, status (`verified`, `unverified` or `not evaluated`).
- **FR-010**: The cost baseline (AC06) MUST NOT read RC1 spend, attempts or holdout material in this feature; its later
  record fields are named: source references, attempts, successes, retries, per-attempt and per-success cost
  distribution, uncertain charges, assumptions.
- **FR-011**: The measurement MUST have planted self-test cases (known tempo, known off-scale notes, drums, no tempo
  event, no pitched notes, unsupported mode, unreadable file, duplicate case) and a CTest driver over the five cases.
- **FR-012**: Outputs MUST be deterministic TSV with a schema line and no absolute checkout path.
- **FR-013**: The scale reference MUST be the requested key for the whole file; key-signature and text events in the
  file are not read. A measured case exits 0 whatever its deviation; only failed cases (exit 1) and input errors
  (exit 2) fail the run.
- **FR-014**: Every status record row MUST carry `needs_review yes`: sign-off comes later under Q-R8-2 and this
  feature never certifies its own baseline.

### Key Entities

- **Case table** (`mg.musical_cases/1`): case, preset, tempo, key.
- **Musical baseline record** (`mg.musical_baseline/1`): build identity, listener scope line and one row per case
  with the FR-004 columns.
- **Status record** (`mg.f06b_status/1`): acceptance id, status, reason or record name, needs_review.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All five development cases are measured with every FR-004 column filled (or explicitly `n/a`/`default`).
- **SC-002**: On planted files the tempo deviation and in-scale fraction equal the hand-computed values exactly to three
  decimals.
- **SC-003**: 0 records contain a quality score, rank or grade; 100% carry the listener scope line.
- **SC-004**: AC05 and AC06 are recorded `not evaluated` with reasons; 0 DAW host runs, provider calls or RC1 reads
  happen.
- **SC-005**: Two runs on the same build give byte-identical records.

## Assumptions

- The requested keys use the command-line tool's `NOTE:mode` form; the CLI accepts `--tempo` and `--key` with presets.
- Pitched notes are channel messages note-on with velocity above 0 on channels other than 10 (index 9).
- Tempo deviation = (measured − requested) / requested × 100.
- The case table and the status record live under `tests/governance/r8/musical_baseline/` (F06 Q1 default: test
  data, not docs); the generated MIDI and the record stay in the build tree.
- The operator checklist for AC05 and the cost fields for AC06 are named here; their tools come with the sessions.
