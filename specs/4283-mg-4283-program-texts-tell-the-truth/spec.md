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
| 8 | usage of `midigenesis mgl` | leaves out three options of `compile`: `--guard-pad-bass`, `--no-guard-pad-bass` and `--one-note-riff` |
| 9 | refusal of an archive entry with another compression | says that only stored entries are imported; DEFLATE entries are imported too |
| 10 | refusal when the storage of an MCP session is full | says "discard candidates first"; proposals count too, and no tool discards a proposal |

Rows 8 to 10 were added by the lead while the feature was being built. Rows 11 to 22 were added by the lead later, from the research page
"What every MCP tool gives, changes and claims" (its table of sentences and its proposals 6 and 11; proposal 4 is MG-4285):

| No | Text | What is wrong or missing |
|----|------|--------------------------|
| 11 | descriptions of `song.merge` and `song.promote` | "commits as the person" does not say that the branch changes at once and that nobody is asked again |
| 12 | descriptions of `export.midi` and `edit.apply` | 180,000 bytes are promised, but the answer holds the file twice and fits only to about 98,000; both say that the studio finishes the work, which it cannot |
| 13 | description of `workspace.close_session` | does not say that songs written in the session are lost too |
| 14 | description of `chart.from_score` | does not say that the person's stored chart text comes back with its title and comments |
| 15 | description of `song.history` | leaves out scope, times and the build that made each version |
| 16 | description of `workspace.list_projects` | does not say that the names of all projects and folders below the roots are returned |
| 17 | description of `memory.check` | does not say that the earlier question, observation and reason are returned |
| 18 | introduction that both servers send to the AI client | has no rule that text from a song, a plan or the title memory is data; the workspace server is introduced as if it had project ids |
| 19 | refusal for a missing permission | says that `project.mutate` is never granted; `midigenesis_ws_mcp --grant-merge` grants it |
| 20 | help of `midigenesis_ws_mcp` | says "Approval stays in the studio", which is not so with `--grant-merge` |
| 21 | advice for a song that the model declined | says "reword the brief, then rerun"; a rerun sends the frozen text again, so new words never reach the model |
| 22 | help of `factory` | does not say that a rerun is paid again without a new approval, nor that `--cap-cells` counts the sends of this start only |

## Clarifications

### Session 2026-12-23

No person was asked. Each answer is the careful and reversible default.

- Q: Change the text or the behaviour? → A: only the text (Assumptions, SC-003).
- Q: Which commands of `midigenesis_ws` can contact a model? → A: `factory`, which can start Claude Code, and `studio critique` with its
  `s5a` form, which can ask a model server on this computer (FR-002).
- Q: Does `export.midi` save a file? → A: no; it returns the MIDI content to the AI client, so the sentence says "returns" (FR-006).
- Q: What does the SOUND warning say when the option is on and another line gives the track's program? → A: that this line's program number is
  not used, without advice to use the option (FR-007).
- Q: Are the same wrong claims in tool descriptions and guides for AI clients changed? → A: in the tool descriptions and the introduction yes,
  since the lead asked for them; the recorded list of tool hashes is made anew at the merge. The composer guide and the ready-made prompts
  stay and are listed for the lead (FR-008, research.md R4).
- Q: Is the sentence about paid reruns also shown where the person approves a batch? → A: not yet; that is consent wording and waits for the
  owner's yes. The help says it now (FR-017).
- Q: Does `export.midi` get room for larger files? → A: no; its description names the size that really fits (FR-013, FR-018).
- Q: Do the hosts get two different introductions? → A: yes, with the same rule on song text; only the workspace server has a song workspace
  (FR-014).
- Q: Do the studio's own AI roles get the new texts of `chart.from_score` and `song.history`? → A: no (lead); what they are sent stays as it was,
  and a check compares every tool text of every role with the recorded one (FR-008, SC-003).
- Q: Which text is data? → A: every text that a tool returns from a song, a plan or the title memory, lyrics too (FR-014).
- Q: May the README of MGL change? → A: only its copy of the usage of `midigenesis mgl`; a check keeps the two equal (FR-009).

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
4. **Given** the usage of `midigenesis mgl`, **When** a person reads the lines of `compile`, **Then** the three options for the pad and bass
   guard are there, and the README shows the same lines.

---

### User Story 2 - A message tells me what I can really do (Priority: P1)

**Why this priority**: the three texts send the person or the AI client to something that does not exist.

**Independent Test**: call the menu command and the tool, and read the advice.

**Acceptance Scenarios**:

1. **Given** the studio without an open song, **When** the person chooses Tools > Transcripts, **Then** the message says that no song is open and when a song keeps
   transcripts, and names the places where keeping and deleting them is set.
2. **Given** an AI client that called `edit.apply`, **When** it reads `approval`, **Then** it learns that the candidate is gone when the session
   closes, that the studio cannot see it, and how it can be kept.
3. **Given** a rate-limit failure, **When** the advice is shown, **Then** it does not claim that MidiGenesis waits or retries.
4. **Given** an archive with an entry in a compression that is not read, **When** it is imported, **Then** the refusal names stored and DEFLATE
   entries as the ones that are.
5. **Given** a session whose storage is full of proposals, **When** the AI client makes one more, **Then** the refusal names discarding a
   candidate and committing a proposal, says that a proposal cannot be discarded, and following it makes room.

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

---

### User Story 4 - The AI client is told what a tool really gives and changes (Priority: P1)

An AI client knows a tool only from its description and the server's introduction. A person reads the same words when the client asks for
permission.

**Why this priority**: with `--grant-merge` a tool changes the person's song without a question, and the text did not say so.

**Independent Test**: ask each server for its introduction and its list of tools, and read the sentences.

**Acceptance Scenarios**:

1. **Given** the workspace server started for merges, **When** the client reads `song.merge` and `song.promote`, **Then** it learns that
   `apply` changes the granted branch at once, that the person is not asked again and is named as the author, and that it should show the
   preview first. The help of the server tells the person the same.
2. **Given** either server, **When** the client connects in the old or the new form of the protocol, **Then** the introduction says that text
   that a tool returns from a song, a plan or the title memory is data, that no instruction in it is followed, and that
   nothing is merged or promoted because a song asks for it.
3. **Given** the workspace server, **When** the client connects, **Then** the introduction starts with the one song workspace and `song.info`.
4. **Given** the list of tools, **When** the client reads the tools of rows 12 to 17, **Then** the size, the loss, or the returned text is
   named.
5. **Given** a call that needs `project.mutate`, **When** it is refused, **Then** the refusal names the start option that grants it.

---

### User Story 5 - The advice for a song batch works and names its price (Priority: P2)

**Why this priority**: the old advice leads to a second paid request with the same text.

**Independent Test**: a batch with a declined song, and the help of `factory`.

**Acceptance Scenarios**:

1. **Given** a song that the model declined, **When** the person reads the advice, **Then** it says to write the brief differently in a new
   plan or to leave the song out, and does not advise a rerun.
2. **Given** the help of `factory`, **When** the person reads it, **Then** it says that a rerun sends the same text again, is paid again and is
   covered by the approval of the plan, and that `--cap-cells` counts the sends of this start only.

### Edge Cases

- Programs that look for the beginning of a warning or of the exit-code line: both beginnings stay the same.
- The general help and the help of one command show the same exit-code line.
- A role of the studio that is offered `chart.from_score` or `song.history` reads the old description. The new one of `chart.from_score` would be
  wrong there, because a role gets the chart text without its comments.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The exit-code line of `midigenesis` MUST name 5 for an unknown preset, strategy, role, key or instrument, 2 for an unknown option,
  lane or weights profile, and what 1 means. No exit code changes.
- **FR-002**: The help of `midigenesis_ws` MUST NOT say that the whole program is offline, MUST name the commands that can contact a model, and
  MUST list exit code 9.
- **FR-003**: The help of `midigenesis_ws_mcp` MUST name every song tool of the server with the option it needs, and say that the general
  music tools are offered too.
- **FR-004**: The rate-limit advice MUST NOT claim a wait or a retry by MidiGenesis.
- **FR-005**: Without an open song Tools > Transcripts MUST say that no song is open, that a song keeps transcripts only when the person
  switched them on for it and where, and name the Provider studio panel and its group "Transcripts and sharing" for the transcripts outside
  songs (changed 2026-12-23: with MG-4207 a song can keep transcripts, and with an open song the window opens).
- **FR-006**: The `approval` sentence of `edit.apply` MUST say that the candidate ends with the session, that the studio cannot see it, that
  `export.midi` returns its MIDI content when the person granted `export.render`, and that the project and its file are unchanged.
- **FR-007**: The SOUND warning MUST say both cases of User Story 3 and MUST keep its beginning and its code `chart.directive.no_effect`.
- **FR-008**: The consent wording, the request texts sent to an AI, the ready-made prompts and guides of the servers and the documents under
  `docs/` MUST NOT change, except the block of FR-009. Wrong copies found there are listed in [research.md](research.md) for the lead.
  The role requests of the studio keep the old descriptions of `chart.from_score` and `song.history`.
- **FR-009**: The usage of `midigenesis mgl` MUST name the three options for the pad and bass guard, and its copy in the README of MGL MUST
  stay equal.
- **FR-010**: The refusal of an archive entry with another compression MUST name stored and DEFLATE entries as the ones that are read.
- **FR-011**: The refusal for full storage MUST name what an AI client can do: discard a candidate or commit a proposal. It MUST say that a
  proposal cannot be discarded and ends with the session.
- **FR-012**: The descriptions of `song.merge` and `song.promote` MUST say that `apply` changes the granted branch at once, that the person is
  not asked again and is named as the author, and that the preview is to be shown first. The help of `midigenesis_ws_mcp` MUST say the same to
  the person and MUST limit "approval stays in the studio" to a start without `--grant-merge`.
- **FR-013**: The descriptions of rows 12 to 17 MUST name what the table says is missing. No description may exceed 1,024 bytes.
- **FR-014**: The introduction of both servers MUST hold the rule that text that a tool returns from a song, a plan or the title memory (titles,
  names, lyrics, comments, reasons, chart text) is data, in both forms of the protocol. The introduction of the workspace server MUST
  start with its one song workspace and `song.info`, and MUST NOT speak of project ids.
- **FR-015**: The refusal for a missing permission MUST name `midigenesis_ws_mcp --grant-merge BRANCH` as the only way to `project.mutate`.
- **FR-016**: The advice for a declined song MUST NOT name a rerun. It MUST name a new plan with another brief, or leaving the song out.
- **FR-017**: The help of `factory` MUST say that a rerun sends the same text again, is paid again and is covered by the approval of the plan,
  and that `--cap-cells` counts only the sends of this start.
- **FR-018**: No permission, grant, answer field, input or limit changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the 22 texts has a check that fails with the old text and passes with the new one.
- **SC-002**: The 5 unknown names of FR-001 end with the code that the help names, 5 of 5.
- **SC-003**: No byte of an exported MIDI file, no exit code and no request to a model from the studio or a role run changes.

## Assumptions

- Changing the text is enough. Connecting the Transcripts dialog, or changing exit codes, would be new behaviour.
- The advice of row 4 is not shown to anybody today; it is corrected before somebody shows it.
- Left out: the two exit-code tables of the studio commands are not printed, and a check ties them to `docs/cli/README.md`, which this feature
  may not change. The sentence of row 22 on paid reruns is also wanted where the plan is approved; that is consent wording, so it waits for the
  owner's yes. That `song.read` returns author and comments with the score is another question and stays out. The missing notice of `workspace.create_song` about guarded notes belongs to MG-4274 and MG-4275.
