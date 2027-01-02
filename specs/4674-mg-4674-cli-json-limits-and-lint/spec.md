# Feature Specification: A stopped campaign keeps its work, and plans are read by one rule

**Feature Branch**: `feat/mg-4674-4511-4691-lost-work`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4674: "A plan over the caps is refused on the CLI; mgl.lint reads a legacy JSON plan as mgl.validate does; a test cancels a campaign batch after one candidate." With research's sentences of 2026-12-25.

## Why

A campaign makes songs for hours without a person. Today Ctrl+C ends the program in the middle of a job. A stop during the first set of songs has a worse fault inside the program: with 0 generations the best of the
songs made so far is stored as the finished job, and Resume never makes the others.

A plan in JSON is read by several commands. They don't use the same limits, and `mgl.lint` refuses an old plan that `mgl.validate` accepts.

## Words

- **Campaign**: a list of jobs in one file; each job makes a set of songs, improves it over a number of generations and keeps the best.
- **First set**: the songs that a job makes before the first generation.
- **Old plan**: a song plan of the first round, without a version number; it is upgraded when it is read.
- **Value**: each object, list, text, number, true, false or null in a JSON plan, the outermost one included.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Stop a campaign without losing work (Priority: P1)

A person starts `midigenesis campaign songs.json --dir out`, needs the computer, and presses Ctrl+C. The finished jobs are kept, the program says how to go on, and `--resume out` makes the rest.

**Why this priority**: it is the only fault here that loses work.

**Independent Test**: start the real program, send it Ctrl+C during a job, look at its text, its exit code and its folder, then resume.

**Acceptance Scenarios**:

1. **Given** a running campaign, **When** the person presses Ctrl+C once, **Then** it stops after the song that is being made, the finished jobs stay, the running job isn't recorded, the text says "stopped after N of M jobs; continue with --resume DIR", and the exit code is 130.
2. **Given** that campaign, **When** it is resumed to the end, **Then** every best song has the same bytes as in a campaign that was never stopped.
3. **Given** a job with a first set of 8 songs and 0 generations, **When** the stop comes after the first song, **Then** the job is not recorded, and Resume makes it with all 8.
4. **Given** the stop comes when the last job is already finished, **Then** the campaign is complete, and the exit code is as without a stop.
5. **Given** a campaign that was asked to stop, **When** the person presses Ctrl+C again, **Then** the program ends at once, as it does today.

---

### User Story 2 - Every command reads a plan with the same limits (Priority: P2)

**Why this priority**: a plan that one command accepts and another refuses can't be trusted, and a limit that comes after upgrading is no limit.

**Independent Test**: plans with exactly the limit and one more, through each command.

**Acceptance Scenarios**:

1. **Given** a JSON plan with 100,001 values, **When** it is validated, formatted, compiled or linted, on the command line or by an assistant, **Then** it is refused with `mgl.schema.too_many_elements`.
2. **Given** one with exactly 100,000 values, **Then** it isn't refused for its number of values.
3. **Given** a JSON plan nested 33 deep (the outermost value counts as 0), **Then** it is refused with `mgl.schema.too_deep`; one nested 32 deep isn't refused for its depth.
4. **Given** a project file with more values than that, **Then** it opens as before.

---

### User Story 3 - An old plan can be linted (Priority: P2)

**Why this priority**: an assistant is told that a plan is broken although the program can read it.

**Independent Test**: one old plan through `mgl.validate` and `mgl.lint`.

**Acceptance Scenarios**:

1. **Given** an old JSON plan that `mgl.validate` accepts, **When** `mgl.lint` reads it, **Then** it is linted, and the notes about the upgrade are among the findings.
2. **Given** a plan that isn't old, **When** it is linted, **Then** the answer is as before.
3. **Given** any plan file, **When** it is read by these commands, **Then** the file isn't changed.

### Edge Cases

- Ctrl+C before the first job: nothing is recorded, and the same text follows with 0 jobs.
- Ctrl+C during a later generation: the songs of that generation are given up; the job isn't recorded.
- Ctrl+C and the time limit of the campaign come together: the stop by the person is named.
- A rejected job counts as finished, as today.
- The computer is switched off or the program is killed: as today, the finished jobs are there.
- `--max-jobs` reached: as today, exit code 0.
- A JSON plan with a byte order mark: read as by `format`.
- A JSON plan over 1 MiB: refused with `mgl.schema.too_large` by every command, as a text plan is. Today `compile` reads JSON up to 16 MiB.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The first Ctrl+C during `midigenesis campaign`, also with `--resume`, MUST stop the campaign after the song that is being made. A second one MUST end the program at once.
- **FR-002**: A stop MUST keep every finished job and MUST NOT record the job that was running.
- **FR-003**: When the stop comes before the first set is complete, the job MUST count as stopped for every number of generations, 0 included.
- **FR-004**: After a stop the program MUST print how many jobs are done and how to go on, and MUST end with exit code 130.
- **FR-005**: A stopped and resumed campaign MUST give the same songs as one that ran through. A campaign that isn't stopped MUST give the same bytes as before.
- **FR-006**: The plan limits, depth 32 and 100,000 values, MUST apply when the JSON text is first read, before upgrading, and MUST come from one place for validate, format, compile, lint and the tools for assistants.
- **FR-007**: The general JSON limits MUST stay as they are.
- **FR-008**: `mgl.lint` MUST load a plan exactly as `mgl.validate` does, and MUST return the upgrade notes among its findings.
- **FR-009**: No reading MUST change the plan file.

### Who reads a plan how

| Reader | Loading |
|---|---|
| validate, compile, inspect and the other `mgl` commands; the studio's plan editor; `mgl.validate` | same loading |
| `mgl.lint` | same loading (new) |
| format, diff; the test whether a file is a plan | their own steps after the one shared first reading |
| Register planner, compile tool for assistants, the critique tests of the lab, the benchmark | unchanged, because they give back or measure plan text of today's version; they already use the limits |
| Song folders for assistants, a plan imported into a song, the plan inside a song | unchanged, because this text is stored: an upgraded plan would differ from the stored one |

### Visible wording (defaults, for the owner)

| Case | Words |
|---|---|
| Stopped | stopped after 3 of 10 jobs; continue with --resume out |

### Key Entities

- **Campaign folder**: as today; no new field.

## Success Criteria *(mandatory)*

- **SC-001**: After a stop, 0 unfinished jobs are recorded as finished, for 0 and for more generations.
- **SC-002**: After stop and resume, 100 % of the best songs have the bytes of the campaign that ran through.
- **SC-003**: Exactly 100,000 values and depth 32 pass, 100,001 and depth 33 are refused, in each of the 5 readers.
- **SC-004**: The old plans of the test folder get the same yes or no from `mgl.lint` and `mgl.validate` about being readable.

## Tests and planted faults

Patches: `C:/GIT/MidiGenesis-tmp/w-4674/planted/`.

| Point | Test | Planted fault that turns it red |
|---|---|---|
| US1-1, FR-001, FR-004 | `cli.campaign_stop`: the real program and a real Ctrl+C | No handler for the signal (today) |
| US1-1, FR-002 | the same | The exit code is 0 after a stop |
| US1-2, FR-005, SC-002 | the same, resumed and compared | The unfinished job is recorded |
| US1-3, FR-003, SC-001 | `core.campaign_stop` | A stop during the first set isn't seen with 0 generations (today) |
| FR-001 | `core.campaign_stop`: stop during a generation | The stop is looked at only between generations (today) |
| US1-4 | `core.campaign_stop` | A late stop makes a complete campaign "stopped" |
| US1-5 | `core.campaign_stop`: the second signal in a program of its own | The second signal is swallowed |
| US2-1, US2-2, FR-006, SC-003 | `core.plan_limits` through each reader | 100,001 values accepted (general limits, today) |
| US2-3 | the same | Depth 33 accepted |
| US2-4, FR-007 | the same: a JSON text of 100,001 values read as general JSON | The general limits lowered |
| US3-1, FR-008, SC-004 | `core.plan_limits`: old plans through both tools | Lint without upgrading (today); separately, the notes left out |
| US3-2 | `backlog.cap_0255.*` and the lint tests, unchanged | A finding added to a plan of today's version |
| US3-3, FR-009 | the same: the file's bytes compared | none: no code writes the file; the comparison only guards |

## Clarifications

### Session 2026-12-26

Unattended run: careful defaults, all reversible.

- Q: Which exit code? → A: 130, what shells use for a program ended by Ctrl+C. The numbers 0 to 10 have other meanings, and 0 would look finished.
- Q: Is Ctrl+Break the same? → A: yes on Windows. Closing the window or logging off ends the program as today.
- Q: Does compile keep 256 KiB as validate does? → A: no. Plans between 256 KiB and 1 MiB compile today, and they go on compiling. Its JSON limit becomes the 1 MiB that text plans have.
- Q: Do other long commands stop the same way? → A: not here. Only `campaign`.

## Assumptions

- MG-4511 adds staged campaigns to the same command after this feature and uses the same stop.
- Two programs that resume one folder at the same time belong to MG-4589.
