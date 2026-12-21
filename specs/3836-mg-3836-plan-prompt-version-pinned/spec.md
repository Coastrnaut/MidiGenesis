# Feature Specification: Plan prompt version named in the experiment arms and the factory (MG-3836)

**Feature Branch**: `feat/g-guard-default`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3836: "The plan-rule experiment arms and the factory and batch path name plan prompt version 2 explicitly instead
of taking the shared default, so a later new default cannot change their requests. No request text changes. Includes a written check,
from the plans only and with nothing sent, of which X3 and X4 cells use this path and whether their pinned build can be reached by a
default on main." Predecessor: MG-3829 (corrected prompt versions 5 to 7; version 2 stays the default).

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: The ledger says version 2, but the first requests of the arms carry the older version 1 text. Which wins? → A: The bytes. "No request
  text changes" and AC-1 decide: the first requests name version 1, the repair turn names version 2.
- Q: What does a factory batch take from the plan prompt? → A: Nothing: a cell is the brief's create request or its pinned prompt sheet.
  So no factory code changes; the test holds that independence.
- Q: Do the studio route and the window name a version too? → A: No. A new default is meant for them; `--plan-prompt` names one for a run.
- Q: How is the default set to another version in a test? → A: Through a switch that only tests use; no command, setting or tool sets it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new default leaves the experiment arms alone (Priority: P1)

The owner may one day choose another plan prompt version for the studio. A researcher who compares planner arms must then still get the
requests that were compared before.

**Why this priority**: a changed request in one arm silently breaks the comparison.

**Independent Test**: set the shared default to another version, build every arm's requests and compare bytes and hashes.

**Acceptance Scenarios**:

1. **Given** the shared default is set to any other prompt version, **When** the first request of the repair arm and of the upfront arm
   is built, **Then** both have the bytes and hashes they had before this change.
2. **Given** the same, **When** the repair turn and the run plan of the arms are built, **Then** their bytes and hashes are unchanged.
3. **Given** an arm that takes the shared default again (planted), **When** the test runs, **Then** it fails and names the arm.

### User Story 2 - A new default leaves a factory batch alone (Priority: P1)

An operator plans a batch, the owner approves the plan once, and the batch is sent later, perhaps by a later program version.

**Why this priority**: a send whose bytes differ from the approved cell is refused, so a moved default would stop an approved batch.

**Independent Test**: plan the same batch under two shared defaults and compare the requests and the plan's hash.

**Acceptance Scenarios**:

1. **Given** the shared default is set to another version, **When** a batch is planned, **Then** every cell's request text and the plan
   hash are those from before the change.

### User Story 3 - The record says which X3 and X4 cells are concerned (Priority: P2)

Before a new default is chosen, the owner wants to know whether it could touch the X3 and X4 runs.

**Why this priority**: it decides whether a new default needs a new run; it changes no program.

**Independent Test**: read `research.md`; every statement names the plan file or source line it was read from.

**Acceptance Scenarios**:

1. **Given** the X3 and X4 plan folders, **When** they are read, **Then** `research.md` lists each arm with its cells, says whether it
   uses the plan prompt, and says whether a default on main can reach the pinned build. Nothing was sent.

### Edge Cases

- The first request of the arms was always the older version 1 text, not version 2: it keeps version 1, now by name (see Clarifications).
- A shared default that is not a known version is treated as version 2, as before.
- The studio's own route (`studio song create`, the window) keeps following the shared default: a new default is meant for it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each request of the plan-rule arms (both first requests, the repair turn, the baseline in the run plan) MUST name its
  plan prompt version and MUST NOT read the shared default.
- **FR-002**: The bytes and hashes of these requests MUST be the ones from before the change, for every value of the shared default.
- **FR-003**: The request text of every cell of a factory batch, and the plan's hash, MUST NOT depend on the shared default.
- **FR-004**: The shared default itself MUST stay version 2, and the studio route MUST keep following it.
- **FR-005**: `core.plan_prompt_version_pinned` MUST prove FR-001 to FR-004 with the default set to every other known version, and MUST
  fail when one arm takes the shared default again.
- **FR-006**: `research.md` MUST list the X3 and X4 cells that use the plan prompt and say, with the source read, whether a default on
  main can reach their pinned build. Only plans are read; nothing is sent and no sealed material is opened.

### Key Entities

- **Shared default**: the plan prompt version a request gets when its caller names none.
- **Plan-rule arm**: one of the two arms (`repair`, `upfront`) of the planner comparison of MG-1273.
- **Factory cell**: one brief of a batch with its request text, system text and hashes, fixed when the plan is made.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With each of the 6 other prompt versions as shared default, 4 of 4 arm requests and all cells of the test batch are byte-identical.
- **SC-002**: The planted arm makes the test fail.
- **SC-003**: 100% of the X3 and X4 plan rows (36 and 40) are accounted for in `research.md`, with 0 sends.

## Assumptions

- "Before this change" is the state of `integ/w1-batch-h`; its hashes are kept in the test as literals. The MGL reference and the
  rule list inside a request are living texts with their own hashes (MG-651); the literals are taken with these two replaced by their names.
- The shared default can be set in a test only through a switch that is named for tests; no command, setting or tool sets it.
- Offline: no provider, network or spending is involved.
