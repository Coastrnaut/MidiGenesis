# Feature Specification: No hash or record of the evidence tool is made from a partial list of files

**Feature Branch**: `feat/mg-4089-5003-5004-evidence-lists`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5003, research's sentence of 2026-12-25: "Every folder walk of mg_evidence whose result is hashed or recorded ends with evidence.io.list when the walk ends with an error."

## Clarifications

### Session 2026-12-26

Answered with documented defaults under the owner's standing rule for reversible choices.

- Q: Which walks are covered? → A: Those whose result is hashed or recorded, and the checks whose clean result is recorded. Walks that only find a program, clean a temporary folder or show a list on the screen are left.
- Q: What if a file is listed but can't be read? → A: The command refuses with `evidence.io.read` where the file's hash would be recorded.
- Q: Which code does a command with its own family use? → A: Its own: the operator session `op.io.list` (exit 3), the operator scan `evidence.input.unreadable` (exit 7).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A folder hash stands for the whole folder (Priority: P1)

A researcher locks a design, a set of scripts or a run folder by its hash, or publishes a release with its list of files. Today, when one folder inside can't be listed, the hash or list is made from
the files met before the fault, and nothing says so. Later the hash differs for no visible reason, or two different folders look the same. The tool must refuse and name the folder.

**Why this priority**: A wrong hash in a record can't be told from a right one afterwards.

**Independent Test**: Make a small folder tree, let the listing of its second folder fail, and ask for each kind of hash and list.

**Acceptance Scenarios**:

1. **Given** a folder whose second subfolder can't be listed, **When** its folder hash is made for a run's inputs, for a kit run's listing or for a cell's workspace, **Then** the command ends with exit 3 and `evidence.io.list` and names the subfolder.
2. **Given** a stage of `run-all` whose output folder can't be listed, **When** its outputs are recorded, **Then** the command ends in the same way and the stage is not recorded as done.
3. **Given** the experiment scripts or a release folder with a subfolder that can't be listed, **When** the script hash or the release manifest is made, **Then** the command ends in the same way, and no new manifest is written.
4. **Given** the same folders without a fault, **When** the commands run, **Then** every hash and list is the same as before this change.

---

### User Story 2 - A check for leaks or stray files does not pass on a partial list (Priority: P2)

Some commands look through all files of a folder for something that must not be there: a file written outside its place, a name in a listener's packet, a marker in an output. If a folder can't be listed,
they must not report that nothing was found.

**Why this priority**: The result is recorded as a clean check, but the fault is rarer than in story 1.

**Independent Test**: Let the listing fail for each of these checks in a made-up folder.

**Acceptance Scenarios**:

1. **Given** a folder that can't be listed to its end, **When** the check for stray files of a kit run, the leak scan of a listening packet, the leak scan of an operator session or the count of a marker in outputs runs, or the files of an operator session are recorded, **Then** it ends with exit 3 or its own refusal, names the folder, and gives no clean result.

### Edge Cases

- A folder that is not there at all: as today for each command (some treat it as empty, some refuse).
- A file inside that can be listed but not read: refused with exit 3 and `evidence.io.read` where its hash would be recorded, instead of an empty hash or the hash of nothing.
- A file that disappears during the listing: left out, as today.
- A link to a file that is gone: refused, because its kind can't be read.
- A resumed `run-all` that can't list its folder: ends before it removes or repeats anything.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every folder walk of the evidence tool whose result is hashed or recorded MUST end with exit 3 and `evidence.io.list` when a folder can't be listed to its end or the kind of an entry can't be read. This covers: the folder hash of a run's inputs, the listing hash of a kit run, the listing hash of a cell's workspace, the outputs of a `run-all` stage, the hash of the experiment scripts, the output list of a release manifest, the list of left-out files in the published view of a kit run, and the map of the files that use a recipe.
- **FR-002**: The same MUST hold for the checks of story 2. A command with its own family of codes keeps that family.
- **FR-003**: The message MUST name the folder or entry with its path below the folder that was walked.
- **FR-004**: Where the hash of a listed file is recorded and the file can't be read, the command MUST end with exit 3 and `evidence.io.read`, and name the file.
- **FR-005**: No record, manifest or earlier file may be written, changed or deleted because of such a refusal. A file that was complete before stays.
- **FR-006**: Without a fault, every hash, list and record MUST be the same as before this change.

### Key Entities

- **Folder hash**: one hash that stands for all files of a folder with their paths.
- **Recorded list**: the files of a stage, a run or a release with their hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 hashes or lists are recorded from a folder that could not be listed to its end.
- **SC-002**: All eight places of FR-001, the check for stray files and the operator scan are shown by a test that fails without this change. The leak scan of a packet, the count of a marker and the files of an operator session use the same listing and are checked by reading.
- **SC-003**: For the made-up folders without a fault, 100% of the hashes are the same as before.

## Assumptions

- The bundle and the lineage check are MG-4089, on the same branch.
- Walks that only find a program, clean a temporary folder or show a list on the screen are not changed. They are named in the plan.
- A record that already holds a wrong hash is not changed. If one is found, the engineering lead is told.
- Tests use made-up folders only.
