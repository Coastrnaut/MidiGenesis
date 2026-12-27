# Feature Specification: MG-3337 Pre-export warning of events at risk, by bar and voice

**Feature Branch**: `feat/spec-ahead-9`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full-review group DRAFT-04d (owner decision 297, group R7-G097). Its four acceptance criteria share one wording: "at-risk
events listed with bar and voice before export". Source asks: CX014-0183, CX014-0216, CX016-0252, CX016-0259.

## Background: what exists on main

- `studio smf risks` (MG-3334) lists, before the MIDI file is written, the notes that the MIDI writer will shorten or move, the
  keys it approximates and the tuning gaps. Each item has track, bar and beat, but no voice.
- `midigenesis score-check SONG` (MG-1529, MG-2117) writes the MusicXML score in memory and reads it back. It lists notation
  findings (overfull_bar, broken_tie) and score losses, each with part and bar. The voice appears only in the overfull_bar
  detail text, and the broken_tie finding has no voice at all.
- The MusicXML writer's export report lists what the score cannot carry (tempo, key, controllers, velocities, legato of a
  further voice), but only after export, and with tick and track only.

No single command shows, for the target format the musician has chosen, every at-risk event with bar and voice before anything
is written. This feature adds that, and builds on the three checks above without changing them.

## Which source ask each criterion stands for

The ledger gives all four criteria the same wording. Each one stands for its own ask:

| AC | Source ask | What that ask adds | Covered by |
|----|-----------|--------------------|------------|
| AC-1 | CX014-0183 | Show the affected measures and voices. Same-pitch unison voices with different releases are a concrete case. | US1 scenario 1 (two unison notes with different releases, both voices named) |
| AC-2 | CX014-0216 | The preview names the actual events or bars at risk. It covers same-pitch voice lengths, tempo and key changes, and drums. | US1 scenario 2 (tempo change after the last bar), US2 scenario 2 (drums) |
| AC-3 | CX016-0252 | Preview the format loss by field. | US2 scenario 1 (counts per kind of loss) |
| AC-4 | CX016-0259 | The preview is destination-specific, with bar and voice for each loss. | US3 (the same song previewed for MIDI and for MusicXML gives different lists) |

The draft's own rows (an overrun measure with its bar, a dangling tie with bar and voice, and a clean score with no warning) are
US1 scenarios 3 and 4 and US2 scenario 3.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run).

- Q: Which files does the preview cover for formats that write several (package, production)? → A: only `mid` and `musicxml`,
  for the song file itself. Variations, stems and packages are out of scope, and any other format is refused as a usage error.
- Q: Does the reply carry readable text as well as the items? → A: yes, a `text` field with one line per item
  ('bar 3 beat 1, part 2 voice 2: ...'), as `studio smf risks` gives today.
- Q: Is the preview a new MCP tool? → A: no, it is a CLI command row only. The read-only export tools of the MCP registry are not
  changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the bars and voices at risk before export (Priority: P1)

A musician is about to export a song. They ask for the preview for their chosen format. Each event the format will lose or
change is listed with its bar, its beat and its voice, so they can fix it first or accept it.

**Why this priority**: this is the ask itself. Without bar and voice, the musician cannot find the event.

**Independent Test**: preview a fixture song with known risks and compare the list with the expected items.

**Acceptance Scenarios**:

1. **Given** a track with two notes of the same pitch at the same start, one 1 beat long and one 2 beats long (bar 3), **When**
   the musician previews the MIDI target, **Then** one item at bar 3 names the voice of the note the MIDI writer shortens or moves,
   and gives the ticks lost. Voices are numbered as the score writer numbers them: the longer note is voice 1 and the shorter
   one voice 2, so the same note has the same voice in the MusicXML preview.
2. **Given** a tempo change after the last bar, **When** the musician previews the MusicXML target, **Then** an item of kind
   tempo_change names its bar, with scope `score` and voice 0, because it belongs to no voice.
3. **Given** a score that holds a bar longer than its metre in one voice (the overrun-measure fixture: a planted score, because
   the studio's own writer pads every bar), **When** the MusicXML preview checks it, **Then** an item of kind overfull_bar names that bar and that voice.
4. **Given** a score that holds a tie which reaches no note of the same pitch (the dangling-tie fixture, also planted, because
   the writer closes every tie), **When** the MusicXML preview checks it, **Then** an item of kind broken_tie names its bar and its voice.

---

### User Story 2 - A per-field summary and a clean result (Priority: P1)

The musician also sees how many items of each kind there are. A song the format can hold completely gives an empty preview.

**Why this priority**: an empty list must be trusted. A spurious warning makes the preview useless.

**Independent Test**: preview a clean fixture and a fixture with several kinds of loss.

**Acceptance Scenarios**:

1. **Given** a song with controller events, velocities and a tempo change, **When** the MusicXML target is previewed, **Then** the
   counts per kind are listed (controllers, velocities, tempo_change), and they add up to the number of items.
2. **Given** a song with a drum track, **When** both targets are previewed, **Then** each drum item names its part and bar.
   Drums are never left out silently.
3. **Given** a song both targets can hold completely (the shipped clean fixture), **When** either target is previewed, **Then**
   the list is empty, the outcome is `clean` and the counts are all 0.

---

### User Story 3 - The preview depends on the destination (Priority: P2)

The same song previewed for MIDI and for MusicXML gives each target's own list. Velocities, for example, are a MusicXML loss and
not a MIDI one.

**Why this priority**: the asks want a destination-specific preview.

**Independent Test**: preview one song for both targets and compare.

**Acceptance Scenarios**:

1. **Given** a song with velocities across the range, **When** it is previewed for MIDI, **Then** there is no velocities item.
   **When** it is previewed for MusicXML, **Then** there is one.
2. **Given** any song, **When** it is previewed, **Then** nothing is written to disk and the exported bytes of a later
   `studio export` are the same as without the preview.

### Edge Cases

- A song without notes: the preview is clean, except for score-wide items such as a tempo change after the end.
- Items with no single place (a track's controllers as a whole): bar 0, voice 0, and scope `track`, with the count in the detail.
- Unknown or missing format: refused as a usage error (exit 2), and nothing runs. Unreadable input: exit 3 or 4, as for
  `studio smf risks`. A score writer failure: exit 6, as for `midigenesis score-check`.
- A project's branch that does not exist: refused as `studio export` refuses it today.
- Locked tracks or regions are only read. The preview changes no song kind (classic .mgproj or project), so the MG-3928 lock
  note does not apply.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio export preview --format mid|musicxml` (only these two formats, for the song file itself; with `--input` or `--project`/`--branch`) MUST list every at-risk
  event of that target before anything is written. Each item has these fields:
  - target, kind, scope (`note`, `bar`, `track` or `score`);
  - part (song track from 1, or 0);
  - voice (from 1, or 0 when the item belongs to no voice);
  - bar and beat (from 1, or 0 when there is no single place);
  - pitch (or null);
  - detail.
- **FR-002**: For the MIDI target, the items MUST be MG-3334's risks: smf.overlap_shortened, smf.overlap_moved,
  smf.key_approximated and smf.tuning_gap. Each gets the voice the note has in the score writer's voice split.
- **FR-003**: For the MusicXML target, the items MUST be:
  - the writer's export differences (drops);
  - the notation findings of the in-memory score (overfull_bar, broken_tie), each with its voice;
  - the read-back losses (MG-2117 kinds).

  Each item is placed by bar and voice.
- **FR-004**: The reply MUST give counts per kind, a `text` field with one line per item, and an outcome: `clean` when there are no items, otherwise `at_risk`. The exit
  code is 0 in both cases.
- **FR-005**: Items MUST be in a stable order: bar, beat, part, voice, kind, pitch.
- **FR-006**: The preview MUST NOT write any file. It MUST NOT change the bytes of `studio export`, `studio smf risks` or
  `midigenesis score-check` output. Stored projects replay unchanged.
- **FR-007**: No provider call, no network and no spend. The core part stays Qt-free.

### Key Entities

- **Preview item**: target, kind, scope, part, voice, bar, beat, pitch, detail.
- **Preview**: schema `mg.export.preview/1`, target, outcome, counts and items.

## Success Criteria *(mandatory)*

- **SC-001**: 4 of 4 source-ask fixtures give the expected items with bar and voice, one fixture per AC in the table above.
- **SC-002**: The draft's three rows pass: the overrun measure has its bar and voice, the dangling tie has its bar and voice,
  and the clean fixture has 0 items.
- **SC-003**: For every fixture, the bytes of `studio export --format mid` and `--format musicxml` are equal with and without a
  preceding preview.

## Assumptions

- The GUI part is a split: showing the preview in the studio's export dialog goes to the studio window slot as MG-3337b. This
  feature is the CLI and core part only.
- Estimate: about 3 h. The proposed split is MG-3337 (core and CLI) and MG-3337b (studio export dialog).
- No metric is involved, so there is no metric registry row.
- "Voice" means the score writer's voice: layer k at an onset is voice k+1 (the MG-1267/MG-1268 rule). MIDI
  files have no voices, so the MIDI preview borrows this numbering, and the two targets name the same note the same way.
