# Feature Specification: A development resume never changes a registered run's folder

**Feature Branch**: `feat/mg-5366-resume-keeps-run-folders`
**Feature id**: MG-5366 (repairs the resume of `mg_evidence run-all`, MG-950 and MG-4536)
**Created**: 2026-12-30
**Status**: Draft
**Input**: `mg_evidence run-all --resume DIR --dev-bin X` on the folder of a stopped registered run-all isn't refused.
It removes the folder of each entry that it can't take over from the journal, and writes summary.json with mode dev.
Source: finding F6 of the independent reader's report on MG-5356.

## Words

- **Run folder**: the folder of one `run-all`, with its journal, plan, summary and one folder per entry (`E-NN`).
- **Registered run**: a run with the frozen evidence programs (`--bin-root`). Its results can be evidence.
- **Development run**: a run with any other build (`--dev-bin`). Its results are never evidence.
- **Kind** of a run folder: registered, development, or not known.
- **Unfinished entry**: an entry that was started, and whose end isn't in the journal.

## Clarifications

### Session 2026-12-30 (nobody was asked: recorded defaults, each reversible)

- Q: Where does a new run write its kind? → A: Into the journal's first record. A new field in plan.json would change the
  plan's hash, so older stopped runs would plan and run everything again (FR-005, FR-007, FR-008).
- Q: Refuse a folder of unknown kind, or let it be resumed? → A: Refuse it when it holds something that could be lost.
  MG-5356 treats a missing mark the same way (FR-003).
- Q: Does a damaged entry file in a run whose journal says development stop the resume? → A: No. A stopped run often
  leaves such a file, and the entry runs again anyway (Edge Cases).
- Q: Is the other mix, a registered resume of a development folder, part of this feature? → A: No. The order names only the
  development resume. It is written down in the Assumptions and reported.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The records of a registered run survive a wrong resume (Priority: P1)

A registered run of all entries stops part way: a crash, a power cut, a full disk. The operator, or a script, resumes
its folder with the development programs by mistake. Today the unfinished entry's folder is deleted, the entry runs
again with the development programs, and the summary is replaced by one that calls the whole run a development run. The
resume must be refused instead, and nothing in the folder may change.

**Why this priority**: what is lost is evidence. A run of record can't be made again at the same cost, and the folder no
longer shows that it was one.

**Independent Test**: a made-up registered run folder, stopped after its first entry, with an unfinished second entry
and a summary. Resume it with the development programs; compare every file before and after.

**Acceptance Scenarios**:

1. **Given** the folder of a registered run that stopped after its first entry, **When** the operator resumes it with
   `--dev-bin`, **Then** the resume is refused with exit code 7 and names the file that shows that the run was
   registered, and every file of the folder is unchanged, with none added or removed.
2. **Given** the same folder, written before this feature, so that only its results say that they are registered,
   **When** it is resumed with `--dev-bin`, **Then** the outcome is the same.
3. **Given** the folder of a registered run that had finished, **When** it is resumed with `--dev-bin`, **Then** the
   outcome is the same.

---

### User Story 2 - A folder whose kind can't be told is kept (Priority: P2)

A run folder from before this feature stopped so early, or is so damaged, that nothing in it says which kind of run made
it. When it holds an entry's files or a summary, a development resume is refused, because it could be a registered run.

**Why this priority**: the loss is the same, but the case is rare and only old or damaged folders are concerned.

**Independent Test**: a made-up run folder without any mark of its kind, with one unfinished entry folder.

**Acceptance Scenarios**:

1. **Given** a run folder whose journal doesn't say its kind and which holds an unfinished entry's files that don't say
   it either, **When** it is resumed with `--dev-bin`, **Then** the resume is refused with exit code 7, names that entry
   and changes nothing.
2. **Given** a run folder without a mark of its kind that holds no entry's files and no summary, **When** it is resumed
   with `--dev-bin`, **Then** it is resumed as today: there is nothing to lose.

---

### User Story 3 - A resume with the right programs works as before (Priority: P1)

A stopped run is resumed with the kind of programs that made it. It goes on as it does today.

**Why this priority**: the resume exists so that a stopped run isn't lost. A guard that stops the right resume would
take that away.

**Independent Test**: the same made-up folders, each resumed with the kind of programs that made it.

**Acceptance Scenarios**:

1. **Given** the stopped registered run of story 1, **When** it is resumed with `--bin-root`, **Then** the finished
   entry is kept with every file unchanged, the unfinished one runs again, and the summary says registered.
2. **Given** a stopped development run, made before or after this feature, **When** it is resumed with `--dev-bin`,
   **Then** the finished entry is kept, the unfinished one runs again, and the summary says development.

### Edge Cases

- **Mixed folder**: a folder that holds both development and registered marks counts as registered.
  From MG-5367 on, its `--bin-root` resume is refused too (FR-004 there).
- **Damaged result in a development run**: when the journal says that the run is a development run, an entry file that
  can't be read doesn't stop the resume; the entry runs again, as today. A mark that says registered always stops it.
- **Damaged result in an older folder**: when the journal doesn't say the kind, one development mark beside a file that
  can't be read isn't enough: that file could be a registered run's. The resume is refused and names the file (FR-003).
- **Damaged journal**: a mark in a journal record that doesn't pass its own checksum doesn't count. A journal damaged in
  the middle keeps today's answer (`stale_journal`, nothing changed) unless the folder is refused first.
- **No journal, no folder**: today's answers and exit codes stay.
- **Empty entry folder**: holds nothing to lose and doesn't count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a resume with development programs changes anything in the run folder, the program MUST find out the
  folder's kind. It only reads for that.
- **FR-002**: A development resume of a registered run's folder MUST be refused with exit code 7 and the code
  `evidence.refused.resume_mode`. The message names the file that shows the kind and says that nothing was changed and
  what the operator can do.
- **FR-003**: A development resume of a folder of unknown kind MUST be refused in the same way when the folder holds an
  entry's files or a summary. The kind is unknown when neither the journal nor each of these says development.
  An entry says development when each of its result, manifest and running state that is there says so. One that says
  neither, or can't be read, makes the kind unknown, as in MG-5356.
- **FR-004**: A refused resume MUST NOT create, change or remove any file in the run folder, temporary leftovers included.
- **FR-005**: A new run MUST write its kind into the journal with the first record, before the first entry starts. So a
  run that stops at any later moment has a known kind.
- **FR-006**: The kind of an older folder MUST be told from what the run wrote: the summary, the self-check result, and
  each entry's result, manifest and running state. One mark that says registered decides.
- **FR-007**: A resume with the programs of the run's own kind MUST behave as before this feature: the same entries kept
  and run again, the same summary, the same content root of the bundle, the same exit codes.
- **FR-008**: Old journals without the kind MUST stay readable.

### Key Entities

- **Mark of the kind**: a field in a file of the run folder that says registered or development. Where it lies and what
  its values are is in the data model.
- **Refusal**: exit code, code and message; the shape of today's refusals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every made-up folder of a registered run (stopped, finished, old, new), a development resume leaves 100%
  of the files with the same bytes, and adds or removes none.
- **SC-002**: The same holds for a folder of unknown kind that holds an entry's files.
- **SC-003**: Every made-up folder that is resumed with its own kind of programs ends complete, with the finished entry's
  files unchanged.
- **SC-004**: Every existing test of the resume passes unchanged.

## Assumptions

- The only way to change a registered folder with development programs that this feature covers is `run-all --resume`. A
  new run refuses a folder that isn't empty already. The dry run of one entry is MG-5356.
- A registered resume of a stopped **development** run isn't refused today either: finished development entries would be
  kept in a summary that says registered. No record is lost, but the summary would be wrong. It isn't part of MG-5366;
  reported to the lead for a ruling.
- A registered resume still removes the folder of its own unfinished entry and runs it again. That is how a resume works
  (MG-789, MG-971), and it stays.
- The message is a text that a person sees: the owner approves its wording.
- The existing tests of a stopped run stop it at one point. The tests that stopped it at every point were taken out of
  CTest on 2026-12-15; bringing one back is MG-5368, not this feature.
- The command `selfcheck` with development programs replaces selfcheck.json in a registered folder (research R3). That is
  another command and isn't covered; reported to the lead.
- No option overrides the refusal. An operator who wants a development run starts a new folder.
- Nothing here sends anything to a provider, and no key is read.
