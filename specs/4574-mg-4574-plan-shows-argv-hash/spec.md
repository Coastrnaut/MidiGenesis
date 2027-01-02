# Feature Specification: The factory plan shows the argv hash of every planned Claude Code call, and a send with another argv is refused

**Feature Branch**: `spec/t1-parts` (part F, MG-4574)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4574 (Music, T4; decision 446, dialogue B): "The plan output shows the argv hash of every planned CLI call, so the bytes approved are the bytes
sent." Ledger AC-1: each planned call shows its argv hash and a send with another hash is refused.

**Narrowed 2027-01-01** (ruling 572, 2026-12-30): US1 scenario 2, US2's user path, FR-001 and FR-003 say what the program does
today. The way on after a changed command line and the two kinds of plan hash are MG-5375's.

**The gap in this version** (read in the code at e38055a034, not reproduced; code places in plan.md, "Code places"):

- `factory plan` prints per cell only the request hash and the exact text of cell 1; the plan pins the brief hash and the request hash per cell. The command line
  of the call (model, effort, system text, isolation flags) is not in the plan.
- The command line is made only when the song is sent; its hash is recorded after the send, in the cell record (`argv_sha256`), and never compared with anything.
- The last check before Claude Code starts compares the text only. A changed effort or flag set between consent and send is not refused. The run label's `flags`
  field stays empty.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Does the plan print every cell's full command line, or only cell 1's? → A: Cell 1's in full and every cell's hash. The lines differ only by the system text when a pool has several profiles; a hash per cell keeps the output short, and the full line of each is in `run.json`.
- Q: Is the mismatch refusal a pause or a stop? → A: A pause with "approve again" (`factory.argv_mismatch`, exit 4), like `consent.stale` (exit 4, docs/cli/README.md:1018): nothing is resent by itself. (Changed by MG-5375: approving the same plan again doesn't help; the unsent songs are planned in a new run folder.)
- Q: Are the program's own path and prefix arguments hashed? → A: No. The program file is pinned already (`program_sha256`, MG-4116); the hash covers the arguments after the program, the same bytes as the recorded `argv_sha256`.
- Q: Is the MCP config path part of the hash? → A: Factory calls pass no tools and no MCP config; if a later arm passes one, its path is part of the arguments and so of the hash.
- Q: What happens to a run folder planned before this feature? → A: Refused for a Claude Code arm with `factory.plan_without_argv` and "plan again"; nothing is rewritten in the old folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person approves the command line too (Priority: P1)

**Why this priority**: the consent is to "the exact recorded plan" (owner decision 201); without the command line, a send can differ in model, effort or flags.

**Independent Test**: `factory plan` on a two-cell pool with the fake program's arm: each cell line shows `argv_sha256`; the plan hash changes when the arm's effort changes
(the effort is part of the arm, so this holds for both kinds of pool in scenario 2).

**Acceptance Scenarios**:

1. **Given** a planned run, **When** `factory plan` prints, **Then** each cell line shows `request_sha256` and `argv_sha256`, and the exact command line of cell 1
   is printed (without the request text, which is printed already).
2. **Given** a change of the arm's model, effort or the isolation flags, **Then** the argv hashes change. For a pool that names `"plan_version": 2` the
   plan hash covers them, so it changes too and the old consent is stale. For a pool without `plan_version` the plan hash leaves the command
   lines out, so that earlier approvals stay valid; there the check before each send (US2) refuses a changed command line.

### User Story 2 - A send with another command line is refused (Priority: P1)

**Independent Test**: plan and consent; then a test-only change makes the fake program's route add one argument to the command line (no earlier check
looks at it): the send is refused before the program starts, with `factory.argv_mismatch`, nothing sent. A help text without `--effort` is not used as the
planted input: it is refused earlier (`factory.cli_effort_unavailable`, docs/cli/README.md:741-743), and a flag missing after a program update stops the song
with `cli.flags_missing` (README.md:747-752). (A model alias is passed to Claude Code unchanged, so its resolution never changes the command line; that boundary is
MG-3909's and out of scope here.)

**Acceptance Scenarios**:

1. **Given** the command line built at send time differs from the planned one, **Then** nothing is started, the cell is refused with `factory.argv_mismatch`, the run
   pauses and the message is the line of the user path below, word for word.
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
INPUT     after consent, the test sets the test-only argument change of the fake program's route (one extra argument, used only with --fake-claude);
          help, effort and flags unchanged, so no earlier check refuses it
SEES      exit 4 (paused, as consent.stale); line "cell 1: the command line differs from the approved plan (planned <a>, now <b>)", that nothing was sent now, that approving this plan again doesn't
          help, and the way on of MG-5375 with the list of the songs that were surely never sent
STORED    cells/001/attempt-1/record.json state refused, code factory.argv_mismatch; the fake program's start count 0
KILL      kill after the refusal and run again: the same refusal, 0 starts
NOT       no argument change: 1 start, record argv_sha256 equals the plan's
TEST      cli.factory_argv_mismatch (new), gate tier, runs the midigenesis_ws binary
```

### Edge Cases

- The program's prefix arguments (a launcher such as `node cli.js`) are not part of the hash, as the recorded `argv_sha256` today.
- A plan made before this feature (no argv hashes): `factory run` refuses it with "plan again" (`factory.plan_without_argv`), nothing sent.
- The mock route has no command line: its cells show `argv_sha256 -` and no comparison is made.
- The system text is in the command line; its bytes are already printed for cell 1 (MG-3719) and are covered by the hash.
- `factory rerun --cell N`: the same comparison.
- A model alias: passed unchanged as the model argument, so it is in the hash as written; what it resolves to inside Claude Code is MG-3909's check, not this one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `factory plan` MUST work out, for every cell of a Claude Code arm, the exact command line the send will use (made the same way as at the send, without
  the program's prefix arguments) and pin its SHA-256 per cell in `run.json`. The plan hash MUST cover it for a pool that names
  `"plan_version": 2`; for a pool without `plan_version` it MUST leave it out, so that earlier approvals stay valid, and the check of FR-003
  guards the send.
- **FR-002**: The plan output MUST show `argv_sha256` on each cell line and print cell 1's command line in full.
- **FR-003**: Right before Claude Code starts, the factory MUST compare the hash of the command line made then with the planned one and refuse a difference with
  `factory.argv_mismatch` (nothing started, run paused with exit 4 as `consent.stale`, both hashes named, nothing resent by itself). A new consent
  to the same plan is no way on; the way on is to plan the unsent songs in a new run folder and to approve that plan (MG-5375).
- **FR-004**: A plan without argv hashes MUST be refused for a Claude Code arm with `factory.plan_without_argv` (exit 4, as `factory.plan_changed`) before any
  program starts.
- **FR-005**: The run label's `flags` field MUST name the planned argv hash of cell 1 instead of an empty value.
- **FR-006**: The text sent to the AI MUST NOT change; mock runs MUST be as today.
- **FR-007**: The public command page docs/cli/README.md, section "Song factory (MG-3656)" (`factory plan` and `factory consent`, from :721), MUST say that the plan
  shows the command-line hash of every call and that a send with another command line is refused with `factory.argv_mismatch` (exit 4).

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `cli.factory_plan_argv` (new), gate, binary | the plan of today (no argv hash) |
| FR-003 | `cli.factory_argv_mismatch` (new), gate, binary with the fake program, one argument added after consent by the test-only route change | the text-only check of today (program started) |
| FR-003 | `core.factory_run` (extended): the planted route's argv differs; 0 sends | comparison left off |
| FR-004 | `cli.factory_argv_mismatch`: an old run.json | the old plan is sent |
| FR-005 | `cli.factory_plan_argv`: the label's flags field | empty field |
| FR-006 | existing `cli.factory_cli_route`, `core.factory_run` mock cases unchanged | request bytes changed |
| FR-007 | `docs.factory_plan_argv_text` (new), CI docs: reads docs/cli/README.md | page unchanged |
| SC-001 | `cli.factory_plan_argv`: 2 of 2 hashes; effort changed gives another plan hash | as FR-001 |
| SC-002 | `cli.factory_argv_mismatch`: 0 starts of the fake program | as FR-003 |
| SC-003 | `cli.factory_argv_mismatch` NOT case: record hash equals the planned one | the recorded hash made another way |

### Key Entities

- **Planned argv hash**: SHA-256 over the command-line arguments joined with NUL bytes, the same bytes as the recorded `argv_sha256` of each cell record.

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 planned cells show an argv hash, and a changed effort gives another plan hash (test `cli.factory_plan_argv`).
- **SC-002**: With a changed command line, 0 programs start (test `cli.factory_argv_mismatch`).
- **SC-003**: With an unchanged one, the record's argv hash equals the planned hash in 1 of 1 runs (test `cli.factory_argv_mismatch`).

## Assumptions

- The plan is made without starting any program (FR-012 of MG-3656), so the plan assumes the flags the arm names are supported; the send-time check (FR-003)
  catches a program that differs.
- Same place, other ids: MG-4573, MG-4562, MG-4462 (part F), MG-3719 (exact text), MG-3909 (aliases), MG-3915 (effort), MG-4116 (program check), decision 201.
- Promise texts for converge (A8): the sentence of FR-007 in docs/cli/README.md, named with `docs.factory_plan_argv_text`.
