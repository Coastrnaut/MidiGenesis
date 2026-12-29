# Feature Specification: A plan that is replaced leaves a copy (PLAN.bak)

**Feature Branch**: `feat/mg-5326-5327-no-silent-loss`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5326, from closeout/overwrites-g17.md, proposal 1. Lead's order of 29 December: "`mgl patch` and `mgl fill` in place drop the comments of a hand-written
plan and leave no copy: keep PLAN.bak as saveAtomic does it now, and name both backups in the note; judge whether comments could stay where the text isn't touched, but
don't build that here."

## What happens today

`mgl patch` and `mgl fill` may write over the plan and the project that they read. They write the plan anew in the standard form: the person's comments, blank lines and
layout are gone. The project leaves a copy of its earlier content (`song.mgproj.bak`), the plan leaves none. A note says so, after it has happened.

## Clarifications

### Session 2026-12-29

Defaults taken without a question (the run is autonomous); each can be changed later.

- Q: What happens to an older copy when the change leaves the plan's text byte for byte as it was? → A: The older copy stays and no note names one: it may still hold the
  hand-written plan, and a copy of an unchanged plan is worth nothing.
- Q: How many copies are kept? → A: One, as for the project. A second change replaces it; the guide says so.
- Q: Does a note name the copy when `--out-plan` replaces a plan that the command didn't read? → A: No, as for the project today; the copy is kept all the same.
- Q: What if the older copy can't be read, so that it couldn't be put back? → A: Refuse before anything is changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The hand-written plan can be had back (Priority: P1)

A person has written a plan with remarks and lets `mgl patch` or `mgl fill` change it in place. Afterwards the earlier plan lies beside it as `song.mgl.bak`, byte for
byte, and the command names it, as it names the project's copy.

**Why this priority**: the remarks are the person's own work and can't be made again from the notes.

**Independent Test**: change a commented plan in place and compare `PLAN.bak` with the earlier plan.

**Acceptance Scenarios**:

1. **Given** a plan with comments and its project, **When** `mgl patch` or `mgl fill` writes over both, **Then** `song.mgl.bak` and `song.mgproj.bak` hold the earlier files byte
   for byte, and two notes name the two copies.
2. **Given** `--out-plan` names another plan that is there already, **When** the command runs, **Then** that plan leaves its copy, too.
3. **Given** `--out-plan` names a new file, **When** the command runs, **Then** no copy is made and nothing is said about one.

---

### User Story 2 - A change that isn't made costs nothing (Priority: P1)

The command refuses the change, or the disk does. The person's plan, project and both older copies are then as they were.

**Why this priority**: a failed save must not cost the older copy either.

**Independent Test**: let the save fail at each of its steps and compare all four files.

**Acceptance Scenarios**:

1. **Given** a plan, a project and older copies of both, **When** the change is refused or the save fails at the plan or at the project, **Then** all four files are as before.
2. **Given** a plan without an older copy, **When** the save fails, **Then** there is no copy afterwards.
3. **Given** a save that was stopped between the plan and the project, **When** the next command finishes it, **Then** `song.mgl.bak` still holds the plan from before that save, until
   that command saves its own change.

---

### User Story 3 - The copy never replaces a file of the command (Priority: P2)

A person takes the copy as the new start (`mgl patch song.mgl.bak ...`) and writes to `song.mgl`. The command doesn't replace the file it reads.

**Why this priority**: a new file that the program names itself can meet a file that the person named.

**Independent Test**: name the copy's place as an input or as the other output.

**Acceptance Scenarios**:

1. **Given** `song.mgl` exists, **When** `mgl patch song.mgl.bak ... --out-plan song.mgl` runs, **Then** it exits 2 and says that the backup of `--out-plan` is the plan it reads;
   nothing is written. The same holds when the copy would be the project or the patch file.
2. **Given** `--out-project song.mgl.bak`, **When** `--out-plan` is `song.mgl`, **Then** it exits 2 and nothing is written.

### Edge Cases

- `song.mgl.bak` is a folder, is read-only or can't be read: the command refuses before it changes anything (exit 3), because it couldn't put the copy back.
- The second change in place replaces the copy: it then holds the result of the first one, no longer the hand-written plan. The project's copy works the same way.
  The command that finishes a stopped save is such a second change, too, when it then saves its own.
- A stop after the copy is made and before the plan is replaced, or while a failed save puts the files back, leaves the present plan as its own copy; the older copy is gone.
  The project's copy has the same limit.
- The change leaves the plan's text as it was (a plan in the standard form, and a change that only the project shows): no new copy, the older one stays.
- The plan is written as JSON (`--out-plan song.json`): its copy is `song.json.bak`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When `mgl patch` or `mgl fill` replaces a plan, the earlier file MUST be kept as `<plan>.bak`, byte for byte. When the new text is
  byte for byte the old one, an older copy MUST stay as it is and nothing is said about a copy.
- **FR-002**: When the replaced plan is the one the command read, a note MUST name its copy, in the words and beside the note for the project. The sentence "no copy of its earlier
  content is kept" MUST go.
- **FR-003**: When the plan and the project are as before after a failure, both copies MUST be as before, too: the older one back in place, a new one removed. When a copy can't be
  put back, the message MUST say so. When the plan itself can't be put back, its copy MUST stay, and the message MUST name it: it is the only place of the earlier plan.
- **FR-004**: When an older copy can't be read or replaced, the command MUST refuse before it changes any file, exit 3.
- **FR-005**: A copy's name MUST count as a file that the command writes: it MUST be refused, exit 2, when it is the plan, the project or the patch file that the command reads, or the
  other output.
- **FR-006**: The save MUST stay whole as MG-5271 requires: both files new or both as before, and a stopped save finished by the next command.
- **FR-007**: Apart from the refusals of FR-004 and FR-005, the plan, the project, the answer and the exit code MUST be as before.
- **FR-008**: The guide to the plan commands MUST name the copy and its limit: only the last change can be taken back.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For both commands the copy equals the earlier plan byte for byte, comments included, and both notes are there. Planted fault: today's save without a copy.
- **SC-002**: In every failed save that the tests of MG-5271 make, and in one at each copy, 4 of 4 files are as before. Planted fault: the older copy of the plan isn't put back.

## Assumptions

- One copy is kept, as for the project. Several copies, or versions of the plan, are another feature.
- The comments themselves aren't kept in the changed plan. Whether they could be is judged in [research.md](research.md) and not built here.
- MG-5271's FR-009 ("the folder's content as before") no longer holds for the plan's copy; that feature's text isn't changed.
- The words of the note are new for the plan and wait for the owner's yes.

## Privacy

Nothing is sent. The copy holds the same text as the plan, remarks included, and lies beside it: a person who gives away the folder gives it away, too.
