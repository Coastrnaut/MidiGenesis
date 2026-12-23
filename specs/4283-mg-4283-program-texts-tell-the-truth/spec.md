# Feature Specification: The program's own texts tell the truth (MG-4283)

**Feature Branch**: `fix/mg-4283-4285-true-messages`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "Messages in program code that say something wrong. Not the consent wording (needs the owner's yes) and not request texts sent to an
AI." The list comes from the comparison of the documents with the program, and one text was added by the lead: the SOUND warning.

Checked on main 8e4407646f; what was run is in [research.md](research.md).

| No | Text | What is wrong |
|----|------|---------------|
| 1 | exit codes in the usage of `midigenesis` | says 2 for every unknown name; an unknown preset, strategy, role, key or instrument ends with 5; code 1 is missing |
| 2 | first line and exit codes in the usage of `midigenesis_ws` | says "offline", but `factory` can start Claude Code and `studio critique` can ask a local model server; code 9 is missing |
| 3 | usage of `midigenesis_ws_mcp` | leaves out `song.export` and `song.compose_draft` and the general tools |
| 4 | advice for a rate limit | says that MidiGenesis waits and retries; the studio sets no retries |
| 5 | Tools > Transcripts | says that no workspace project is open, as if one could be opened; the studio never connects one |
| 6 | the `approval` sentence in the answer of `edit.apply` | says the person applies the candidate in the studio; the studio cannot see it |
| 7 | the warning about a SOUND line in a CHART 3 chart | says that SOUND writes nothing; with `--sound-programs` its program number is written |

## Clarifications

### Session 2026-12-23

No person was asked. Each answer is the careful and reversible default.

- Q: Change the text or the behaviour? → A: only the text (Assumptions, SC-003).
- Q: Which commands of `midigenesis_ws` can contact a model? → A: `factory`, which can start Claude Code, and `studio critique` with its
  `s5a` form, which can ask a model server on this computer (FR-002).
- Q: Does `export.midi` save a file? → A: no; it returns the MIDI content to the AI client, so the sentence says "returns" (FR-006).
- Q: What does the SOUND warning say when the option is on and another line gives the track's program? → A: that this line's program number is
  not used, without advice to use the option (FR-007).
- Q: Are the same wrong claims in tool descriptions and guides for AI clients changed? → A: no; they are texts sent to an AI and are listed for
  the lead (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The command line's help is right (Priority: P1)

A person or a script relies on the exit codes, the word "offline" and the list of tools in the help.

**Why this priority**: scripts are written from this text, and "offline" is a promise about the network.

**Independent Test**: run each help and compare it with what the commands do.

**Acceptance Scenarios**:

1. **Given** the help of `midigenesis`, **When** an unknown preset, strategy, role, key or instrument is used, **Then** the command ends with
   the code that the help names for it.
2. **Given** the help of `midigenesis_ws`, **When** a person reads it, **Then** it does not claim to be offline as a whole, it names the two
   commands that can contact a model, and its exit codes include 9.
3. **Given** the help of `midigenesis_ws_mcp`, **When** it is compared with the server's list of song tools, **Then** each song tool is named
   with the option it needs.

---

### User Story 2 - A message tells me what I can really do (Priority: P1)

**Why this priority**: the three texts send the person or the AI client to something that does not exist.

**Independent Test**: call the menu command and the tool, and read the advice.

**Acceptance Scenarios**:

1. **Given** the studio, **When** the person chooses Tools > Transcripts, **Then** the message says that a song keeps no transcripts, and names
   the place where keeping and deleting them is set.
2. **Given** an AI client that called `edit.apply`, **When** it reads `approval`, **Then** it learns that the candidate is gone when the session
   closes, that the studio cannot see it, and how it can be kept.
3. **Given** a rate-limit failure, **When** the advice is shown, **Then** it does not claim that MidiGenesis waits or retries.

---

### User Story 3 - The SOUND warning covers both cases (Priority: P2)

**Why this priority**: the text is right for the usual export and wrong for one option.

**Independent Test**: export one chart with and without `--sound-programs`.

**Acceptance Scenarios**:

1. **Given** a SOUND line with a program number, **When** the chart is read or exported without the option, **Then** the warning says that
   nothing is written unless `--sound-programs` is used, and that a LANE program still comes first.
2. **Given** a SOUND line without a program number, **When** the chart is read, **Then** the warning says that it is a preview setting only.
3. **Given** the option, **When** a SOUND line's program is written, **Then** that line has no warning, as before.
4. **Given** the option, **When** a SOUND line's program is not used because another line gives the track's program, **Then** the warning says
   so and does not advise the option.

### Edge Cases

- Programs that look for the beginning of a warning or of the exit-code line: both beginnings stay the same.
- The general help and the help of one command show the same exit-code line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The exit-code line of `midigenesis` MUST name 5 for an unknown preset, strategy, role, key or instrument, 2 for an unknown option,
  lane or weights profile, and what 1 means. No exit code changes.
- **FR-002**: The help of `midigenesis_ws` MUST NOT say that the whole program is offline, MUST name the commands that can contact a model, and
  MUST list exit code 9.
- **FR-003**: The help of `midigenesis_ws_mcp` MUST name every song tool of the server with the option it needs, and say that the general
  music tools are offered too.
- **FR-004**: The rate-limit advice MUST NOT claim a wait or a retry by MidiGenesis.
- **FR-005**: Tools > Transcripts MUST say that a song keeps no transcripts and name the Provider studio panel and its group "Transcripts and
  sharing".
- **FR-006**: The `approval` sentence of `edit.apply` MUST say that the candidate ends with the session, that the studio cannot see it, that
  `export.midi` returns its MIDI content when the person granted `export.render`, and that the project and its file are unchanged.
- **FR-007**: The SOUND warning MUST say both cases of User Story 3 and MUST keep its beginning and its code `chart.directive.no_effect`.
- **FR-008**: The consent wording, the texts sent to an AI and the documents under `docs/` MUST NOT change. Wrong copies found there are listed
  in [research.md](research.md) for the lead.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the 7 texts has a check that fails with the old text and passes with the new one.
- **SC-002**: The 5 unknown names of FR-001 end with the code that the help names, 5 of 5.
- **SC-003**: No byte of an exported MIDI file and no exit code changes.

## Assumptions

- Changing the text is enough. Connecting the Transcripts dialog, or changing exit codes, would be new behaviour.
- The advice of row 4 is not shown to anybody today; it is corrected before somebody shows it.
- Left out: the two exit-code tables of the studio commands are not printed, and a check ties them to `docs/cli/README.md`, which this feature
  may not change. The missing notice of `workspace.create_song` about guarded notes belongs to MG-4274 and MG-4275.
