# Feature Specification: Opt-in AI provenance mark in SMF and MusicXML exports

**Feature Branch**: `feat/mg-1266-1269-musicxml`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1225: An opt-in export setting writes an AI-involvement and provenance mark (models used,
app version, revision token) into the exported SMF (text or copyright meta event) and MusicXML
(identification/miscellaneous), and the export report lists it. Owner decision PG-01: opt-in, off by default; songs with
no model-written part are never marked as AI. Source PG-01; nearest MG-830, MG-101, MG-102, MG-471."

## Clarifications

### Owner decision PG-01 (2026-12-11, via PM)

- Q: Should exports carry an AI provenance mark by default? → A: "Opt-in, off by default (Recommended)": songs with no
  model-written part are never marked as AI.

### Session 2026-12-12

- Q: What is the exact text of the mark? → A: One line: `MidiGenesis AI provenance: AI-assisted; models=<m1>,<m2>; roles=<r1>,<r2>; app=MidiGenesis <version>; revision=<token>` (labels and roles sorted, unique, commas inside a label replaced by spaces; `roles=none recorded` when only approvals
  carried a provider; `unknown model` for an agent version without a label); reversible lead default, autonomous run.
- Q: What happens for a song opened from a file (`--input`, `--mgl`) rather than a workspace with history? → A: Its history holds only versions by the person or the system, so no mark is written and the result says why (PG-01: never marked as AI without a model-written version).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; the derivation reads stored version records only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person chooses to label an AI-assisted export (Priority: P1)

A person has made a song in a MidiGenesis workspace where an assistant role (for example the composer role running on
Claude) wrote part of it. When the person exports the song as a MIDI file, a MusicXML score or a package, they can turn
on one export setting, "AI provenance mark". The exported MIDI file then carries one text event on its first
(conductor) track, and the score carries one identification field, stating that AI took part, which models and roles
wrote versions of the song, the MidiGenesis version and the revision token of the exported version. The export result
(and, for a package, the export report) lists the mark that was written, so the person can see exactly what was added.

**Why this priority**: it is the whole feature; a clear, voluntary label lets people disclose AI involvement wherever
the file goes.

**Independent Test**: a workspace with one agent composer version recorded with model label "claude-x", exported with
the setting on and off, then read back; `core.ai_provenance_mark`, `cli.studio_export_ai_provenance`.

**Acceptance Scenarios**:

1. **Given** a song whose history holds one version written by the composer role with model label "claude-x", **When**
   it is exported as MIDI with the setting on, **Then** the MIDI file's first track holds exactly one text event naming
   AI involvement, "claude-x" and the exported revision token (not only the export report).
2. **Given** the same song, **When** it is exported as MusicXML with the setting on, **Then** the score's identification
   holds the same mark text in one miscellaneous field.
3. **Given** any song, **When** it is exported with the setting off (the default), **Then** the MIDI and MusicXML bytes
   equal the export of the same build without this feature (no mark anywhere).
4. **Given** a song whose history has only versions by the person or the system (no assistant-written version), **When**
   it is exported with the setting on, **Then** no AI mark is written and the export result says no mark was written
   because no model-written version exists.
5. **Given** an exported MIDI file with the mark, **When** MidiGenesis reads it back, **Then** the text event is kept
   with its exact bytes.

### Edge Cases

- An assistant version without a recorded model label is named "unknown model" (never guessed).
- Several assistant versions: the mark lists each distinct model label and role once, sorted.
- A merge brings in assistant versions from another branch: they count, since the exported music descends from them.
- The setting with `--format mgproj` or `--format archive` is a usage error (those formats are the workspace itself).
- The mark holds no prompt, transcript, credential, path or person's name: only role names, model labels, the app
  version and the revision token.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio export MUST offer an opt-in setting (`studio export --ai-provenance`), off by default, valid
  with `--format mid`, `musicxml` and `package`; with any other format it is refused as the usage error
  `studio.usage.ai_provenance` (exit 2) before anything is written.
- **FR-002**: With the setting on, the mark MUST be written only when the exported revision or any revision it descends
  from (through first and merge parents) is model-written: authored by an assistant role, or recorded with a provider
  model (a person's approval of a model's proposal); otherwise no mark is written (PG-01: never mark a song as AI
  without a model-written version).
- **FR-003**: The mark text MUST state AI involvement and list the distinct model labels, the distinct roles, the
  MidiGenesis version and the exported revision token, in the fixed format of the 2026-12-12 clarification.
- **FR-004**: In a MIDI file the mark MUST be one text meta event (type 0x01) at tick 0 on the first (conductor)
  track; in a package every MIDI file of the bundle carries it.
- **FR-005**: In a MusicXML score the mark MUST be one miscellaneous field in the identification block, named
  `midigenesis-ai-provenance`.
- **FR-006**: With the setting on, the export result (JSON and manifest) MUST list whether a mark was written, its text,
  and when none was written the reason `no_model_written_version`; a package's export report MUST list the text only
  when a mark was written (so the default report bytes never change).
- **FR-007**: With the setting off, every exported byte MUST equal the export without this feature.
- **FR-008**: MidiGenesis's MIDI reader MUST keep the mark event's bytes on read-back.
- **FR-009**: The export stays offline (no provider contact), deterministic, and the mark derivation reads only stored
  version records.

### Key Entities

- **AI provenance mark**: AI involvement flag, sorted model labels, sorted roles, app version, revision token; rendered as
  one line of text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the setting on, 1 mark event in the MIDI file and 1 mark field in the score for the planted
  assistant song, both naming "claude-x" and the revision token.
- **SC-002**: 0 marks for the person-only song with the setting on, and 0 byte differences with the setting off.
- **SC-003**: The mark text is read back byte-identical from the exported MIDI file.

## Assumptions

- Owner start: lead brief of 2026-12-12 (group MG-1225, MG-1266..1269); owner decision PG-01 fixes opt-in, off by
  default.
- Model labels come from the provider reference recorded with each assistant version (MG-378); roles from its author.
- The setting is offered on the studio CLI export (the command the MCP and agents use); the Qt window's export dialog
  is out of scope for this feature and can reuse the same core option later.
- A text event (0x01) is chosen rather than copyright (0x02) so the person's own copyright notice is never replaced.
- No provider contact, no spend.
- Evidence: the CTest logs of `core.ai_provenance_mark` (AC-1, AC-2, AC-3, AC-4, AC-5 in core) and
  `cli.studio_export_ai_provenance` (setting, usage error, no-mark reason, default bytes) from the batch gate prove
  SC-001..SC-003.
