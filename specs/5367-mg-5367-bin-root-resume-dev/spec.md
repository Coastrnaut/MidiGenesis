# Feature Specification: A registered summary never holds results of a development run

**Feature Branch**: `feat/mg-5367-bin-root-resume-dev` (built on MG-5366)
**Feature id**: MG-5367 (repairs the resume of `mg_evidence run-all`, MG-950 and MG-4536)
**Created**: 2026-12-30
**Status**: Draft
**Input**: `mg_evidence run-all --resume DIR --bin-root B` on the folder of a stopped development run keeps the entries that
the development programs finished, runs the others with the frozen programs, and writes summary.json with mode registered.
Source: MG-5366, Assumptions; reserved by the lead on 2026-12-30.

## Words

- **Run folder**, **registered run**, **development run**, **unfinished entry**: as in MG-5366.
- **Mark**: a field in a file of the run folder that says registered or development. The list is in the data model.
- **Mixed folder**: a run folder that holds marks of both kinds.

## Clarifications

### Session 2026-12-30 (nobody was asked: recorded defaults, each reversible)

- Q: Refuse the resume, or run the development entries again with the frozen programs? → A: Refuse. Running them again
  would remove their folders, and the journal would still begin as a development run's. For a development run a new folder
  costs nothing more. For a registered run that was once resumed with development programs it does: its good entries are
  made again in the new folder. Nothing is lost from the old one (ruling 566).
- Q: What happens with a folder that has no mark at all? → A: It is resumed as before. MG-5366 already treats a missing
  mark as a real run until shown otherwise; refusing here would stop older registered runs from being continued.
- Q: Is one development mark enough, even on an entry that would run again anyway? → A: Yes. The rule stays short, and
  nothing is lost by it.
- Q: What does the operator read for a mixed folder? → A: One sentence that is the same for both kinds of resume, because
  neither can go on. MG-5366's advice to resume with the frozen programs would be wrong there (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Development results don't become evidence (Priority: P1)

An operator stops a development run of all entries and later resumes its folder with the frozen programs, by mistake or to
save time. Today the finished development entries stay, and the summary calls the whole run registered. The resume must
be refused, and nothing in the folder may change.

**Why this priority**: a reader of the summary, or a bundle made from it, would take development results for evidence.

**Independent Test**: a made-up development run folder, stopped after its first entry. Resume it with the frozen programs;
compare every file before and after.

**Acceptance Scenarios**:

1. **Given** the folder of a development run that stopped after its first entry, **When** the operator resumes it with
   `--bin-root`, **Then** the resume is refused with exit code 7 and names the file that shows that it was a development
   run, and every file of the folder is unchanged, with none added or removed.
2. **Given** the same folder from before MG-5366, so that only its results say development, **When** it is resumed with
   `--bin-root`, **Then** the outcome is the same.
3. **Given** the folder of a development run that had finished, **When** it is resumed with `--bin-root`, **Then** the
   outcome is the same.

---

### User Story 2 - A folder that is mixed already is named as such (Priority: P2)

A folder was resumed with the wrong programs before this feature and holds results of both kinds. The operator must read
that it can't be continued with either, instead of being sent from one refusal to the other.

**Why this priority**: rare, and nothing is lost; but wrong advice costs time.

**Independent Test**: a made-up folder whose first entry is a development result and whose second is a registered one.

**Acceptance Scenarios**:

1. **Given** a mixed folder, **When** it is resumed with `--bin-root`, **Then** it is refused with exit code 7, the message
   names one file of each kind and tells the operator to start a new folder, and no file changes.
2. **Given** a mixed folder, **When** it is resumed with `--dev-bin`, **Then** the outcome and the message are the same.

---

### User Story 3 - The right resume works as before (Priority: P1)

A stopped registered run is resumed with the frozen programs. It goes on as it does today, also when it is older than
MG-5366.

**Why this priority**: a stopped registered run must stay resumable; its entries can't be made again at the same cost.

**Independent Test**: made-up registered folders, new and older, each resumed with the frozen programs.

**Acceptance Scenarios**:

1. **Given** a stopped registered run, made before or after MG-5366, **When** it is resumed with `--bin-root`, **Then** the
   finished entry is kept with every file unchanged, the unfinished one runs again, and the summary says registered.
2. **Given** a stopped registered run whose unfinished entry left only a log, from before MG-5366, **When** it is resumed
   with `--bin-root`, **Then** it goes on in the same way.

### Edge Cases

- **Self-check result**: the self-check can be run later with development programs on a registered folder. Its result
  saying development is no mark.
- **Damaged journal record**: a mark in it doesn't count (MG-5366).
- **Damaged result file**: says nothing, so it is no mark.
- **Another reason to refuse**: a registered resume passes today's checks first; their answers stay as they are.
- **No journal, no folder**: today's answers and exit codes stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a resume with registered programs changes anything in the run folder, the program MUST look for marks
  of a development run. It only reads for that.
- **FR-002**: When there is such a mark, the resume MUST be refused with exit code 7 and the code
  `evidence.refused.resume_mode`. The message names the file that shows it, says that nothing was changed and what the
  operator can do.
- **FR-003**: A refused resume MUST NOT create, change or remove any file in the run folder, temporary leftovers included.
- **FR-004**: For a mixed folder the message MUST be the same for both kinds of resume: it names one file of each kind and
  says to start a new folder. MG-5366 counts a mixed folder as registered; its `--bin-root` resume, which MG-5366 allows, is refused from now on.
  For `--dev-bin` only the message changes; code and exit code stay.
- **FR-005**: Marks of a development run MUST be read from the journal, the summary, and each entry's result, manifest and
  running state, not from the self-check result.
- **FR-006**: A registered resume of a folder without a development mark MUST behave as before this feature: the same
  entries kept and run again, the same summary, the same exit codes.

### Key Entities

- **Mark** and **refusal**: as in MG-5366.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every made-up folder with a development mark (stopped, finished, old, new, mixed), a registered resume
  leaves 100% of the files with the same bytes, and adds or removes none.
- **SC-002**: Every made-up registered folder that is resumed with registered programs ends complete, with the finished
  entry's files unchanged.
- **SC-003**: Every existing test of the resume passes unchanged, those of MG-5366 included.

## Assumptions

- Only `run-all --resume` is concerned. A new run refuses a folder that isn't empty already.
- An older folder without any mark could be a development run that stopped before its summary, and in which every finished
  entry failed before it wrote its kind (a log may be there). It can't be told from a registered one and is resumed as
  before; such entries stand in the summary as failed and aren't run again.
- The separate preflight command for a resume isn't changed: it can pass, and run-all still refuses.
- The messages are texts that a person sees: the owner approves their wording.
- No registered test stops a run at every point (MG-5368).
- No option overrides the refusal.
- Nothing here sends anything to a provider, and no key is read.
