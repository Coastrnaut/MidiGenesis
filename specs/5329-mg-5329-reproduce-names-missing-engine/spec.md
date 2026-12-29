# Feature Specification: `reproduce` names a missing engine

**Feature Branch**: `feat/g17-audit-faults-2`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5329: "`midigenesis reproduce` says that an engine is missing and names it, instead of calling it an AI engine."
Acceptance: AC-1 a song file that names an engine outside the catalogue gives an answer that says the engine is missing and names
it; AC-2 an AI or mock engine still gets the sentence about nondeterministic engines.

## Background

An exported song folder holds `generation_settings.json`. `midigenesis reproduce <file>` makes the song again from it and compares.
When it cannot, it says why, after `not reproduced:`, and exits with 5. MG-106 (FR-003) asked for an answer that names missing engines.

**The fault**: an export with an engine that this program does not know is marked "not deterministic". `reproduce` looks at this mark
first and answers "neural/LLM or mock engines are nondeterministic; exact reproduction is not expected". No AI was used. The person
looks for a reason that does not exist and does not learn that another version of the program would help. The answers about missing
engines and about a missing request exist, but no exported file can ever reach them.

## Clarifications

### Session 2026-12-29

- Q: Which reason is named when several hold? → A: One, in this order: an AI or mock engine; no stored request; a missing engine. An
  AI song can never be made again exactly, and without a request nothing can be made at all, whatever the engines are.
- Q: What about a file written when the engine was known, read by a program that no longer has it? → A: The same answer. What counts is
  whether this program has the engine now.
- Q: And a file written when the engine was missing, read by a program that has it? → A: The song is made again and compared.
- Q: Some parts are not made by a catalogue engine but by a tool of the program, for example `harmonize`. → A: They get the same
  answer. It says that the name is not in this program's engine list, which is true for them too.
- Q: Does the exported file change? → A: No. Only the answer changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The missing engine is named (Priority: P1)

A person got a song folder from another version of the program and wants to make the song again.

**Why this priority**: this is the fault. A wrong reason sends the person the wrong way.

**Independent Test**: change the engine name of one track in an exported song's settings to a name that no engine has, and run
`reproduce`.

**Acceptance Scenarios**:

1. **Given** settings whose track names an engine this program does not have, as the export writes them, **When** `reproduce` runs,
   **Then** it says that the engine is missing, names it, says nothing about AI, and exits with 5.
2. **Given** settings written where the engine was known, **When** `reproduce` runs where it is not, **Then** the answer is the same.
3. **Given** two different missing engines on three tracks, **When** `reproduce` runs, **Then** each name appears once.
4. **Given** settings that list a missing engine which this program has, **When** `reproduce` runs, **Then** the song is made again and
   compared.

---

### User Story 2 - An AI song keeps its answer (Priority: P1)

**Why this priority**: that answer is right and must not get lost.

**Independent Test**: the same with the engine names an AI model and the mock write.

**Acceptance Scenarios**:

1. **Given** settings with an AI engine or a mock engine, **When** `reproduce` runs, **Then** the sentence is the one of before,
   letter for letter, and the exit code is 5.
2. **Given** settings with an AI engine and a missing engine, **When** `reproduce` runs, **Then** the AI sentence comes.

---

### User Story 3 - A song without a request says so (Priority: P2)

**Why this priority**: the same wrong sentence came here, for every song exported without a stored request.

**Independent Test**: remove the request from an exported song's settings and run `reproduce`.

**Acceptance Scenarios**:

1. **Given** settings without a request and without an AI engine, **When** `reproduce` runs, **Then** it says
   `no compose request recorded` and exits with 5.

### Edge Cases

- A track without an engine name: the answer says that a track names no engine. No empty name is printed.
- More than five missing names: five are printed, then how many more there are.
- A name with line breaks or of great length: it is printed on one line and cut.
- An imported track is no missing engine, as before.
- A file marked "not deterministic" that shows none of these reasons: the sentence of before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the settings have a request and no AI or mock engine, and a named engine is not in the catalogue of the running
  program, `reproduce` MUST answer `engine missing: 'NAME' is not in this program's engine list, so the song cannot be made again
  exactly`; with several, `engines missing: 'A', 'B' are not in ...`. Each name appears once.
- **FR-002**: An AI or mock engine MUST give the sentence of before, unchanged, whatever else is true of the settings.
- **FR-003**: Settings without a request and without an AI or mock engine MUST give `no compose request recorded`.
- **FR-004**: Settings whose engines are all in the catalogue of the running program and that have a request MUST be made again and
  compared, also when the file lists an engine as missing.
- **FR-005**: A name MUST be printed on one line, cut to 80 bytes at most; at most five names, then `and N more`. A track without a
  name gives `a track names no engine, so the song cannot be made again exactly`, unless a missing engine is named.
- **FR-006**: Exit codes, the first words `identical:` and `not reproduced:`, the exported file and every note MUST stay as they are.
- **FR-007**: The command guide MUST name a missing engine and a missing request among the reasons for exit 5.

### Key Entities

- **Settings file**: `generation_settings.json` of an exported song: the request, the engine of each track, the list of engines missing
  at the export, and the mark "deterministic".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a file with one missing engine the answer holds its name and no word about AI, in both cases of User Story 1.
- **SC-002**: The answer for an AI and for a mock engine is the same text as before, letter for letter.
- **SC-003**: A settings file that gave `identical` before and whose engines this program has gives `identical` now.
- **SC-004**: The checks of SC-001 and of User Story 3 are red on the commit that adds them and green at the tip.

## Assumptions

- Offline and local: no provider, no network, no spend, no privacy change. Tests use made-up names only.
- Evidence: the logs of the tests named in tasks.md, from the gate that records the feature.
- Dependencies: none open. MG-106, which this corrects, is finished; its files stay as they are.
- Out of scope: what the export writes, and which engines the catalogue has.
