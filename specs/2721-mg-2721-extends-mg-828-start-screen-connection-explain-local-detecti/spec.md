# Feature Specification: MG-2721 One end-user journey for the RP-178 fixes (extends MG-828)

**Feature Branch**: `feat/spec-ahead-3` (spec directory `2721-mg-2721-extends-mg-828-start-screen-connection-explain-local-detecti`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2721 extends MG-828 (R8-448, R-IDEA-40254). AC-1: AC1 remainder: locks by track id,
markers/key changes, MCP=CLI validate, per-request cancel, spend limits, promote merges (MG-829..834) (residual after
MG-828). Test backlog.r8_448.ac01 [fail: planted: MG-828 behaviour reverted to its passed state, so this ask fails]."

**Extends**: MG-828 (pass: the start screen explains why a local model was not detected, and cancelling the connect flow
restores the offer). The RP-178 end-user audit also asked for six fixes, each delivered and passed separately: MG-829
(locks by track id), MG-830 (markers and key changes survive import and export), MG-831 (MCP and CLI validate agree),
MG-832 (one cancel stops one request), MG-833 (spend limits and the request journal) and MG-834 (promotion keeps main
edits; approval provenance). The full review marked R8-448 partial because no single check shows a person's path through
all of them. This feature adds that path as one offline journey; it adds no new behaviour.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: How does the journey run the MCP and CLI validate parity step without Qt? → A: (changed 2026-12-31) It takes the
  `midigenesis`, `midigenesis_ws` and `midigenesis_ws_mcp` executables as arguments, makes a workspace with the second, and compares
  `midigenesis mgl validate --json` with the tool of the third on the same plan, offline; the test
  is registered only where the targets exist, and the journey refuses to report OK when the step could not run (never a
  silent skip).
- Q: How are the planted reversions applied? → A: Through the check's `--plant <step>` self-test mode, which leaves
  out or changes, in that step, the call or the input that the feature put right (changed 2026-12-31); the normal run uses no plant,
  and each plant must make the journey fail at that step for its expected reason (SC-002).
- Q: Does each step re-implement its predecessor's test? → A: No; each step reuses the predecessor check's fixture and
  public calls in one shared fresh workspace, so the steps see each other's state (the lock from step 3 must still hold
  in step 7).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One person's session exercises every RP-178 fix in order (Priority: P1)

A musician opens the studio offline. The start-screen offer is shown and no local model is found; they cancel the
connect flow and the offer is unchanged (the explanation text they see is studio-window text, checked by the split). They import a MIDI file with section markers and a key
change, which keeps both. Their song has two tracks both named Piano; they lock the second. An AI role (a scripted mock)
proposes an MGL plan: the MCP and CLI validators give the same result. One scripted request is cancelled and the next is
answered. A request beyond the session's spend limit is refused before sending, and every sent request has a journal
record. The AI works on a draft; the person edits main meanwhile; promotion keeps the main edit (or shows a conflict) and
the approved offline change is recorded as authored by the offline engine. The locked second Piano is unchanged
throughout, and the first is editable.

**Why this priority**: It is the whole of the residual.

**Independent Test**: The journey runs offline with mocks in a fresh workspace and asserts each step's observable result;
reverting any one predecessor's behaviour (planted) makes the journey fail at that step and name it.

**Acceptance Scenarios**:

1. **Given** no local model and no key, **When** the journey starts, **Then** a cancel of the connect flow leaves the offer
   mode and choice unchanged (the not-detected sentence is checked by the studio-window split).
2. **Given** each later step, **When** it runs, **Then** its result equals the passed predecessor's acceptance result
   (named per step in the plan).
3. **Given** the journey, **When** a step sends a request, **Then** a scripted provider answers it, so nothing goes out and
   nothing is spent. That holds because the check makes no other provider. The network isn't watched, neither for the check
   nor for the three programs it starts (`midigenesis`, `midigenesis_ws`, `midigenesis_ws_mcp`).
4. **Given** the lock set in the step locks, **When** the later steps have edited, promoted and approved, **Then** the locked Piano has the
   same values and the same bytes in the song's JSON as right after the lock, and the other Piano has taken its edit.
5. **Given** a program that isn't there, **When** the journey runs, **Then** it fails at the step validate and names the program; it never
   says OK (backlog.r8_448.ac01_plants).

### Edge Cases

- A step's predecessor result changes on purpose later (a new MG id): the journey step is updated with that id, never
  silently relaxed.
- The studio-window parts (composer cancel button, cost panel, studio promotion dialog, Connect Claude dialog text) are
  not in this Qt-free journey; they stay covered by their gui.* tests and are proposed as a studio-window split.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One offline journey check MUST run, in order: cancel of the connect flow restoring the offer (MG-828's Qt-free half; the not-detected sentence is studio-window text and stays with gui.r6_connect_local_not_ready_explained, split MG-2721-gui); MIDI
  import of markers and a key change (MG-830); duplicate-name tracks locked by id (MG-829); MCP and CLI validate parity on
  one plan (MG-831); per-request cancel then next request answered (MG-832); spend limit refusal before send and journal
  records (MG-833); draft promotion keeping a main edit and offline-engine approval provenance (MG-834).
- **FR-002**: Each step MUST assert the same observable result its predecessor's acceptance names, and MUST print the
  step name on failure.
- **FR-003**: At the end of the journey the locked track MUST be equal in every value to the one after the step locks, and
  its text in the song's JSON MUST have the same bytes; the unlocked same-name track MUST have
  accepted the edit.
- **FR-004**: The journey MUST use scripted providers only, so that it makes no outbound connection and spends nothing (by construction;
  the network isn't watched);
  mocks MUST NOT count as real models.
- **FR-005**: The acceptance test `backlog.r8_448.ac01` MUST fail when MG-828's behaviour is reverted (planted: a
  cancel of the connect flow that changes the offer mode), and also when what any one of MG-829..834 put right is taken out: its call or its
  input is left out or changed. No result is changed after the fact.
- **FR-006**: Stored projects and fixtures used by the journey MUST NOT be modified (it works on fresh copies).
- **FR-007**: No new product behaviour, metric or registry row is added.
- **FR-008**: A step that cannot run (a missing executable) MUST make the journey fail, never pass by skipping.
- **FR-009**: All steps MUST share one fresh workspace, so earlier steps' state (the lock) is checked by later steps.

### Key Entities

- **Journey step**: name, predecessor id, expected observable result.
- **Plant**: name, step, the reason for which that step must fail.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The journey covers 7 of 7 named fixes (MG-828..834) in one run.
- **SC-002**: Each of 7 planted reversions fails the journey at its own step, for its expected reason, and at no earlier step.
- **SC-003**: Nothing goes out and 0 USD is spent. This holds by construction, not as a measurement (ruling 587): the check makes scripted
  providers only. No connection is counted: the network isn't watched, neither are the three programs the check starts.
- **SC-004**: In one run on one workspace the locked Piano is equal in value and in JSON bytes at the end and after the step locks (FR-003,
  FR-009), and the plan file that the check reads has the same bytes afterwards (FR-006).
- **SC-005**: With a missing program the journey ends with a failure, 1 of 1 (FR-008).
- FR-007 has no measure of its own: the change holds tests only, and a reader sees that in the list of changed files.

## Assumptions

- The Qt-free parts of every predecessor are reachable from one mg_core test program (the predecessors' own checks are
  Qt-free except unit.r6_mcp_validate_matches_cli, which drives the ws and ws_mcp executables).
- The six fixes are passed; this feature proves them together and does not reopen them.

## Notes

- Size: about 4-5 hours. Proposed splits: MG-2721a (steps MG-828..831: offer, MIDI, locks, validate parity) and MG-2721b
  (steps MG-832..834: cancel, spend, promotion), sharing one journey file; MG-2721-gui (studio-window split: the same
  journey's GUI steps through the existing gui.r6_* harness).
