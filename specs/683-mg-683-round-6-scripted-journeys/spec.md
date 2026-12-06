# Feature Specification: Round 6 scripted journeys

**Feature Branch**: `feat/mg-683-729-journeys-fingerprints` (group branch; spec directory `specs/683-mg-683-round-6-scripted-journeys`)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-683 (R6-059) Round 6 scripted journeys. Why: theme T1 (Experiment harness and evidence flow); enables the experiments of theme T1. Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. What must be true when done: Behaviour: instruments work together. Acceptance scenarios: All journeys pass offline with zero outbound connections. Failure that must be detectable: Any journey fails."

**Ledger scope**: End-to-end CLI and MCP journeys: brief to plan to song, adherence, screen, reproduce, export report, promote; offline. Acceptance: all journeys pass offline with zero outbound connections; `ctest --preset windows-msvc-release -R "^(cli\.r6_journeys)"` passes. Predecessors: MG-668 (adherence), MG-669 (screen), MG-654 (promote), MG-651 (stable goldens), MG-652 (process tooling).

## Clarifications

### Session 2026-12-06

- Q: Is the GUI part of the scripted journeys? → A: No; the GUI is covered by the existing UX tests.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.
- Q: Why does the promotion run on its own fresh workspace? → A: A promotion needs a draft proposed by an assistant (the offline compose), and main of the brief workspace already holds the applied plan, which the merge reports as a plan conflict; a second fresh workspace keeps both parts deterministic. Lead decision, reversible.
- Q: How is "zero outbound connections" shown? → A: Through the product's own reports on fresh workspaces (no provider selected, provider calls 0 wherever reported); the machine-level socket canary is the E15 egress test (MG-779). Lead decision, reversible.
- Q: How are the journeys written? → A: As one CMake script test (`cmake -P`), with the MCP requests sent to the stdio server as fixed request files, one server run per phase (later requests need ids from earlier answers). Owner C++/CMake-first rule; lead decision, reversible.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The command-line journey from brief to promoted song (Priority: P1)

An experiment runner (or an agent scripting the studio command line) takes a frozen Round 6 brief and its plan through every instrument in order, on one fresh song workspace: check the plan, apply it as the song, write the song as MIDI, measure adherence to the brief, screen originality against labelled references, reproduce the song from its stored plan, write the export report of the song, and promote an offline-composed draft into main. Every step's result is compared with a stored golden summary.

**Why this priority**: The experiments of theme T1 depend on these instruments working together; a break between two of them (a field renamed, a revision rule changed) must surface as a failing journey, not in the middle of an experiment.

**Independent Test**: Run the command-line journey alone on a fresh workspace; every step's summary equals the golden one and the journey reports OK.

**Acceptance Scenarios**:

1. **Given** the frozen brief main-01 (brief, targets sidecar and plan), **When** the journey runs plan check, plan apply, song export, adherence, screen and reproduce, **Then** each step exits with its expected code, the adherence outcome is `pass`, the screen outcome is `clear`, the reproduce outcome is `reproduced`, and each step summary equals the golden.
2. **Given** the song of story 1, **When** the export step writes the song's export report, **Then** the report exists and its summary (item count and item kinds) equals the golden.
3. **Given** a fresh workspace with an offline-composed draft, **When** the journey previews the promotion and then promotes the draft into main against the reviewed main head, **Then** the preview leaves main unchanged, the promotion changes main to the draft's music (the main head's content hash after the promotion equals the content hash the preview predicted), and the composition reports zero provider calls.

---

### User Story 2 - The same instruments through the MCP server (Priority: P1)

An agent drives the song workspace through the local MCP server (stdio): reads the workspace, lints and replays the plan, composes a draft offline, previews and applies the promotion of the draft into main (with the merge grant), and reads the workspace again.

**Why this priority**: Agents (Claude Code over MCP) run the experiments; the MCP path must reach the same results as the command line.

**Independent Test**: Run the MCP journey alone on a fresh workspace; every tool result summary equals the golden one.

**Acceptance Scenarios**:

1. **Given** a fresh workspace and the server started with the propose grant and the merge grant for main, **When** the journey lints and replays the plan main-01, **Then** lint reports 0 errors, the replay's MIDI hash equals the command line's reproduce MIDI hash and its plan hash is the plan file's sha256.
2. **Given** an offline-composed draft, **When** the journey previews and then applies its promotion into main, **Then** the preview does not change main, the applied promotion does, and every tool reports no error.

---

### User Story 3 - A broken journey is detected and named (Priority: P2)

The lead verifying evidence needs a failing journey to name the journey, the step and the difference, and the goldens to change only through one documented update path.

**Why this priority**: A journey that fails without naming the step costs a debugging session per failure.

**Independent Test**: A planted change of one golden value makes the check fail naming the journey, the step and the field.

**Acceptance Scenarios**:

1. **Given** a golden with one changed field, **When** the check compares, **Then** it fails naming journey, step and field (self-test, run on every invocation).
2. **Given** the documented update switch, **When** the journeys run with it, **Then** the goldens are rewritten and the run says so; without it the goldens are never written.

### Edge Cases

- A step exits with an unexpected code: the journey stops at that step and names it (later steps depend on it).
- Revision and branch identifiers that carry wall-clock time are never compared; summaries keep only deterministic fields (exit code, ok, error code, outcome, content and music hashes, counts).
- Every step that writes gets its own fixed clock value, so event identifiers do not collide.
- A provider key or setting on the machine: the journeys use fresh workspaces and commands that never select a provider; a step that reports provider calls must report 0.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command-line journey MUST run, on a fresh song workspace and the frozen brief main-01: plan lint, plan apply (against the reviewed head), song export to MIDI, adherence (plan, brief targets), originality screen (labelled reference fixture), reproduce (stored plan), export report of the song, offline compose, promotion preview and promotion apply into main.
- **FR-002**: The MCP journey MUST run, on a fresh workspace through the local stdio MCP server: song.info, mgl.lint, plan.replay, song.compose_draft, song.promote preview, song.promote apply into main (against the target token the preview reported), song.info.
- **FR-003**: Each step MUST be reduced to a summary of deterministic fields (exit code or error flag, ok, error code, outcome, content/music/plan/MIDI hashes, counts) and compared with a committed golden under tests/journeys/r6/goldens/; a difference fails naming journey, step and field.
- **FR-004**: The journeys MUST be offline with zero outbound connections: no step selects or configures a provider, every step that reports provider calls reports 0, and the journeys use only local executables on fresh workspaces under the test build folder.
- **FR-005**: Goldens MUST change only through one documented update switch; a run without it never writes them; every run self-tests the comparison with one planted changed value.
- **FR-006**: Cross-path agreement: the MCP plan replay MIDI hash MUST equal the command-line reproduce MIDI hash and its plan hash the plan file's sha256 for the same plan and seed; both paths' composed draft hashes MUST be equal for the same seed; both paths' promoted main content hashes MUST be equal.
- **FR-007**: One test, `cli.r6_journeys`, runs both journeys and the self-test, offline, as a CMake script (no Python, owner C++/CMake-first rule), and writes the journey transcript (one line per step: journey, step, command, exit, summary) to its work folder as evidence.
- **FR-008**: No product code change (tests and docs only); the Qt-free core is untouched.

### Key Entities

- **Journey**: an ordered list of steps on one fresh workspace (CLI or MCP).
- **Step summary**: the deterministic fields of one step's result.
- **Golden**: the committed summary list of one journey.
- **Journey transcript**: the evidence file of one run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both journeys pass: 17 command-line steps (10 on the brief workspace, 7 on the promotion workspace) and 9 MCP steps (workspace creation and 8 tool calls), each equal to its golden, plus 4 of 4 cross-path equalities (replay plan hash, replay MIDI hash, composed draft hash, promoted main hash).
- **SC-002**: The self-test rejects 1 of 1 planted golden change, naming the step and field.
- **SC-003**: Every step that reports provider calls reports 0; zero provider selections are made.
- **SC-004**: The test finishes within its 600 s bound on an ordinary loaded build machine.

## Assumptions

- R6-004 frozen briefs (tests/fixtures/r6/main) and the MG-669 labelled reference fixture (tests/fixtures/r6_screen) are the inputs; no new music is added.
- Zero outbound connections is shown by the product's own reports (provider calls 0, no provider selected) on fresh workspaces; a machine-level socket canary is the job of the E15 egress test (MG-779). Lead decision, reversible.
- The GUI is not part of scripted journeys; it is covered by the existing UX tests.
