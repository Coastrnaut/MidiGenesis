# Feature Specification: The usage of `mgl compile` explains every option it takes

**Feature Branch**: `feat/small-s1-music-language`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-4034. "Every option that `mgl compile` takes is in the usage text and in the README with one line on what it does,
found by a check over the parser."

## The problem

Main already names all 14 options in both texts (MG-4283, MG-5008). Two things are missing. Eight options are only named,
without a word on what they do: `--out`, `--seed`, `--project`, `--base`, `--source-map`, `--engine-mode`,
`--follow-chords`, `--no-guard-pad-bass`. And the present test looks for three fixed names, so an option added tomorrow can be forgotten.

## Clarifications

### Session 2027-01-01 (defaults, reversible)

- Q: May several options share one explaining line? → A: Yes, if the option's own word stands in that line.
- Q: What does a plain person read for `boundary-aware`? → A: what happens to the notes (a held closing tone), not the internal word "cell".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person reads what an option does (Priority: P1)

A person types `midigenesis mgl` and reads, for every option of `mgl compile`, what it does.

**Why this priority**: it is the whole feature.

**Independent Test**: run `midigenesis mgl` and read the compile entry.

**Acceptance Scenarios**:

1. **Given** the program, **When** the person runs `midigenesis mgl` with nothing after it, **Then** the compile entry shows each
   option in its command lines and once more in an explaining line.
2. **Given** `docs/mgl/README.md`, **When** the person reads the compile entry there, **Then** it has the same lines.

### User Story 2 - A new option can't be forgotten (Priority: P2)

A developer adds an option to the program's list and forgets the texts; a test names it.

**Why this priority**: it keeps story 1 true.

**Independent Test**: run the check with an invented option added to the list it read.

**Acceptance Scenarios**:

1. **Given** the program's own list with one more option, **When** the check runs, **Then** it names that option.
2. **Given** a text that has `--seed-keys` but lost `--seed`, **When** the check runs, **Then** it names `--seed`.

### Edge Cases

- An option that stands only in the entry of another subcommand counts as missing.
- An option that stands only in the command lines (in brackets), without words, counts as not explained.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The compile entry of the usage MUST show every option of the program's list as a whole word in its command lines.
- **FR-002**: The same entry MUST explain every option: its whole word stands outside the command lines and brackets.
- **FR-003**: The compile entry of `docs/mgl/README.md` MUST have the same lines as the usage.
- **FR-004**: The check MUST take the options from the list that the program itself uses, not from a list of its own.
- **FR-005**: The options, their effects, exit codes, notes and files MUST stay as they are.

### New sentences shown to the person

- `--out names the MIDI file to write. --project also saves the song as a project; --base compiles over a saved song and keeps its locks`
- `--seed chooses one of the possible results (default 1); the same plan, options and seed give the same notes`
- `--source-map writes which line of the plan each note came from`
- `--engine-mode boundary-aware ends each section of a lead track on a held closing tone; default leaves the line as the engine wrote it`
- `--follow-chords moves the strong-beat notes of a lead engine to the chord; without it the engine plays as before`

- `--no-guard-pad-bass keeps the notes as the engine wrote them`
- README, above the list on the pad and bass guard: `In detail:` in place of `These options are not in the list above:`, which was no longer true

None is about money, keys, consent, privacy, deleting or a send.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 14 of 14 options are explained in both texts (today 6 of 14).
- **SC-002**: An option missing from either text is named by the check, in every one of three tried cases (new option, `--seed`
  lost, option only under another subcommand).

## Assumptions

- Other subcommands are out of scope; the ledger names `mgl compile` only.
- No planted fault is run: no risk area (decision 494). The three cases are tried inside the test on changed copies of the text.
