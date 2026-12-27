# Feature Specification: The check against the brief reads whole words, like the rest of the program

**Feature Branch**: `feat/mg-4254-adherence-whole-words`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Ledger MG-4254 (lead's agent, 2026-12-22): "src/analysis/adherence/brief_parse.cpp:155 still compiles the prompt
with the earliest reading, so words inside words count: 'jazz in C sharp minor' asks for an arpeggio part ('arp' in
'sharp')". Acceptance: AC-1 with a new brief the check reads the text by the same rules as the plan does; 'jazz in C
sharp minor' asks for no arpeggio [planted: the earliest reading]. AC-2 a brief stored with an earlier reading is checked
with that reading, and recorded results stay. AC-3 the report names the reading it used. Lead's rule for this entry
(2026-12-23): "If a stored result or a recorded reading would change, keep the old rule for stored records and use the
new one only for new briefs, and say so in the spec."

## Background

The program reads a request text in numbered ways ("readings", MG-3948 and MG-4134): reading 1, the earliest, finds
words anywhere, also inside longer words; reading 2 reads whole words only; reading 3, the newest, also reads spoken
tempi, corrections, refused parts and note values. A new song brief is planned with the newest reading, and a stored
song brief keeps the reading it was made with (its `reading` mark; no mark means reading 1).

The adherence check (`midigenesis adherence <song> --prompt "..."` or `--brief FILE`, the MCP evaluation tool, the
studio's adherence card and the studio's brief-target checks) always reads a brief's prompt with reading 1. So a text
the plan reads correctly is checked against a different reading:

- "jazz in C sharp minor" asks for an arpeggio part ("arp" inside "sharp");
- "A thorny, pleading song about a crusade" asks for horn and lead parts and the mood sad ("horn" in "thorny", "lead"
  in "pleading", "sad" in "crusade"); the newest reading asks for no part and no mood.

Stored brief files, studio auto run specifications, autonomy specifications and recorded adherence results were all made
with reading 1. Reading them differently would change recorded results, so by the lead's rule they keep reading 1.

## Clarifications

### Session 2026-12-23

Autonomous run (CLAUDE.md "work autonomously"; the lead's rule of 23 December): each answer is the recommended default,
recorded as a reversible decision.

- Q: How is a brief object passed to the MCP evaluation tool without a `reading` field read: as new or as stored? → A:
  As stored (reading 1), with the note of FR-005; the tool cannot tell a new object from a stored one, and the lead's
  rule keeps stored records on the old rule. A caller asks for the newest reading with `"reading": 3`.
- Q: Does the studio's brief-target check (`studio adherence --brief`, studio auto runs, autonomy runs), which takes
  tempo, metre, key and length from a brief's prompt, follow the same mark? → A: Yes: the same brief reader, so the same
  mark and the same default (reading 1); its report names the reading as `brief_reading` beside `brief_source`, only
  when the brief has a prompt, so sidecar and plan reports are unchanged.
- Q: Is reading 1 accepted as an explicit mark? → A: No, as the song brief's mark (MG-3948): absent means 1, and the
  allowed numbers are 2 to the newest, so there is one way to write reading 1 and a stored file keeps its bytes.
- Q: Which refusal does a wrong mark get through MCP, where the listed schema checks the arguments before the brief
  reader? → A: `mcp.tool.invalid_arguments` (the lead, 2026-12-23, T018): its message names the bound crossed or the wrong
  type, and the allowed numbers stand in the listed schema (minimum 2, maximum 3, description); the command line keeps
  `adherence.brief.value` naming the allowed numbers; neither gives a reading.
- Q: Does the spec name the program's constant for the newest reading? → A: No (independent reader, 2026-12-23): the
  Assumptions say only that the check follows the newest reading when it changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A text typed now is checked the way the plan reads it (Priority: P1)

A person checks a song against a description they type now (`adherence <song> --prompt "jazz in C sharp minor"`, or
the studio's adherence card). The check reads the text with the newest reading, the one a new brief is planned with, so
it asks only for what the text says.

**Why this priority**: this is the fault: a check that asks for parts nobody asked for marks a good song as missing them.

**Independent Test**: run `midigenesis adherence` on a made-up song with `--prompt "jazz in C sharp minor"` and read the
prompt items of the JSON report.

**Acceptance Scenarios**:

1. **Given** a made-up song, **When** the person runs `adherence SONG --prompt "jazz in C sharp minor"`, **Then** the
   report has no instruments item asking for an arpeggio part and its prompt object says `"reading": 3`.
2. **Given** the same song, **When** the person runs `adherence SONG --prompt "A thorny, pleading song about a
   crusade"`, **Then** the report asks for no horn or lead part and lists no mood ask.
3. **Given** a text that both readings read the same ("jazz at 90 bpm in F# major, with guitar"), **When** it is
   checked with `--prompt`, **Then** the items, the score and the asks equal those of reading 1 and only the reading
   number is new.
4. **Given** the studio's adherence card for a typed description, **When** the description is "jazz in C sharp minor",
   **Then** the card lists no unmet arpeggio part.

---

### User Story 2 - A stored brief keeps the reading it was made with (Priority: P1)

A person, a studio auto run or an autonomy run checks a song against a brief file or brief object made earlier. A brief
without a `reading` field is read with reading 1, as when it was stored, so its recorded result stays. A brief with
`"reading": 2` or `"reading": 3` is read with that reading.

**Why this priority**: recorded results must not change without a new record (lead's rule; constitution, frozen
records).

**Independent Test**: check one made-up song against three brief files with the same prompt: no mark, `"reading": 2`,
`"reading": 3`.

**Acceptance Scenarios**:

1. **Given** a brief file `{"prompt": "jazz in C sharp minor"}` without a mark, **When** the person runs
   `adherence SONG --brief FILE`, **Then** the prompt items equal those of the build before this feature (the
   arpeggio part is still asked for), the prompt object says `"reading": 1` and carries a note that names "arp" counted
   inside "sharp" and says to add `"reading": 3` to read it as a new request.
2. **Given** the same brief with `"reading": 3`, **When** it is checked, **Then** no arpeggio part is asked for, the
   prompt object says `"reading": 3` and there is no note.
3. **Given** a brief without a mark whose text both readings read the same, **When** it is checked, **Then** there is
   no note.
4. **Given** a brief with `"reading": 1`, `"reading": 4` (above the newest), `"reading": "3"` or `"reading": 2.5`,
   **When** it is checked on the command line, **Then** it is refused with `adherence.brief.value` naming the allowed
   numbers, and nothing is reported; through the MCP evaluation tool the listed schema refuses it earlier with
   `mcp.tool.invalid_arguments`, naming the bound it crosses or the wrong type, and no reading is given either way.
5. **Given** a brief without a prompt (only tempo, key, sections or a plan) and with or without a mark, **When** it is
   checked, **Then** the report has no reading and is otherwise unchanged.

---

### User Story 3 - The report names the reading (Priority: P2)

Whoever reads an adherence report sees which reading the prompt was read with, so two reports of the same text can be
compared.

**Independent Test**: every report with a prompt object has a `reading` number in it; the MCP evaluation tool's brief
object accepts the field and the tool's report carries it.

**Acceptance Scenarios**:

1. **Given** the MCP evaluation tool with a brief object `{"prompt": "jazz in C sharp minor", "reading": 3}`, **When**
   it runs, **Then** its adherence report asks for no arpeggio part and names reading 3; without the field it names
   reading 1 and carries the note.

### Edge Cases

- A brief file holding an MGL plan (`adherence --brief plan.mgl`) has no prompt: no reading, unchanged.
- `--prompt ""` or only spaces: refused as before (the brief states nothing); no reading.
- A brief whose `prompt` sits beside explicit fields (tempo, key, instruments): explicit fields still override what the
  prompt says, under every reading.
- The brief-targets sidecar (`midigenesis.r6.brief_targets.v1`) has no prompt: unchanged.
- A brief with a mark but no prompt: the mark is accepted and ignored (nothing to read).
- The findings run (`--findings`) uses the same brief, so it reads the prompt with the same reading.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The adherence brief (`midigenesis.brief/1`) MUST accept an optional field `reading`, a whole number from
  2 to the newest reading (3 today), and MUST refuse any other value: on the command line (and wherever the brief reader
  sees the value first) with `adherence.brief.value` and a message naming the allowed numbers; through the MCP
  evaluation tool the listed brief schema (minimum 2, maximum 3, described as such) refuses it first with
  `mcp.tool.invalid_arguments`, whose message names the bound crossed (`value below minimum 2`, `value above maximum 3`)
  or the wrong type (`expected integer`). Neither refusal gives a reading.
- **FR-002**: A brief's prompt MUST be read with its `reading`; a brief without the field MUST be read with reading 1,
  exactly as before this feature (AC-2).
- **FR-003**: A text typed now, `adherence --prompt TEXT` and the studio's adherence card built from a typed
  description, MUST be read with the newest reading, the one a new song brief is planned with (AC-1).
- **FR-004**: Every adherence report with a prompt object MUST name the reading used there (`"reading": N`) (AC-3); the
  studio's brief-target report MUST name it as `brief_reading` beside `brief_source` when its brief has a prompt.
- **FR-005**: When a brief has no `reading` field and the newest reading reads its prompt differently, the prompt object
  MUST carry a note `reading_note` that names each difference in the program's existing words (for example `"arp" counts
  inside "sharp"`) and says to add `"reading": 3` to read it as a new request; otherwise there is no note.
- **FR-006**: For every brief without the field, the items, scores, hard violations and asks of the report MUST be the
  same as before this feature; the only additions are `reading` and, where FR-005 applies, `reading_note`.
- **FR-007**: Briefs without a prompt (MGL plans, brief-target sidecars, field-only briefs) MUST be reported as before,
  without a reading.
- **FR-008**: The MCP evaluation tool's brief schema, the CLI help and docs, and the brief field list MUST name the
  field; the interface index MUST be regenerated.
- **FR-009**: Every test uses made-up sentences and made-up songs only.

### Key Entities

- **Reading**: the numbered way a request text is read (1 earliest, 2 whole words, 3 newest); a brief's mark says which.
- **Adherence brief**: what a song is checked against: a prompt and/or explicit fields, now with an optional mark.
- **Adherence report**: the check's result; its prompt object names the reading and, for an unmarked brief that would
  read differently, a note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: "jazz in C sharp minor" typed with `--prompt` asks for no arpeggio part; with the earliest reading planted
  in its place the test fails (AC-1).
- **SC-002**: A table of at least 10 made-up texts, each with a word inside another word (sharp, thorny, pleading,
  crusade, harpsichord, monkeys, conundrum, padded, wilderness, simpler), read with `--prompt` gives the same prompt
  items as a new song brief's plan reads from it, for every row.
- **SC-003**: The same table as brief files without a mark gives prompt items, scores and asks identical to the build
  before this feature (taken from the reading 1 compile of the same text) for every row, and a note for every row whose
  readings differ; with reading 3 planted for unmarked briefs the test fails (AC-2).
- **SC-004**: 100% of reports with a prompt name their reading; a report whose reading is left out fails the test
  (AC-3).
- **SC-005**: Marks 1, 4, "3" and 2.5 are each refused on the command line with `adherence.brief.value`, and nothing is
  reported; through MCP a mark of 4 is refused with `mcp.tool.invalid_arguments` and no reading is given.

## Assumptions

- The newest reading is the one a new song brief is planned with (MG-3948/MG-4134); the check follows it when the
  newest reading changes.
- The mark has the same numbers and meaning as the song brief's `reading` mark (MG-3948): absent means 1, and 1 itself is
  not written, so a stored file keeps its bytes.
- The MCP evaluation tool and stored brief files cannot tell a new brief from a stored one, so without the mark they read
  as stored (reading 1) and the note tells the caller how to ask for the newest reading. A caller writing a new brief
  object adds `"reading": 3`.
- Recorded evidence entries do not change: tests/evidence/entries e02 and e56 check against brief-target sidecars
  (no prompt) and e57 against no brief at all; and every stored brief without a mark reads as before (FR-002).
- Base: fix/brief-faults ac0b4c1225 (MG-4134/MG-4136, reading 3). Builds and tests run only after the lead's gate, in
  one shared build.
