# Feature Specification: MG-2318 export package disclosure sidecar, tempo lead-in and DAW warnings

**Feature Branch**: `feat/r7-g091-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2318 (extends passed MG-101 MIDI export package; rule-8 addition, source R8-045). AC-1 include an AI disclosure for standalone MIDI @ disclosure-sidecar (backlog.r8_045.ac01); AC-2 keep the leading interval before the first tempo event @ song.mid (backlog.r8_045.ac02); AC-3 warn when the tempo map outlasts the notes @ daw-export-warnings (backlog.r8_045.ac03)."

## Clarifications

### Session 2026-12-22

- Q: How does a person ask for the disclosure sidecar from the command line? → A: `midigenesis export --ai-disclosure`; a plain project file carries no version records, so from the CLI the sidecar says "none_recorded" unless a caller passes a mark (the studio does, MG-1225).
- Q: Which notes count for "the last note ends"? → A: every note of every track that is written (muted tracks left out with --exclude-muted do not count).
- Q: How are bars numbered in the warning? → A: 1-based with the song's meter map; a change's bar is the bar it starts; the note-end bar is the bar holding the last sounding tick.
- Q: Does the warning change any written file? → A: no; it is printed and carried in the result only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A MIDI file taken out of the package can still be matched to its AI disclosure (Priority: P1)

A musician exports a package of a song that a model helped write and copies one of its MIDI files into a DAW project or
sends it on. Many DAWs drop text events, so the mark inside the file may be lost. With the disclosure sidecar on, the
package holds ai_disclosure.json: whether AI was involved, the mark's text, models, roles, app version, revision and
licence, and every MIDI file of the package with its sha256 and whether the file itself carries the mark. Anyone with
the file can hash it and find its disclosure.

**Why this priority**: AC-1 of the ledger; AI involvement must stay traceable for standalone MIDI.

**Independent Test**: Export a planted song with an AI provenance mark and the sidecar on; read ai_disclosure.json and
match the sha256 of each MIDI file in the package.

**Acceptance Scenarios**:

1. **Given** a planted song and a mark (models "model-a", role "composer", revision "r1"), **When** the package is
   exported with the sidecar on, **Then** ai_disclosure.json says "ai_assisted", holds the mark's text, models, roles,
   app and revision, lists full_composition.mid and every per-track MIDI file with the sha256 of the written bytes and
   carries_mark true, and manifest.json lists ai_disclosure.json.
2. **Given** the sidecar on and no mark, **When** exported, **Then** the sidecar says "none_recorded", has no mark,
   models or roles, and lists the MIDI files with carries_mark false (nothing invented).
3. **Given** the sidecar off (MG-101 behaviour), **When** exported, **Then** no ai_disclosure.json is written and the
   package's files keep their bytes; the test fails the ask when the sidecar is missing.

---

### User Story 2 - The lead-in before the first tempo event is kept (Priority: P2)

A musician imports a MIDI file whose first tempo event is at beat 3 (the file plays its first two beats at the
reader's default tempo) and exports it again. song.mid of the production MIDI export and full_composition.mid of the
package keep that: no tempo event is invented at tick 0, the first tempo event stays at its tick, and the notes before
it keep their ticks.

**Why this priority**: AC-2; a tempo invented at tick 0 changes the timing of the lead-in in every DAW.

**Independent Test**: Plant such a file, import it, export with both routes, read the files back.

**Acceptance Scenarios**:

1. **Given** a planted file (480 ticks per quarter, notes at ticks 0 and 480, first tempo event 100 BPM at tick 960),
   **When** it is imported and exported as song.mid and as full_composition.mid, **Then** each file has exactly one
   tempo event, at tick 960 with 600000 microseconds per quarter, and the notes start at ticks 0 and 480.
2. **Given** the legacy writer route (SMF export version 2, the MG-101 era), **When** the same song is written, **Then**
   a tempo event appears at tick 0: the planted contrast that the test tells apart.

---

### User Story 3 - The export warns when the tempo map outlasts the notes (Priority: P3)

A song has a tempo or meter change after its last note ends (for example a ritardando left after the music was cut).
A DAW importing the file then extends the project and may play silence. The export lists a warning naming the bar and
tick of the last such change and of the last note end; songs without such a change get no warning.

**Why this priority**: AC-3; the warning is informational and never blocks the export.

**Independent Test**: Plant a song whose last note ends at bar 4 with a tempo change at bar 6; ask for the warnings.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** the warnings are asked for, **Then** there is exactly one line
   "tempo_map_outlasts_notes: the last tempo or meter change is at bar 6 (tick 9600), after the last note ends at bar 4
   (tick 7680); a DAW may extend the song with silence".
2. **Given** the same song without the late change, **When** asked, **Then** there is no warning.
3. **Given** `midigenesis midi-export` or `midigenesis export` of the planted song, **When** it runs, **Then** it
   prints the line as "daw_warning: <line>" and exits 0; the written files are unchanged by the warning.
4. **Given** MG-101 behaviour (no warning list), **When** the test asks for the warning, **Then** it fails.

### Edge Cases

- A song with no notes: no warning (there is no music for the map to outlast); the sidecar still lists the files.
- A change exactly at the tick the last note ends is not "after" it: no warning.
- A tempo change at tick 0 only (the song's initial tempo) never warns.
- A package without per-track files (no tracks with notes) lists only full_composition.mid in the sidecar.
- The format 0 copy (when asked for) is listed in the sidecar like the other MIDI files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export package MUST accept an opt-in disclosure sidecar option (off by default; CLI `midigenesis export --ai-disclosure`). With it off no
  ai_disclosure.json is written and every file keeps its bytes.
- **FR-002**: With it on, the package MUST hold ai_disclosure.json with: schema "midigenesis.ai_disclosure", version 1,
  ai_involvement ("ai_assisted" when a mark was given, else "none_recorded"), the mark's text, models, roles, app and
  revision (null or empty when no mark), the licence ("" when none), and files: one entry per written MIDI file with its
  package-relative name, the sha256 of its written bytes and carries_mark. It MUST be listed in manifest.json. It holds
  no paths outside the package, no time stamps, prompts, transcripts or person names.
- **FR-003**: The writer MUST NOT invent a tempo event at tick 0 for a song whose tempo is undeclared; the first tempo
  event and the notes before it MUST keep their ticks in song.mid (production MIDI export) and full_composition.mid.
- **FR-004**: A Qt-free function MUST list the DAW export warnings of a song; it MUST give "tempo_map_outlasts_notes"
  when the last tempo or meter change lies after the end of the last note, with the text of User Story 3.
- **FR-005**: `midigenesis midi-export` and `midigenesis export` MUST print each warning as "daw_warning: <line>" on
  standard output and still exit 0; the production export result MUST carry the warnings.
- **FR-006**: Tests backlog.r8_045.ac01, ac02 and ac03 MUST prove FR-001..FR-005 on planted songs, each with a planted
  failure (sidecar off; legacy writer route; no warning list).
- **FR-007**: No provider call, no network, synthetic and planted fixtures only; the core stays Qt-free.

### Key Entities

- **AI disclosure sidecar**: involvement, mark fields, licence, list of MIDI files (name, sha256, carries_mark).
- **DAW export warning**: code and one line of text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted marked package, 100% of its MIDI files are listed with a sha256 equal to the file's bytes.
- **SC-002**: The planted lead-in file round-trips with its single tempo event at tick 960 in both routes.
- **SC-003**: The planted late tempo change gives exactly 1 warning; the same song without it gives 0.
- **SC-004**: Existing export goldens are unchanged (default output byte-identical): the CLI export suite (cli.export, cli.r6_export_report with tests/fixtures/r6_export/planted.export_report.json) and the production MIDI tests pass unchanged.

## Assumptions

- The mark itself comes from the caller (the studio derives it from version records, MG-1225); this feature does not
  change how a mark is derived.
- "Standalone MIDI" means a MIDI file of the package used on its own, outside the package.
- Meter changes count as part of the tempo map for the warning, because a DAW extends its project for them too.
