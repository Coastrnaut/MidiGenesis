# Feature Specification: The input is kept, and a number is read whole

**Feature Branch**: `feat/mg-4868-4870-files-true` (ledger id MG-4870, spec folder `specs/4870-mg-4870-input-kept-numbers-whole`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4870, points 1 and 2 of research run R286 (25 December 2026, 1,244 commands), allocated by the lead.

## Background (facts at 5403759da5 and on the branch of MG-4755, c3426d0c43)

**Files.** `mgl registers PLAN --out FILE` compared the text of the two names. A network path (`\\localhost\C$\...`) or a hard link to the plan
passed, and the plan was replaced with exit 0 and no backup (R286 cases l2, l3). MG-4755 already compares the files themselves in every
command that names an output. Three gaps stay:

- When the system cannot say whether two existing names are one file, the names decide, and a different spelling counts as another file.
- `midigenesis_ws export` keeps exports out of the song's folder by comparing names. By a network path it replaced the song's own
  `workspace.lock` (case l11) and put a file in the folder (l5).
- No test runs `mgl registers` with a network path.

**Numbers.** These options read only the start of the text and say nothing, exit 0: `compose --tempo 120,5` gives 120 BPM, `--seed 1,500`
and `--seed 1e3` give the song of seed 1, `--seed -1` gives the song of seed 18446744073709551615.

| Program | Options |
|---|---|
| `midigenesis_ws` | `compose --seed --tempo --rounds`, `import --seed`, `history --limit`, `--min-free-mb` (every command that takes it), `library --depth --recent`, `album add-track --seed` |
| `midigenesis` | `listen --repeats --seed`, `judge --seed --threshold`, `lifecycle report --engineer-hours --elapsed-hours --qa-hours`, `lifecycle run --workers --budget --reserve`, `campaign --max-jobs`, `pipeline --seed`, `revisions --generation`, `factory post --parent-attempt` |
| both | `studio lock` and the other studio commands that take a list of track or note numbers |

## Clarifications

### Session 2026-12-25

Answered by the author with documented defaults (autonomous run); each answer can be changed.

- Q: What does a command do when it cannot tell whether two files are one? → A: It refuses. A refused command costs a new file name; a wrong
  guess costs the file.
- Q: Is a decimal comma read as a decimal point? → A: No. `1,500` can mean 1.5 or 1500, so a comma is always refused.
- Q: Is `--seed 1e3` read as 1000? → A: No. Whole numbers are digits only. A tempo, hours, seconds or a threshold may be written `9e1`, as
  the shared reader of `midigenesis` already allows.
- Q: Does `backup --into` a folder inside the song's folder change? → A: No. The song's own backups lie there, and a backup never replaces a
  file.
- Q: What happens to one bad item in a list of track or note numbers? → A: The whole command is refused; before, `12x` meant 12.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan survives every spelling of its name (Priority: P1)

A person asks for the register proposal of a plan and gives an output name that is the plan itself, written another way. The command
refuses and the plan is as it was.

**Why this priority**: the plan can hold hours of manual work, there is no backup, and nothing says that it is gone.

**Independent Test**: run `mgl registers` with a hard link and, on Windows, a network path to the plan as `--out`; exit 5, same bytes.

**Acceptance Scenarios**:

1. **Given** a plan and a hard link to it, **When** `mgl registers PLAN --out LINK` runs, **Then** it exits 5 and the plan has its old bytes.
2. **Given** a plan and its network path, **When** the network path is `--out`, **Then** the same holds.
3. **Given** two existing names of which the system cannot say whether they are one file, **When** a command would write to one and read the
   other, **Then** it refuses, says that it cannot tell, and writes nothing.
4. **Given** an unrelated older file as `--out`, **When** the command runs, **Then** the file is replaced as before.

---

### User Story 2 - A song folder keeps its own files (Priority: P1)

A person exports a song and names a place in the song's own folder by a network path. The command refuses, as it does for the plain path.

**Why this priority**: an export replaced a file that the song folder needs.

**Independent Test**: `midigenesis_ws export DIR --out NETWORK-PATH-OF-DIR/workspace.lock --overwrite`; exit 7, the folder unchanged.

**Acceptance Scenarios**:

1. **Given** a song folder, **When** an export names an existing file in it by a network path with `--overwrite`, **Then** the command
   refuses with the same code and message as for the plain path, and the file has its old bytes.
2. **Given** the same folder, **When** an export names a new file in it that way, **Then** it is refused and no file appears.
3. **Given** a folder beside the song folder, **When** an export goes there by a network path, **Then** it is written as before.

---

### User Story 3 - A number is what the person typed, or it is refused (Priority: P1)

A person types a tempo with a decimal comma or a seed with a thousands sign. The command names the option and the text and writes nothing.

**Why this priority**: the song comes out with another tempo or another seed than asked for, and nothing says so.

**Independent Test**: each option of the table with `1,5`, `-1`, ` 1`, `1x`, and `1e3` for whole numbers; the usage exit code, the option in the message.

**Acceptance Scenarios**:

1. **Given** a song folder, **When** `compose --tempo 120,5` runs, **Then** it exits 2, the message names `--tempo` and `120,5`, and the song
   has no new version.
2. **Given** the same, **When** `--seed` is `1,500`, `1e3` or `-1`, **Then** it is refused in the same way.
3. **Given** `--tempo 92.5` or `--seed 18446744073709551615`, **When** the command runs, **Then** the value is used exactly.
4. **Given** any other option of the table with a text that is not a whole number or a number, **When** its command runs, **Then** it exits
   with the usage code, names the option and does nothing else.

### Edge Cases

- The output does not exist yet: it is never the input, whatever the spelling.
- An output or input that cannot be examined at all (no permission): refused as "cannot tell".
- A number with a point for an option that takes whole numbers (`--rounds 1.5`): refused.
- A number too large for its option: refused, with the range in the message.
- Leading zeros (`007`) are read as 7. A leading plus sign and blanks around a number are refused.
- An option given without a value, where the command reads it as "true": refused as not a number.
- A list of track numbers with one bad item: the whole command is refused, not only that item.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A command that is about to write a file MUST compare the files themselves, not the spelling, with every file it reads.
- **FR-002**: When both names exist and the system cannot say whether they are one file, the command MUST refuse, say so, and write nothing.
- **FR-003**: `mgl registers` MUST refuse a hard link and a network path to its plan with its present code (5) and error id.
- **FR-004**: The rule that exports, archives and albums stay out of a song's own folder, and that an import source or a returning MIDI file
  is not taken from it, MUST hold for every spelling of that folder, with the present codes and messages.
- **FR-005**: Every option of the table in Background MUST take its whole text as a number or refuse it. No option may use a part of the text.
- **FR-006**: The refusal MUST name the option and the text, and say what is allowed. The exit code is the usage code of that command, and
  nothing is written.
- **FR-007**: Whole-number options MUST accept decimal digits only. Hours, seconds, tempo and threshold MUST NOT be below 0.
- **FR-008**: All these options MUST be read by one shared reader, so that a comma or an exponent is judged alike everywhere.
- **FR-009**: Values that were read right before MUST give the same result, bytes included.

### Key Entities

- **Answer about two names**: one file, two files, or not known.
- **Option number**: the option's name, the text as typed, the allowed range, and the value or the refusal.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested spellings of its name, a plan has its old bytes after `mgl registers`.
- **SC-002**: No export reaches a song's own folder by any tested spelling.
- **SC-003**: Each option in the table refuses each bad text for its kind of number; none exits 0.
- **SC-004**: The existing tests of these commands pass without a change to their expected results.
- **SC-005**: With today's fault put back in one place, the test of that place fails; one planted fault for each user story and program.

## Assumptions

- Builds on MG-4755's comparison (branch `feat/mg-4754-4755-no-overwrite`, merged into this branch at c3426d0c43).
- `midigenesis generate --seed 1.5` rounds down with a warning (MG-653). That is said aloud and stays.
- Options meant only for tests (`--fake-...`) and numbers inside JSON files are not part of this feature.
- Paths with letters outside English are MG-3462.
- No network, provider, consent or privacy behaviour is touched.
