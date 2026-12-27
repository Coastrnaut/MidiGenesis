# Feature Specification: Every export names the muted parts it writes

**Feature Branch**: `fix/mg-4292-muted-everywhere`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4292 (reserved, C:/GIT/MidiGenesis-tmp/alloc-after-q.md, last section; follows MG-4195). Scope: "these write
a muted part with sound and name nothing: studio window (bundle, production MIDI, planned MIDI); library batch export;
studio commands, ws export; MCP export tools; mgl compile, recipes compose, candidate export, album export". Acceptance:
"each names its muted parts with the function of MG-4195 [planted: silent]; the files' bytes stay the same". The lead's
order: the studio window first, because people use it most; then the studio and ws commands; then MCP, as a field in the
reply with the existing fields unchanged; then the rest.

Fault confirmed by reading the code at db4b084728: MG-4195 names muted parts in `export`, `export --out` and
`midi-export` only. Every other export writes a muted part into the MIDI file or the score, where it sounds, and says
nothing about it (the list of places is in research.md R1).

## Clarifications

### Session 2026-12-23

Autonomous run: each question was answered with the recommended default (lead standing rule), recorded here.

- Q: Where in the window's status bar message do the lines go? → A: At the end, after the existing remarks, each
  joined with "; ", in track order (FR-002).
- Q: Where do text-mode commands print the lines? → A: On standard output as `muted_part: <line>`, before the command's
  summary line (`exported version ...`, `wrote ...`), as MG-4195 (FR-003).
- Q: Does `studio song create --out` get the field, though a new song has no muted part? → A: No, not in this id: it
  compiles over the draft's current song, which keeps a locked part with its mute only when the brief's plan has a track
  of that name; no test can reach that on the person's way without a hand-made plan, so it is listed for the lead in
  research.md R2 (revised during plan, before any code).
- Q: Does `studio export` add the lines to its existing `notes` array or to a new field? → A: To the new field
  `muted_parts`; `notes` stays as it is (FR-003).
- Q: A bundle holds MIDI files and a score; which words does its line use? → A: "the MIDI files", as MG-4195; only an
  output that is a score alone says "the score" (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio window names a muted part where it shows the export's result (Priority: P1)

A person mutes a pad in the studio and uses File > Export bundle, Export production MIDI or Export planned MIDI. The
status bar message that says the export is done also says that the pad is muted in the song but is in the MIDI files with
its notes, so it plays there. Exporting a chosen candidate from the candidate panel names it in the panel's result text.

**Why this priority**: the studio window is the way most people export.

**Independent Test**: open a song with a muted part in the window, export it each way, read the status bar message.

**Acceptance Scenarios**:

1. **Given** a song whose part 2 "Pad" is muted and has 1 note, **When** the person exports a bundle, production MIDI or
   planned MIDI from the window, **Then** the status bar message holds `track 2 'Pad' is muted in the song but is in the
   MIDI files with its 1 note, so it plays there`.
2. **Given** File > Guided export (the export assistant), **When** it writes the files, **Then** its status text holds
   the same line, and with "Leave out muted tracks" ticked it holds `track 2 'Pad' is muted in the song and is left out of the MIDI files (1 note)`.
3. **Given** a candidate with a muted part, **When** it is exported from the candidate panel, **Then** the panel's result
   text holds the same line.
4. **Given** a song without muted parts, **When** it is exported, **Then** the message is the one of today.
5. **Given** a copy of the window that leaves the lines out, **When** the same check runs, **Then** it fails (planted
   fault "silent").

### User Story 2 - The studio and workspace commands name it (Priority: P2)

A person or a script exports with `midigenesis_ws studio export`, `midigenesis_ws studio snapshot --out`,
`midigenesis_ws studio album export`, `midigenesis_ws export` or `midigenesis_ws album export`. The reply names each
muted part.

**Why this priority**: the next most used ways; scripts read the reply.

**Independent Test**: run each command on a workspace whose song has a muted part and read the reply.

**Acceptance Scenarios**:

1. **Given** the workspace song with the muted "Pad", **When** `studio export --format mid` (or musicxml, package,
   production) runs, **Then** the JSON reply has `muted_parts` with the line, ending in "(--exclude-muted leaves it
   out)" because that command has the option; with `--exclude-muted` the line says it is left out.
2. **Given** the same song, **When** `studio snapshot --out song.mid` or `midigenesis_ws export --format mid` runs,
   **Then** the reply (JSON `muted_parts`, or a printed `muted_part:` line in text mode) names it, without the option hint.
3. **Given** an album whose track "t1" uses that song, **When** `studio album export` runs, **Then** `muted_parts` holds
   `t1: track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there`.
4. **Given** the same album, **When** `midigenesis_ws album export` runs, **Then** it names the same line as in 3: in text
   as `muted_part: t1: track 2 'Pad' ...` before its `exported` line, with `--json` in `muted_parts`; manifest.json does not
   change.
5. **Given** a copy of a command that leaves the field out, **When** the check runs, **Then** it fails (planted "silent").

### User Story 3 - The MCP tools name it in the reply (Priority: P3)

An assistant exports through MCP `export.midi`, `export.musicxml` or `song.export`. The reply has a new field
`muted_parts`; every field it had before is unchanged.

**Why this priority**: an assistant's reply is the only place the person can read it.

**Independent Test**: call each tool on a project whose song has a muted part.

**Acceptance Scenarios**:

1. **Given** the muted "Pad", **When** `export.midi` or `song.export` is called, **Then** the reply has `muted_parts`
   with the MIDI line, and its `base64`, `sha256` and every other field equal the reply for the same song today.
2. **Given** the same song, **When** `export.musicxml` is called, **Then** `muted_parts` holds `track 2 'Pad' is muted in
   the song but is in the score with its 1 note, so it plays there`.
3. **Given** a song without muted parts, **Then** the reply has no `muted_parts` field.

### User Story 4 - The remaining writers (Priority: P4)

`mgl compile --base SONG --out OUT.mid` keeps a locked base track as it is, mute included, and writes it with sound. It
prints the `muted_part:` line before its `wrote` line. The commands of `midigenesis` that change or show an existing song
and write it as MIDI do the same: `shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `pipeline --project --out`,
`song-from-source` and `av`.

**Why this priority**: these commands are used less often, and the person reads their output on the screen.

**Independent Test**: run each command over a project with a muted part and read its output.

**Acceptance Scenarios**:

1. **Given** a base song whose locked part "Pad" is muted, **When** a plan is compiled over it with `--out`, **Then** the
   output has `muted_part: track N 'Pad' is muted in the song but is in the MIDI files ...` without the option hint.
2. **Given** a project whose part 2 "PAD" is muted, **When** `shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`,
   `pipeline --project`, `song-from-source` or `av` writes it as MIDI, **Then** the same line stands just before the
   command's summary line (`song-from-source`: before its notes and summary); `kick-lock --json` has it in `muted_parts` instead, so its output stays one JSON object.
3. **Given** the same project, **When** one of these commands writes a `.mgproj` (or `kick-lock` a chart), **Then** there is
   no line: a project keeps the mute.

### Edge Cases

- Several muted parts: one line each, in the song's track order, as MG-4195.
- Every part with music muted and the leave-out chosen: refused as today, no line.
- A muted part without notes says "with no notes" and is not said to play (MG-4195 wording).
- Outputs that keep the mute flag (`.mgproj`, `.json`, archive) and audio (WAV) get no line: the part does not play there
  or is decided by the renderer; this id covers MIDI and MusicXML only.
- New songs cannot hold a muted part: the library batch export and `recipes compose` generate their songs, and no
  generator sets a part's mute flag (research.md R2). They get no change. `studio song create --out` is left for a
  later id (Clarifications, research.md R2).
- A text-mode line goes before the summary line; with `--json` only the `muted_parts` field is added.
- The lanes export (CLI and MCP `export.lanes`) already names muted parts ("muted in the song", MG-3540) and is left as
  it is.
- A planned MIDI export split across several files (window or MCP `ports`) names each muted part once, not once per
  file; the part is in whichever file its lane went to.
- A dry run (`studio export --dry-run`) returns the same `muted_parts` as the real run, since it describes the same files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each export path listed in research.md R1 as "changed" MUST name every muted part it writes, with the line
  of MG-4195 (track number from 1, the name or the role name, whether it is in the file, the note count).
- **FR-002**: In the studio window the lines MUST be part of the status bar message that reports the export (and of the
  candidate panel's result text, and of the Guided export's status text), not only of a tool tip.
- **FR-003**: Commands MUST print each line as `muted_part: <line>` in text output and return them as one new array
  field `muted_parts` in JSON and MCP replies. No existing field or line changes; the field is absent when no part is
  muted.
- **FR-004**: The hint " (--exclude-muted leaves it out)" MUST appear only for a command that has that option
  (`studio export`); "is left out" MUST be said when the person chose to leave muted parts out.
- **FR-005**: A path that writes only a score (MusicXML) MUST say "the score" where the line says "the MIDI files".
- **FR-006**: The bytes of every written file and returned file content MUST stay exactly as today, with and without
  muted parts; the lines go only into printed output, the window's message and reply fields, never into a written file
  (manifests included).
- **FR-007**: A song without muted parts MUST give exactly today's output and reply.
- **FR-008**: The album export MUST name each muted part with the album track's id in front (`<id>: <line>`).

### Key Entities

- **Muted part**: a track whose mute flag is set (MG-4195; solo is not read).
- **Muted part line**: the text of MG-4195, `track <n> '<name>' is muted in the song ...`.
- **`muted_parts`**: a JSON array of those lines in a command's or tool's reply.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a song with a muted part with notes, each changed path (window x3, Guided export, candidate panel, studio
  export, studio snapshot, studio album export, ws export, ws album export, MCP x3, mgl compile, shape, beat-feel,
  kick-lock, harmonize, restyle, pipeline, song-from-source, av: 22 paths) gives exactly one line for it with the FR-001/004/005
  wording.
- **SC-002**: The written or returned file content of each changed path for the muted song is the same before and after
  this change (0 differing bytes), checked where a test writes it.
- **SC-003**: A song without muted parts gives a reply with no `muted_parts` field and a window message equal to
  today's.
- **SC-004**: Each check of SC-001 fails when that path's lines are removed (planted fault "silent", one patch per
  group).

## Assumptions

- Only MIDI and MusicXML outputs are covered; WAV, `.mgproj`, `.json` and archive outputs are left as they are.
- The window gives no option hint: its option is the export assistant's "Leave out muted tracks", not a flag.
- No MGL, schema or file format changes; the MG-4195 function gains only a way to say "the score".
- MG-4293 (church-mode keys in the score) is not part of this id.
