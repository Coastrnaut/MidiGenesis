# Feature Specification: MG-351 Power-loss testing

**Feature Branch**: `worktree-agent-a9d39b3f4f9744adb` (spec directory `351-mg-351-power-loss-testing`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-351 Power-loss testing: Fault-inject process termination and simulated write failure at transaction boundaries. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No loss of acknowledged commits in tested cases; hardware power-cut evidence separate. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 item 5 ("Do not promise hardware-level zero loss; test process kill and
simulated I/O errors and report power-cut separately"); ADR 0001 "Durability and backup". Real-validation gate:
optional actual hardware power-cut validation is separate and is NOT performed or claimed by this feature.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: How does the helper die at an exact statement boundary? → A: The adapter's test-only statement hook (MG-337) calls
  the operating system's immediate self-termination inside the hook, before or after the chosen statement of the chosen
  save; between-saves kills are done by the test killing the helper right after reading an acknowledgement. No clean-up,
  destructors or flushes run.
- Q: When is a save "acknowledged"? → A: When the service's commit returned success and the helper wrote
  `ACK <n> <version id> <envelope hash>` to its output and flushed it; a kill before that line means "not acknowledged".
- Q: How many statements are covered? → A: All statements of the third save of a run (the first saves warm up the file),
  each with a before and an after kill point, found by first running the helper once without a kill to count them.
- Q: Where is the owner power-cut procedure kept? → A: In the feature's research note and evidence README as an optional
  manual procedure, explicitly marked not performed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Saved means saved, even if the studio dies (Priority: P1)

Whenever the studio has told the musician that a change is saved (acknowledged), that change must still be there after
the studio process is terminated at any moment - before, during or after the next save - and the song file must open
cleanly.

**Why this priority**: It is the durability promise that the save badge makes.

**Independent Test**: A helper process saves versions one by one, reporting each acknowledged save; the test terminates
it at every statement of a save transaction and right after the save completes but before it is acknowledged; after
each termination the song is reopened and checked.

**Acceptance Scenarios**:

1. **Given** a process terminated at any tested point, **When** the song is reopened, **Then** every acknowledged
   version is present with its exact content, and the version being saved at the time is either fully present or
   absent (never partial).
2. **Given** any tested termination, **When** reopened, **Then** the integrity check is clean and the next save works.

---

### User Story 2 - A write that fails part-way leaves the song intact (Priority: P1)

If a write fails at any statement of a save (simulated write failure), nothing of that save is visible, the save is
reported failed, and the next save succeeds.

**Independent Test**: For each statement index of a save transaction, inject a failure; check nothing partial is
visible, the head is unchanged, integrity is clean and a retry succeeds.

**Acceptance Scenarios**:

1. **Given** a failure injected at statement k of a save, **When** it fails, **Then** no version, event or blob of that
   save is visible and the head is the previous version.

---

### User Story 3 - The evidence says exactly what was and was not tested (Priority: P2)

The evidence lists the tested termination points and failure points with their results and states plainly that no
hardware power cut was performed; a procedure for an optional owner-run power-cut test is documented separately.

### Edge Cases

- Termination right after the commit and before the acknowledgement: the version may be present (allowed) but must be
  complete.
- Termination during the opening of the store (pragma setup): reopen still works.
- Repeated terminations on the same file (10 cycles): no cumulative damage.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test helper process MUST perform saves on a real song file and report each acknowledged save (version
  id and content hash) before starting the next one.
- **FR-002**: The test MUST terminate the helper at every statement boundary of one save transaction (before each
  statement, after each statement including the commit) and between saves, and check after each termination: all
  acknowledged versions present with equal content; the in-flight version all-or-nothing; integrity clean; a new save
  succeeds.
- **FR-003**: Simulated write failures MUST be injected at every statement of a save in-process; each must leave no
  partial save and keep the previous head.
- **FR-004**: Repeated termination over at least 10 cycles on one file MUST end with all acknowledged versions present.
- **FR-005**: Evidence MUST separate process termination results, simulated write failures, and the (not performed)
  hardware power-cut validation, with an owner procedure for the latter.
- **FR-006**: No claim of hardware power-cut durability is made anywhere.

### Key Entities

- **Kill point**: transaction number, statement index, before/after.
- **Acknowledgement**: version id, envelope hash, printed by the helper after the save returned.

## Success Criteria *(mandatory)*

- **SC-001**: 0 acknowledged versions lost across all tested termination points.
- **SC-002**: 0 partial saves visible after any termination or injected failure.
- **SC-003**: 100% of reopened files pass the integrity check.

## Assumptions

- Process termination is the operating system's immediate termination of the helper (no clean-up code runs); this does
  not model drive write caches or power loss.
- The save under test is a normal version commit through the song workspace service (the most frequent durable write).

## Non-goals

- Hardware power-cut testing, virtual machine power-off, drive cache experiments (optional owner validation only).
