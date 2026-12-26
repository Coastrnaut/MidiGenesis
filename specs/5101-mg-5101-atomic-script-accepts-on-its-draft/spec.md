# Feature Specification: An atomic script decides on proposals only when it has ended well

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5101: "`proposals accept` inside `studio run --atomic` doesn't write to main before the script has ended well."

**The fault in this version** (read in the code, not reproduced): an atomic script works on a draft and puts the result into the song only when every line succeeded. Accepting a proposal doesn't follow that: it always writes into the main line at once. When a later line fails, the script reports a failure and that nothing was committed, but the accepted proposal is in the song. When all lines succeed, the script finds that the main line has moved, by its own line, and refuses to commit the rest.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed script leaves the song alone (Priority: P1)

Someone runs an atomic script that accepts a proposal and then does more. A later line fails. The song and the proposal are as before the script.

**Why this priority**: "atomic" is a promise about the person's song, and today it is broken without a word.

**Independent Test**: run an atomic script with an accept and a failing line; compare the main line and the proposal's state before and after.

**Acceptance Scenarios**:

1. **Given** a proposal that waits, **When** an atomic script accepts it and a later line fails, **Then** the main line has the same version as before, the proposal still waits, and the kept draft holds the accepted music.
2. **Given** the same script with a rejection instead, **When** a later line fails, **Then** the proposal still waits.
3. **Given** the program is ended after the accept and before the commit, **Then** the main line is unchanged and the proposal still waits.

---

### User Story 2 - A successful script commits everything at once (Priority: P1)

The same script without a failing line puts the accepted proposal and its other edits into the song as one version.

**Independent Test**: run an atomic script with an accept and a further edit; the main line has one new version with both, and the proposal is accepted.

**Acceptance Scenarios**:

1. **Given** an atomic script with an accept followed by an edit, **When** all lines succeed, **Then** the main line has exactly one new version that holds both, and the proposal is recorded as accepted with that version.
2. **Given** an edit before the accept in the script, **Then** the proposal is checked against the script's own newest version, by the same rules as against the main line outside a script.
3. **Given** one proposal is accepted twice in a script, or accepted and rejected, **Then** the second line is refused as already decided.

### Edge Cases

- The main line was changed by someone else while the script ran: the script refuses to commit as today, and the proposal still waits.
- The script commits, but the record of the decision can't be written: the script succeeds with a warning that names the proposal, as for a single accept today.
- The program is ended between the commit and the record of the decision: the music is in the song and the proposal still waits, as after a single accept today. Accepting it again finds nothing to change.
- A trial run (`--dry-run`) of the script decides nothing and records nothing.
- The script's target isn't the main line: an accept is refused before anything is changed, because proposals are made for the main line.
- An accept that is refused inside the script is recorded as a refusal, as today: it says what was tried and changes no music.
- A script that isn't atomic, and a single command, work as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Accepting a proposal in an atomic script MUST change only the script's draft until the script commits.
- **FR-002**: The check for a newer version, the locks and conflicts MUST be applied against the script's newest version, with the same rules, codes and exit codes as against the main line.
- **FR-003**: A decision (accepted or rejected) of an atomic script MUST be recorded only after the script has committed; an accept names the committed version. When the script changed no music, its rejections MUST be recorded at its successful end.
- **FR-004**: When an atomic script fails, is stopped or can't commit, every proposal it decided on MUST still wait.
- **FR-005**: A second decision on one proposal in the same script MUST be refused as already decided.
- **FR-006**: An accept in an atomic script whose target isn't the main line MUST be refused with `studio.usage.script_branch`.
- **FR-007**: Scripts that aren't atomic, trial runs and single commands MUST behave as today.
- **FR-008**: The result of an accept line in an atomic script MUST say that the decision takes effect when the script commits.

### Key Entities

- **Proposal**: music that an AI role or a tool offers for the main line; it waits until it is accepted or rejected.
- **Atomic script**: a list of commands that change the song together or not at all.
- **Draft of the script**: the line of versions that the script works on; it is kept when the script fails.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested failures of an atomic script the main line and the waiting proposals are the same as before it.
- **SC-002**: In 100% of the tested successful scripts the main line gets exactly one new version with all of the script's changes.
- **SC-003**: With each planted fault a test turns red.

## Assumptions

- The names of the draft and the texts about what stays are MG-4811's.
- MG-4929 changes how the end of the script compares the main line; this feature relies only on that comparison existing.
- Other commands that write to the main line without naming a branch aren't changed here; MG-4811 names them in the result of a failed script.
