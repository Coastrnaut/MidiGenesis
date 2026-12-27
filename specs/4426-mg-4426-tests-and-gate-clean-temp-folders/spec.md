# Feature Specification: Tests and the gate clean up their temporary folders

**Feature Branch**: `feat/mg-4425-4426-cleanup`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4426 (reserved, C:/GIT/MidiGenesis-tmp/alloc-after-q.md): "the gate gives its tests one temp folder of its
own and removes it after a pass; tests remove their own temp folders, read-only files included"; the lead's task text of
2026-12-23: also after a break-off, only the own left-overs, one shared helper instead of one repair for each test, never
a folder that another running test uses. Reason: the owner had to order a manual clean-up of the whole disk; thousands of
the folders came from killed tests.

Words used here:

- **test program**: one named program inside a test runner (`mg_core_tests`, `mg_qt_tests`, `mg_studio_tests`), started as
  `<runner> <program>`.
- **run folder**: the one temporary folder that a run of a test program, or a gate, makes for itself. Everything that the
  run and its child programs put into "the temporary folder" lands in it.
- **left-over**: a run folder whose run has ended without removing it (killed, crashed, power cut).

## Clarifications

### Session 2026-12-23

Autonomous run: each question was answered with the recommended default.

- Q: Is the folder of a failed test kept for a look? → A: No, only with `MG_KEEP_TEMP=1`; a failure is repeated with that
  setting (FR-002, FR-007).
- Q: May a run remove left-overs of other test programs too, so that the folder gets clean faster? → A: No, only its own;
  the gate's run folder and the 24 hour rule cover the rest (FR-003, FR-005).
- Q: How long does the folder of a failed or broken-off gate stay? → A: Until the first gate that starts an hour or more
  after its last use; the logs of the gate lie elsewhere and stay (FR-012).
- Q: What counts as "still used" when the run itself was killed but a program it started goes on? → A: A test program
  started by it keeps the folder. Another kind of program doesn't; on Windows its open files can't be removed, and the
  runner ends such programs together with the test (FR-004).
- Q: Does the 24 hour rule of the gate, which once removed folders of other sessions, stay? → A: Yes, but it leaves work
  folders of Git and protected names alone (FR-013).
- Q: Which steps of a gate use the run folder? → A: The test steps. A build starts helper programs that live on after the
  gate (compiler cache, debug information); they would lose their temporary folder with it (FR-010).
- Q: What if a folder that may go has an entry with a protected name inside? → A: That entry stays unopened, the rest goes,
  and the output says how many stayed. Only a run that ends normally removes everything that it made itself (FR-005, FR-012,
  FR-013).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A test leaves nothing behind (Priority: P1)

A developer runs a test program. When it ends, passed or failed, the temporary folder of the computer looks as before.

**Why this priority**: hundreds of test programs run many times a day; each folder left behind stays for good.

**Independent Test**: start a planted program that writes files, a read-only file among them, into the temporary folder;
compare that folder before and after.

**Acceptance Scenarios**:

1. **Given** a test program that writes files and folders into the temporary folder, **When** it returns with success, with
   a failure, or ends itself early with the normal exit call, **Then** nothing of it is left there.
2. **Given** one of its files is read-only, **When** it ends, **Then** this file is gone too.
3. **Given** the developer asked to keep temporary folders (`MG_KEEP_TEMP=1`), **When** it ends, **Then** the run folder
   stays and its path is printed.

---

### User Story 2 - A killed test is cleaned up by its next run (Priority: P1)

A test is killed by a time limit. The next run of the same test program removes what the killed run left behind, and
nothing else.

**Why this priority**: killed runs made most of the folders of 2026-12-23, and no code of theirs can run any more.

**Independent Test**: kill the planted program while it holds its folder, start it again, and look at the folders of the
killed run, of another program and of a run that is still going on.

**Acceptance Scenarios**:

1. **Given** a left-over of the same program, **When** the program starts again, **Then** the left-over is gone.
2. **Given** another run of the same program is still going on, **When** the program starts, **Then** the folder of the
   other run is untouched.
3. **Given** a killed run whose child program is still running, **When** the program starts again, **Then** the folder
   stays until that child has ended.
4. **Given** a left-over of another program, or a folder that merely looks like one, **When** the program starts, **Then**
   it is untouched.
5. **Given** a killed test of the studio that left settings folders in the user's data, **When** the same program starts again, **Then**
   the settings folders with the name of that run are gone and all others are untouched (FR-009).

---

### User Story 3 - The gate leaves nothing behind (Priority: P2)

A gate gives its test steps one run folder. After a pass the folder is gone. The folder of a gate that failed or was
broken off is removed by a later gate.

**Why this priority**: it covers what does not run through a test runner: scripts, compilers, the command line programs.

**Independent Test**: planted gates in a made-up repository: one that passes, one that fails, and old folders beside them.

**Acceptance Scenarios**:

1. **Given** a gate whose test step writes into the temporary folder, **When** the gate passes, **Then** the file was written
   inside the gate's run folder and the folder is gone.
2. **Given** a gate that fails, **When** it ends, **Then** its run folder is still there for a look.
3. **Given** the run folder of an earlier gate that nobody has used for an hour, **When** a new gate starts, **Then** it is
   gone; **Given** it is still in use or younger, **Then** it stays.
4. **Given** an old entry in the shared temporary folder that is a work folder of Git or has a protected name, **When** a
   gate starts, **Then** it stays.

---

### User Story 4 - The comparison tests stop leaving one folder per run (Priority: P2)

The Python tests that compare the old and new analysis of E04, E50, E56 and E58 leave the folder of their old side at
every run (117 folders named `r7_e04_old_...` and alike on 2026-12-23).

**Why this priority**: a plain fault with four known places.

**Independent Test**: run the comparison part with the keep option and count the folders afterwards.

**Acceptance Scenarios**:

1. **Given** a comparison that keeps the new side for a later look, **When** it ends, **Then** the folder of the old side
   is gone and that of the new side is there until the test has looked at it.

### Edge Cases

- The temporary folder does not exist or can't be written: the test program runs as today, without a run folder.
- A test program started by another test program uses the run folder of the program that started it.
- A test program whose caller set a temporary folder for just this test: the run folder lies inside that folder.
- The run ends while its current folder lies inside the run folder: the folder goes all the same.
- Two runs of the same program start at the same moment: both get a folder of their own and neither removes the other's.
- A process number is used again after a restart: the new run doesn't mistake an old folder for its own.
- A left-over can't be removed (a file is still open): the run goes on; the next one tries again.
- A run folder without a readable owner note is never removed by a test program.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every test program started by a test runner MUST get a new run folder inside the temporary folder it was
  started with, and the run and its child programs MUST use it as their temporary folder.
- **FR-002**: The run folder MUST be removed when the program ends by returning or by the normal exit call, whatever the
  result, read-only files included.
- **FR-003**: At its start a test program MUST remove the left-overs of the same program of the same runner in the same
  temporary folder.
- **FR-004**: A run folder MUST NOT be removed by another run while the run that made it, or a test program started by
  it, is still running.
- **FR-005**: A folder MUST count as a left-over only when its name has the form of a run folder of this program and its
  owner note names this program. Everything else MUST stay untouched. An entry with a protected name inside a left-over
  MUST stay, unopened; the rest goes.
- **FR-006**: A test program started by another one MUST use the run folder of the starting run and MUST NOT remove it.
- **FR-007**: `MG_KEEP_TEMP=1` MUST switch off every removal by test programs and print the run folder that is kept.
- **FR-008**: When no run folder can be made, the program MUST run as before; a removal that fails MUST NOT change the
  result of the test.
- **FR-009**: The settings folders of a killed Qt test outside the temporary folder (Qt's test area in the user's data)
  MUST be removed together with its left-over, and only those that carry the unique name of that run.
- **FR-010**: A gate MUST make one run folder in its temporary folder and use it as the temporary folder of its test steps.
  Other steps MUST keep the shared temporary folder.
- **FR-011**: The gate MUST remove its run folder after a pass, and keep it after a failure.
- **FR-012**: A gate MUST remove at its start the run folders of earlier gates that no gate holds and that were last used
  an hour ago or earlier; it MUST NOT remove others.
- **FR-013**: The gate's removal of old entries (24 hours) MUST leave entries that are work folders of Git and entries
  with a protected name, without opening the latter. Inside a folder that goes, also an earlier gate's run folder, entries
  with a protected name stay unopened, the rest goes, and the output says so.
- **FR-014**: `MG_KEEP_TEMP=1`, `MG_GATE_PRUNE_TEMP=0` and `-DGATE_PRUNE_TEMP=OFF` MUST switch off the removal of
  earlier gates' folders as they do for old entries today; `MG_KEEP_TEMP=1` also keeps the gate's own folder.
- **FR-015**: The comparison tests of E04, E50, E56 and E58 MUST remove the folder of the old side in every case, also with `MG_KEEP_TEMP=1`.
- **FR-016**: The build guide MUST describe the run folders, what is removed when, and how to keep a folder.

### Key Entities

- **Run folder**: name (kind, program, process), owner note, held or free.
- **Owner note**: a small file in the run folder; it names the runner and program and is held as long as the run or a test
  program started by it is running.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a run of a test program that returns, the number of entries in the temporary folder is the same as
  before.
- **SC-002**: After a killed run and one more run of the same program, no entry of either is left.
- **SC-003**: Each rule that keeps a folder (in use, child still running, other program, no note, work folder, protected
  name, younger than its limit) has a planted folder that would be removed if the rule were taken out.
- **SC-004**: A passed gate leaves no entry in the shared temporary folder.
- **SC-005**: No single test had to be changed for stories 1 and 2.
- **SC-006**: docs/guides/build.md describes the run folders, what is removed when, and how to keep a folder (FR-016).

## Assumptions

- All programs of the three test runners share one start routine, so one place is enough. C++ tests with a main of their own
  (in tests/evidence, tests/oracles, tests/daw and tests/ledger_cpp) are not covered and stay as today; inside a gate the gate's run
  folder covers them.
- Python tests that are killed are covered by the gate's run folder; outside a gate they stay as today.
- Folders made before this feature are not touched by it: the old entries that begin with `mg` go with the gate's 24 hour
  rule, the 117 old `r7_...` folders need one removal by hand, which the report names.
- `governance.temp_leak` keeps counting what a test leaves in its temporary folder; for programs of the test runners it now
  checks the shared removal instead of each test's own. This changes MG-1199: the extended check gets four more subjects, and a
  file left by a program of the runners is removed instead of reported (MG-1199 amendments/001.md).
- The build guide (docs/guides/build.md, "Tests under load") is the public page that names this behaviour, and it changes.
