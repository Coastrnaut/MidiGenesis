# Feature Specification: The gate runs the pinned commit's own gate script

**Feature Branch**: `feat/g-build-prov`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-1285 (owner decision 323 starts it). In worktree mode the gate tests a pinned commit, but it ran the steps and
filters of the checkout it was started from. Gate G-R8-10c therefore ran another commit's core test filter than the one it
was judging. The gate must hand over to the pinned commit's own gate script, once, and every manifest must say which script ran.

## Clarifications

### Session 2026-12-21

Answered with documented defaults (no blocking questions, project rule).

- Q: What happens when the pinned commit is older than this feature? → A: The gate is refused before any step. Running the
  caller's steps instead would repeat the fault this feature removes; that commit's own checkout still has a working gate.
- Q: Which runs are new for the evidence check? → A: Runs whose id is a time at or after 2026-12-24 00:00 UTC.
- Q: Must the hash equal that of the committed file on every platform? → A: Yes; line ends are normalised before hashing.
- Q: Does the workflow form hand over as well? → A: Yes, each action does. If the pinned commit's default steps differ from
  the registered ones, the existing refusal of prepare applies and names both lists.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The candidate's own steps are run (Priority: P1)

The lead starts a gate for a pinned commit from a checkout at another commit. The steps, filters and commands are those of
the pinned commit.

**Why this priority**: evidence for a commit is wrong when another commit's rules decided what was tested.

**Independent Test**: in a planted miniature repository, commit a gate script with an extra marker step on a second commit,
start the gate from the first commit with the second one pinned, and read the manifest.

**Acceptance Scenarios**:

1. **Given** a pinned commit whose gate script has a step that the caller's script does not know, **When** the gate is run
   with that step named, **Then** the step runs, passes and is in the manifest.
2. **Given** the same run, **When** the manifest is read, **Then** its gate-script hash equals the hash of the script as
   committed at the pinned commit and differs from the caller's.
3. **Given** a pinned commit with another default step list, **When** the gate is run without naming steps, **Then** the
   pinned commit's list is run.
4. **Given** a failing step, **When** the gate ends, **Then** its exit code is the same as without a hand-over.
5. **Given** the workflow form of the gate (prepare, then one action per step), **When** it runs with a pinned commit,
   **Then** each action also uses the pinned commit's script.

---

### User Story 2 - The hand-over happens once (Priority: P1)

**Why this priority**: a gate that starts itself again and again never ends and holds the machine.

**Independent Test**: count the hand-over lines in the output of a planted run.

**Acceptance Scenarios**:

1. **Given** a run with a pinned commit, **When** it runs, **Then** the output shows exactly one hand-over and each step ran once.
2. **Given** the guard option set on the pinned script itself, **When** it is started, **Then** it runs the steps itself
   without a hand-over.
3. **Given** the guard option set by hand on another commit's script, **When** it is started, **Then** it is refused before any step.

---

### User Story 3 - A manifest without the script hash is refused (Priority: P2)

**Why this priority**: without the check a wrong script would go unnoticed again.

**Independent Test**: check planted manifests with and without the hash, dated before and after the start date of the rule.

**Acceptance Scenarios**:

1. **Given** a new run's manifest without the hash, **When** the gate-evidence check reads it, **Then** it is refused and
   the reason names the missing hash.
2. **Given** a manifest whose hash is not 64 lower-case hexadecimal digits, **When** it is checked, **Then** it is refused at any date.
3. **Given** a recorded manifest from before the start date without the hash, **When** it is checked, **Then** the result
   is the same as before this feature.

### Edge Cases

- The pinned commit has no gate script, or one from before this feature: the gate is refused before any step, and the
  message says to start it from a checkout at that commit.
- A run is resumed: the hand-over happens again, to the script of the run's own commit, and passed steps are skipped.
- No worktree mode: no hand-over; the manifest holds the hash of the script that ran.
- The checkout wrote the script with other line ends than the commit: the hash is the same.
- An option that the caller's script does not know is refused by the caller, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In worktree mode the run, prepare and step actions MUST be carried out by the gate script of the checked-out
  pinned commit, with the options of the original call.
- **FR-002**: The caller MUST NOT judge step names or default steps before it hands over; the pinned commit's script does.
- **FR-003**: The hand-over MUST happen at most once per action. The guard is the option `GATE_SCRIPT_PINNED`.
- **FR-004**: With the guard set in worktree mode, a script that differs from the pinned commit's script MUST be refused before any step.
- **FR-005**: A pinned commit without a gate script that supports the guard MUST be refused before any step with a
  message that names the commit and the remedy.
- **FR-006**: Every manifest MUST hold `gate_script_sha256` in its `build` block: the SHA-256 of the gate script that ran,
  with CRLF line ends read as LF.
- **FR-007**: The exit code and the output of the pinned run MUST reach the caller unchanged; the build-share lock of the
  caller MUST stay held until the run ends.
- **FR-008**: The gate-evidence check MUST refuse a manifest of a run started at or after the start date that has no hash,
  and a manifest of any date whose hash is malformed. Other results MUST stay as they are.
- **FR-009**: No test of this feature may start a real gate or touch the machine's gate worktree or token folder.

### Key Entities

- **Caller**: the checkout and script the gate was started from.
- **Pinned script**: the gate script in the gate worktree at the pinned commit.
- **Gate manifest**: the record of a run; its `build` block gains one field.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a planted run the manifest's hash equals the pinned commit's script hash in 100% of the runs with a pinned commit.
- **SC-002**: Each planted run shows exactly one hand-over, and 0 when the guard is set.
- **SC-003**: Three planted faults are each caught: a script without the hand-over, a script that ignores the guard, and an
  evidence check without the new rule.
- **SC-004**: All existing gate tests pass; manifests of earlier runs get the same verdict as before.

## Assumptions

- The start date of FR-008 is 2026-12-24 00:00 UTC, so that gates running while this feature waits for its merge stay
  recordable. It is one constant and can be moved.
- The hash is compared with the commit by a person or a later tool; the evidence check starts no version-control process for it.
- Hand-over covers the script and the helper scripts beside it, because the pinned script loads its own neighbours.
