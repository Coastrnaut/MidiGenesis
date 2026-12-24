# Feature Specification: The factory plan shows the argv hash of every planned Claude Code call, and a send with another argv is refused

**Feature Branch**: `spec/t1-parts` (part F, MG-4574)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4574 (Music, T4; decision 446, dialogue B): "The plan output shows the argv hash of every planned CLI call, so the bytes approved are the bytes
sent." Ledger AC-1: each planned call shows its argv hash and a send with another hash is refused.

**The gap in this version** (read in the code at e38055a034, not reproduced):

- `factory plan` prints per cell only the request hash (`src/cli/factory_batch_cli.cpp:613-614`) and the exact text of cell 1; the plan pins `brief_sha256` and
  `request_sha256` per cell (`src/ai/factory/factory_run.cpp:394`). The command line of the call (model, effort, system text, isolation flags) is not in the plan.
- The command line is built at send time (`buildCliArgs`, `src/ai/provider/claude_cli_args.cpp:120`, called from `src/qt/claude_cli.cpp:147`); its hash is recorded
  only after the send, in the cell record (`argv_sha256`, `src/qt/claude_cli_provider.cpp:17-23`, :168), and never compared with anything.
- The last check before the program starts compares the text only (`makeFactoryTransmitCheck`, `src/qt/factory_cli_route.cpp:132-139`). A changed model alias,
  effort or flag set between consent and send is not refused. The run label's `flags` field reads `flags_sha256`, which the route never fills
  (`factory_run.cpp:1779`; `CliRoute::identity`, factory_cli_route.cpp:122-127).

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Does the plan print every cell's full command line, or only cell 1's? → A: Cell 1's in full and every cell's hash. The lines differ only by the system text when a pool has several profiles; a hash per cell keeps the output short, and the full line of each is in `run.json`.
- Q: Is the mismatch refusal a pause or a stop? → A: A pause with "approve again" (`factory.argv_mismatch`), like `consent.stale`: the person reads the new plan and approves it; nothing is resent by itself.
- Q: Are the program's own path and prefix arguments hashed? → A: No. The program file is pinned already (`program_sha256`, MG-4116); the hash covers the arguments after the program, the same bytes as the recorded `argv_sha256`.
- Q: Is the MCP config path part of the hash? → A: Factory calls pass no tools and no MCP config; if a later arm passes one, its path is part of the arguments and so of the hash.
- Q: What happens to a run folder planned before this feature? → A: Refused for a Claude Code arm with `factory.plan_without_argv` and "plan again"; nothing is rewritten in the old folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person approves the command line too (Priority: P1)

**Why this priority**: the consent is to "the exact recorded plan" (owner decision 201); without the command line, a send can differ in model, effort or flags.

**Independent Test**: `factory plan` on a two-cell pool with the fake program's arm: each cell line shows `argv_sha256`; the plan hash changes when the arm's effort changes.

**Acceptance Scenarios**:

1. **Given** a planned run, **When** `factory plan` prints, **Then** each cell line shows `request_sha256` and `argv_sha256`, and the exact command line of cell 1
   is printed (without the request text, which is printed already).
2. **Given** a change of the arm's model, effort or the isolation flags, **Then** the argv hashes and the plan hash change, so the old consent is stale.

### User Story 2 - A send with another command line is refused (Priority: P1)

**Independent Test**: plan and consent; then the program's help no longer lists `--effort` (or the alias resolves to other flags): the send is refused before the
program starts, with `factory.argv_mismatch`, nothing sent.

**Acceptance Scenarios**:

1. **Given** the command line built at send time differs from the planned one, **Then** nothing is started, the cell is refused with `factory.argv_mismatch`, the run
   pauses and the message names both hashes and "read the plan and approve it again".
2. **Given** they are equal, **Then** the send goes as today, and the cell record's `argv_sha256` equals the planned one.

### User paths (B13.6)

```
PATH      command: midigenesis_ws factory plan --arm ARM.json --pool POOL.json --run DIR (fake Claude Code program arm)
INPUT     2 cells, arm with effort high
SEES      "cell 1 request_sha256 <h> argv_sha256 <a>  <title>" per cell; cell 1's command line between lines; "nothing was sent"
STORED    run.json cells[].argv_sha256; plan hash covers them
KILL      not paid: nothing sent; no kill case
NOT       a second plan with effort medium: other argv_sha256 and another plan hash
TEST      cli.factory_plan_argv (new), gate tier, runs the midigenesis_ws binary
```
```
PATH      command: midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage (after factory consent)
INPUT     the fake program's help changed after consent so the effort flag is not passed
SEES      exit 3; line "cell 1: the command line differs from the approved plan (planned <a>, now <b>); read the plan and approve it again; nothing was sent"
STORED    cells/001/attempt-1/record.json state refused, code factory.argv_mismatch; the fake program's start count 0
KILL      kill after the refusal and run again: the same refusal, 0 starts
NOT       unchanged help: 1 start, record argv_sha256 equals the plan's
TEST      cli.factory_argv_mismatch (new), gate tier, runs the midigenesis_ws binary
```

### Edge Cases

- The program's prefix arguments (a launcher such as `node cli.js`) are not part of the hash, as the recorded `argv_sha256` today.
- A plan made before this feature (no argv hashes): `factory run` refuses it with "plan again" (`factory.plan_without_argv`), nothing sent.
- The mock route has no command line: its cells show `argv_sha256 -` and no comparison is made.
- The system text is in the command line; its bytes are already printed for cell 1 (MG-3719) and are covered by the hash.
- `factory rerun --cell N`: the same comparison.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `factory plan` MUST compute for every cell of a Claude Code arm the command line the send will use (the same builder as the send, without the program's
  prefix arguments) and pin its SHA-256 per cell in `run.json`; the plan hash MUST cover it.
- **FR-002**: The plan output MUST show `argv_sha256` on each cell line and print cell 1's command line in full.
- **FR-003**: Right before the program starts, the route MUST compare the hash of the command line built then with the planned one and refuse a difference with
  `factory.argv_mismatch` (nothing started, run paused, both hashes named, nothing resent by itself); a new consent to the new plan is the only way on.
- **FR-004**: A plan without argv hashes MUST be refused for a Claude Code arm with `factory.plan_without_argv` before any program starts.
- **FR-005**: The run label's `flags` field MUST name the planned argv hash of cell 1 instead of an empty value.
- **FR-006**: The text sent to the AI MUST NOT change; mock runs MUST be as today.
- **FR-007**: The factory guide MUST say that the plan shows the command-line hash of every call and that a send with another command line is refused.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `cli.factory_plan_argv` (new), gate, binary | the plan of today (no argv hash) |
| FR-003 | `cli.factory_argv_mismatch` (new), gate, binary with the fake program, help changed after consent | the text-only check of today (program started) |
| FR-003 | `core.factory_run` (extended): the planted route's argv differs; 0 sends | comparison left off |
| FR-004 | `cli.factory_argv_mismatch`: an old run.json | the old plan is sent |
| FR-005 | `cli.factory_plan_argv`: the label's flags field | empty field |
| FR-006 | existing `cli.factory_cli_route`, `core.factory_run` mock cases unchanged | request bytes changed |
| FR-007 | `docs.factory_plan_argv_text` (new), CI docs | page unchanged |

### Key Entities

- **Planned argv hash**: SHA-256 over the command-line arguments joined with NUL bytes, as the recorded `argv_sha256` (claude_cli_provider.cpp:17-23).

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 planned cells show an argv hash, and a changed effort gives another plan hash.
- **SC-002**: With a changed command line, 0 programs start.
- **SC-003**: With an unchanged one, the record's argv hash equals the planned hash in 1 of 1 runs.

## Assumptions

- The plan is made without starting any program (FR-012 of MG-3656), so the plan assumes the flags the arm names are supported; the send-time check (FR-003)
  catches a program that differs.
- Same place, other ids: MG-4573, MG-4562, MG-4462 (part F), MG-3719 (exact text), MG-3909 (aliases), MG-3915 (effort), MG-4116 (program check), decision 201.
- Promise texts for converge (A8): the guide sentence of FR-007, named with `docs.factory_plan_argv_text`.
