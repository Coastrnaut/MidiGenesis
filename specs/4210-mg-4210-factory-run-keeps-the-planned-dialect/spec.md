# Feature Specification: A planned run reads its songs in the dialect it was planned with (MG-4210)

**Feature Branch**: `feat/mg-4210-planned-dialect`

**Created**: 2026-12-22

**Status**: Draft

**Input**: "With a cell list, the dialect given at `factory plan` isn't used by `factory run`. Every cut inside a line is then held and the record
doesn't say why." Ledger row MG-4210. Source: research's check of the published build 1996e5c352 on 2026-12-22.

**The words used here**: a *dialect* is the kind of chart a song is written in: `funk`, `industrial` or `mixed` (either of them). A *cell list*
is the simple song list of the factory; it names no dialect. A *brief pool* is the richer list; its profiles name the dialect. A *cut* is the
place where two replies of one song meet. A song is *held* when a person must decide how its replies are joined.

## Clarifications

### Session 2026-12-22

No person was asked. Each answer is the careful and reversible default.

- Q: Is the dialect of a brief pool written into the plan too? → A: No. The pool's hash is in the plan already, and the plans of pools stay as
  they are (FR-008).
- Q: Does `factory plan --dialect` add the dialect to an older plan without one? → A: No, it is refused. Adding it would change a plan that a
  person may have approved and sent songs under (FR-005).
- Q: May a run still name a dialect when its plan has none? → A: Yes, as today. The run's summary file names it (FR-004).
- Q: May two runs of such a plan use two dialects? → A: No (2026-12-23). The songs of one folder would be read in two ways and the summary would name
  only the last. The first dialect given is kept; another one is refused (FR-010).
- Q: Where is it kept? → A: In a small file of its own. The plan was approved without a dialect and stays as it is (FR-004).
- Q: May a dialect come later, after runs without one? → A: Yes. Songs cut inside a line were held until then, so none was read in another dialect.
- Q: Is a run without a dialect warned about before its first send? → A: No new warning. The plan prints the dialect when it has one, and a held
  song says that it is missing (FR-001, FR-006).
- Q: Are songs that were held before this change joined now? → A: No. A person accepts them as before (Out of Scope).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The run uses the dialect of the plan (Priority: P1)

A person plans a run from a cell list with `--dialect funk`, approves the plan and starts the run without naming the dialect again. One song is
cut in the middle of a line. Today the song is held, although the cut could be decided by reading it as funk.

**Why this priority**: a good song waits for a person only because a word given once was forgotten.

**Independent Test**: plan with a dialect, run without one, with a made-up song that is cut inside a line.

**Acceptance Scenarios**:

1. **Given** a run planned from a cell list with `--dialect funk`, **When** `factory run` starts without `--dialect` and a song is cut inside a
   note line, **Then** the song is joined and delivered as if `--dialect funk` had been given at the run.
2. **Given** the same planned run, **When** `factory rerun` sends one cell again without `--dialect`, **Then** the planned dialect is used too.
3. **Given** the same planned run, **When** the run's summary file is written, **Then** it names the dialect `funk`, not `unknown`.

---

### User Story 2 - Another dialect than the approved one is refused (Priority: P1)

A person approves a plan for funk and later types `--dialect industrial` by mistake. The songs would be read in a way nobody approved.

**Why this priority**: the approval covers the plan, and the dialect is part of it.

**Independent Test**: plan with one dialect and run with another, and count the sends.

**Acceptance Scenarios**:

1. **Given** a run planned with `--dialect funk`, **When** `factory run --dialect industrial` is started, **Then** it is refused, the message
   names both dialects and says that the plan was approved with `funk`, nothing is sent and no file of the run changes.
2. **Given** the same plan, **When** `factory run --dialect funk` is started, **Then** it runs.

---

### User Story 3 - A held song says that the dialect is missing (Priority: P1)

A run was planned without a dialect. A song is cut inside a line and held. Today the note shows only the place of the cut, so the person looks
for a fault in the song.

**Why this priority**: without the reason nobody can put it right for the next run.

**Independent Test**: run a made-up song that is cut inside a line, with no dialect anywhere, and read the note.

**Acceptance Scenarios**:

1. **Given** a run folder planned before this change, or planned without a dialect, **When** it is run without a dialect, **Then** it runs as
   before and the approved plan keeps its hash.
2. **Given** such a run, **When** a song is cut inside a line, **Then** it is held, and the note says that no dialect was given to read the cut
   against and names the three values.
3. **Given** such a run, **When** it is run with `--dialect funk`, **Then** it runs with funk, as before.
4. **Given** the run of scenario 3, **When** it is run again without a dialect, **Then** funk is used; **When** it is run with
   `--dialect industrial`, **Then** it is refused, nothing is sent and no file of the run changes.

### Edge Cases

- `factory plan --dialect funk` is called again on a folder whose plan names no dialect: refused (FR-005). Otherwise the word would be lost
  again.
- `factory plan` is called again on a folder planned with funk, without a dialect: it shows the same plan with the same hash.
- The run comes from a brief pool: `--dialect` is refused as today, and the pool's own dialect is used as today.
- The run is started detached or from the studio's run page: the planned dialect is used, because it is read from the plan (FR-002).
- A folder whose earlier run had a dialect, made by a program before this change: the dialect is taken from the run's summary file.
- The file with the kept dialect is damaged: refused by name, nothing is sent.
- A folder made by `factory interleave`: that command has no `--dialect`, so its plans name none and behave as in User Story 3.
- The value is not one of the three: refused as today.
- A dialect is known, and digits stand on both sides of the cut or the two readings differ: held for that reason, as today.
- No dialect is known: the missing dialect is always the reason shown for a cut inside a line, also when digits stand on both sides, because the
  cut is not examined further.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `factory plan` with `--dialect` MUST write the dialect into the plan of a new run folder, so that it is part of the plan hash the
  person approves, and MUST print it.
- **FR-002**: `factory run` and `factory rerun` MUST use the dialect of the plan when none is given, wherever a dialect is used: in joining the
  replies, in checking the joined song and in the run's summary file.
- **FR-003**: When a dialect is given that differs from the one in the plan, the command MUST be refused with the code
  `factory.dialect_changed`. The message MUST name both and say that the plan was approved with the first. Nothing is sent and no file of the run
  changes. This holds for `plan`, `run`, `rerun` and a detached start.
- **FR-004**: A plan without a dialect MUST keep its content and its hash, and its run MUST behave as before, with and without `--dialect`. A new
  plan for which no dialect is given MUST be the same as one made before this change.
- **FR-005**: `factory plan --dialect` on a run folder whose plan names no dialect MUST be refused with `factory.dialect_changed`. The message MUST
  say what the person can do: give the dialect at `factory run`, or plan a new folder.
- **FR-006**: When a song is held at a cut inside a line because no dialect is known, the note MUST say that no dialect was given to read the cut
  against, name `funk`, `industrial` and `mixed`, and say that a later run may give one. The place of the cut stays in the note as before.
- **FR-007**: The request text of every cell, the approval rules, the guards and the number of sends MUST stay as they are. No song is sent again
  because of this change.
- **FR-008**: A run from a brief pool MUST behave as before, and its plan MUST keep the same content.
- **FR-009**: The command guide MUST describe the four rules: planned, kept, refused, missing.
- **FR-010**: When the plan names no dialect, the first dialect that is given at a run MUST be kept in the run folder before the first song of that
  run is sent. Later runs and reruns MUST use it when none is given, and another one MUST be refused with `factory.dialect_changed` before
  anything is sent or changed. A kept dialect that can't be read MUST be refused with `factory.dialect_unreadable`; it is never
  treated as "no dialect".

### Key Entities

- **Plan of a run**: the approved list of cells and settings. New: the dialect, only when it was given at planning.
- **Kept dialect**: the first dialect given at a run of a plan without one; a file of its own in the run folder.
- **Note of a held song**: the reason a person reads. New: the missing dialect as a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test, a song cut inside a line is delivered in 1 of 1 runs when the dialect was given only at planning, and the joined text
  is byte for byte the same as in a run where it was given at the run.
- **SC-002**: A different dialect leads to 0 sends and 0 changed files.
- **SC-003**: 100% of the songs held at a cut inside a line for want of a dialect name this reason.
- **SC-004**: The plan hash of a run without a given dialect is the same before and after the change.
- **SC-005**: With the fault put back (the note without the reason), the test fails.
- **SC-006**: In a folder without a planned dialect, a second dialect leads to 0 sends and 0 changed files.

## Assumptions

- A dialect written into the plan of a brief pool would add nothing: the pool's hash is in the plan and the pool names its dialect.
- A run without a dialect stays allowed. Forbidding it would break plans that people have already approved.
- The three dialect names and their meaning stay as they are.

## Out of Scope

- A dialect for each run in the order file of `factory interleave`.
- Guessing the dialect from the text of a reply.
- Deciding again about songs that are already held; a person can accept them as before.
