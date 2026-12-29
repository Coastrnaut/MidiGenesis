# Feature Specification: A file is reported as written only when it is

**Feature Branch**: `feat/mg-4757-4760-record-safety`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MG-4760: seam preview, metric cards, the factory provenance record, the factory picks and the developer theory fixtures report a file as written only when it is; `studio audibility plan` refuses when a mix file could not be copied; written bytes stay identical." Source: findings 1 to 3 of section 6 and section 8 of the research sweep of 2026-12-25. The build agent confirmed each one by reading the code.

## Clarifications

### Session 2026-12-25

Autonomous run: reversible defaults recorded by the build agent, not owner approvals.

- Q: Which commands are the six places? → A: `midigenesis seam-preview`; `studio metrics card --all --markdown`; `factory provenance step` and `factory provenance historical` (one shared writer); the picks that a factory batch puts into `0 Play first`; `studio theory fixtures`; and `studio audibility plan`.
- Q: May a page that was replaced before the failed one be put back? → A: No. Pages written before the failure stay, each complete; the error names the page that failed. This is what the command does today.
- Q: What if the mix changes between the check at the start of the plan and the copy? → A: The copied files must have the hash that the cell names; else the command ends with `studio.io.audibility` (FR-005).
- Q: Does an unplayable plan of an earlier run stay when a copy fails? → A: Yes, the earlier `plan.json` and `jobs.tsv` are not touched; the command ends with an error, so the person knows that no new plan was made.
- Q: Does the developer's `manifest.json` of the theory fixtures count as well? → A: Yes. `studio theory fixtures write-manifest` writes it with the same kind of step, so FR-001 to FR-003 apply to it.
- Q: The file is complete and has its name, but the disk doesn't confirm the folder: is that a failure? → A: No. The new file is in place, so "not written" would be untrue. The command succeeds and adds a remark. The provenance record is the exception: it is taken away again and the command fails, because it must never stand unconfirmed.

## User Scenarios & Testing *(mandatory)*

Several commands hand their text to the system and ask at once whether all went well. At that moment part of the text may still wait in memory. When the disk is full, the last part is lost only afterwards, and the command
has already reported success. The person finds a cut-off file later, or never.

### User Story 1 - A full disk is reported (Priority: P1)

A person writes seam previews, metric cards, a provenance record or the picks of a batch to a disk that is full. The command names the file, says that it was not written, and ends with an error.

**Why this priority**: today a cut-off file is reported as finished.

**Independent Test**: let the write of one named file fail inside each command and read its answer and the folder.

**Acceptance Scenarios**:

1. **Given** a disk that takes no more bytes, **When** `seam-preview`, `studio metrics card --all --markdown`, `factory provenance step` or the picks of a batch write a file, **Then** the command ends with an error that names the file, and no cut-off file has the wanted name.
2. **Given** an older file with the same name that may be replaced, **When** the write fails, **Then** the older file is unchanged.
3. **Given** a provenance record at the wanted place, **When** the command runs, **Then** it is refused as today and never replaced, also when the file appears during the run.
4. **Given** a disk that confirms the file but not its folder, **When** one of the commands of FR-001 other than `factory provenance` writes it, **Then** the command succeeds, the complete file is there and a remark says that the folder was not confirmed.
5. **Given** the same disk, **When** `factory provenance` writes its record, **Then** the command ends with an error and no record is left.
6. **Given** no connection and a write that fails, **When** the error is shown, **Then** it names no path other than the one the person gave and the file's name, and nothing was sent.

---

### User Story 2 - A mix that was not copied is not planned (Priority: P1)

`studio audibility plan` prepares listening jobs from finished mixes. When a file of a mix can't be copied, the command names it and stops, and does not write a plan that contains the job.

**Why this priority**: the failure is ignored today, and the job would be rendered with an older or missing file.

**Independent Test**: block the place of one file of the mix.

**Acceptance Scenarios**:

1. **Given** a mix file that can't be copied, **When** the plan is made, **Then** the command ends with `studio.io.audibility`, naming the file, and the job is not in a plan.
2. **Given** a file with other content under the name of a mix file, also of one that this mix does not have, **When** the plan is made, **Then** the command ends with `studio.output.exists`, names the file, and changes nothing (MG-4917).
3. **Given** a mix that changes after the plan has checked it and before it is copied, **When** the copies are compared with the hash that the cell names, **Then** the command ends with `studio.io.audibility`, says that the mix changed, and writes no plan.

---

### User Story 3 - The developer's test values are complete (Priority: P3)

A developer writes the theory test values. A failed write is an error, so that no cut-off test value is committed.

**Why this priority**: only developers run it.

**Independent Test**: the same injected failure.

**Acceptance Scenarios**:

1. **Given** a failing write, **When** `studio theory fixtures` writes its files, **Then** it ends with `studio.io.output`, naming the file.

### Edge Cases

- One of many pages fails: the pages before it stay, the command stops and names the failed one.
- The output folder can't be made: an error, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: These writers MUST report success only after the system has confirmed the whole file: `midigenesis seam-preview`; `studio metrics card --all --markdown`; `factory provenance step` and `factory provenance historical`; the picks that a factory batch puts into `0 Play first`; `studio theory fixtures`; and `studio audibility plan`. When only the folder of a finished file is not confirmed, the file counts as written and the command MUST add a remark. The provenance record is the exception: it MUST be taken away again and the command MUST fail.
- **FR-002**: When a write fails, no partly written file MUST have the wanted name; a file that was there before MUST be unchanged.
- **FR-003**: The error MUST name the file and keep the error code and exit code that the command already has for a failed write.
- **FR-004**: The provenance record MUST never replace a file, also not one that appears during the run.
- **FR-005**: `studio audibility plan` MUST end with `studio.io.audibility`, naming the file, when a file of a mix can't be read or copied, and MUST NOT write a plan that contains that job. A file with other content under the name of a mix file, also of one that this mix does not have, is never removed: MG-4917 refuses it with `studio.output.exists` before anything is written. The copied files MUST have the hash of the mix that the cell names.
- **FR-006**: The bytes of every file written without a failure MUST be the same as before.
- **FR-007**: The commands MUST work without a connection, and no error MUST contain more than the path that the person gave and the file's name.

### Key Entities

- **Writer**: a command step that makes one file from finished text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With an injected failure, 6 of 6 places end with an error that names the file.
- **SC-002**: 0 cut-off files have a wanted name after those failures.
- **SC-003**: The existing tests of these commands pass unchanged.

## Assumptions

- After a failed `studio audibility plan` an earlier `plan.json` and `jobs.tsv` stay as they were, while the job folders may already hold new files. The next plan uses those with the right content; the mix is compared before the first copy, so no copy of a mix that changed is left.
- The picks of an earlier run are moved to `earlier` before the new ones are written; when a later write fails, they stay there. The copied MIDI files of the picks are outside this feature.
- FR-004 has the limit of MG-4757: on a disk that can neither rename exclusively nor make a second name for a file, the file is made under its own name, only when that name is free; a program that ends in that instant leaves a part of it.
- A power cut is outside the promise beyond what the shared safe write already gives.
- Writers that the sweep did not name are outside this feature.
- The failure is injected in the test; no disk is filled.
