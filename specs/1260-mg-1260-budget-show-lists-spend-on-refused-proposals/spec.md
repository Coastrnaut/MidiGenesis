# Feature Specification: Budget show lists spend on refused proposals

**Feature Branch**: `feat/mg-1258-1280-plan`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1260. studio budget show lists billed tokens/cost of proposals refused as stale or locked, per session. Nearest MG-833 (pass). AC-1: A mock-billed proposal refused as ws.service.stale appears as a refused-proposal cost line [pass: mock provider with usage / fail: cost merged into the session total only]. Offline, mock provider only."

**Background**: A role run (`studio role run`) asks a model for a change and stages it as a proposal; only `studio
proposals accept` commits it, and accept refuses a proposal whose reviewed base is no longer the head of main
(`ws.service.stale`) or that changes locked material (`ws.merge.locked`). The tokens the model spent on a refused
proposal are paid but bought nothing, and the review of the paper (daw-01) asks how often that happens when a person
edits while an agent works. Today a role run is not charged to any budget session, and `studio budget show` shows one
total per session, so that spend cannot be seen. This feature charges a role run to a named budget session when asked,
records accept refusals, and lists the refused proposals' spend as its own lines.

## Clarifications

### Session 2026-12-12

Resolved by the lead agent under the autonomous-run rule (documented reversible defaults; no question was asked).

- Q: How does a refused proposal's spend become known when role runs are not charged today? → A: `role run --session
  LABEL` (opt-in) charges each provider call to that budget session and the proposal records its attempts (FR-001,
  FR-002).
- Q: Is the refused spend moved out of the session total? → A: No; it stays in `usage` and is shown beside it as lines
  and a subtotal (FR-004, SC-002).
- Q: Does recording a refusal change the proposal? → A: No; it stays staged and can still be accepted with a fresh base,
  and a later accept removes it from the refused list (FR-003, FR-005).
- Q: Does a role run under `--session` need recorded consent like `provider send`? → A: No new consent gate: role runs
  are mock or replay only (never a real model) as before; the budget is the only new gate (FR-001).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what refused proposals cost (Priority: P1)

An experiment runner opens a budget session, runs a role task with a mock provider that reports usage, charged to that
session, then edits main and tries to accept the proposal with the old base. The accept is refused as stale. `studio
budget show` lists, under that session, a refused-proposal line: the proposal, the refusal code, its billed requests,
input and output tokens and known cost; and a subtotal of all refused proposals beside the session total.

**Why this priority**: AC-1.

**Independent Test**: `core.studio_budget_refused_proposals` runs the commands in-process on an in-memory song with a
scripted mock that reports usage.

**Acceptance Scenarios**:

1. **Given** a budget session `studio`, a role run charged to it whose mock answers report 800 input and 100 output
   tokens per call, and the staged proposal refused by `proposals accept` as `ws.service.stale`, **When** `studio budget
   show --session studio` runs, **Then** the session lists one refused-proposal line naming the proposal, code
   `ws.service.stale`, the run's requests and its input and output tokens, and `refused_proposals_total` equals that
   line; the session `usage` total still includes the same spend.
2. **Given** a proposal refused as `ws.merge.locked`, **When** budget show runs, **Then** its line carries code
   `ws.merge.locked`.
3. **Given** a refused proposal that was later accepted with a fresh base, **When** budget show runs, **Then** it is no
   longer listed as refused (its spend bought the accepted change).
4. **Given** a rejected proposal (the person's `proposals reject`), **When** budget show runs, **Then** it is not listed:
   only stale and locked refusals count.

---

### User Story 2 - Charge a role run to a budget session (Priority: P1)

A runner adds `--session LABEL` to `studio role run`. Every provider call of the run is reserved and settled in that
budget session, and the staged proposal records the session and the attempts that produced it.

**Why this priority**: without the charge there is nothing to list.

**Independent Test**: the same test reads the session's attempts and the proposal record after the run.

**Acceptance Scenarios**:

1. **Given** a session `studio`, **When** `role run --session studio` makes 2 provider calls, **Then** 2 attempts are
   settled in `studio` with the reported tokens and the proposal record lists those 2 attempts and the session.
2. **Given** no budget session with that label, **When** `role run --session nosuch` runs, **Then** it is refused before
   anything is sent (`studio.budget.no_session`, exit 9) and nothing is staged.
3. **Given** `role run` without `--session`, **When** it runs, **Then** it behaves as before (no charge, cost 0).

### Edge Cases

- A proposal refused several times (stale, then stale again): listed once, with its latest refusal code and count.
- A refused proposal whose run was not charged to any session: not listed in any session (no billed spend is known).
- Unknown cost (a usage without price): the line reports tokens and counts the attempt in `unknown_cost_attempts`.
- One role run that stages several proposals: each proposal's line shows the run's attempts; the subtotal counts each
  attempt once (an attempt shared by two refused proposals is not billed twice).
- A charged role run that hits the session's limit mid-run: the refused call is not sent, the loop stops and reports
  the budget refusal as today's provider failures are reported; nothing is resent and nothing is staged by that run
  after the refusal.
- `proposals accept --dry-run` that would be refused: no refusal is recorded.
- A refusal record never changes the song or the proposal's state (it stays staged and can be accepted later).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio role run` MUST accept `--session LABEL`; with it, every provider call of the run MUST be reserved
  before dispatch and settled with the reported usage in that budget session; a missing session refuses before sending
  (exit 9, `studio.budget.no_session`).
- **FR-002**: A proposal staged by a charged run MUST record its budget session and the attempt ids of the run.
- **FR-003**: `studio proposals accept` refused with `ws.service.stale` or `ws.merge.locked` MUST append a refusal
  record for the proposal (code, time) without changing the song or the proposal's state; a dry run records nothing.
- **FR-004**: `studio budget show` MUST list per session `refused_proposals` (one line per proposal whose latest
  decision is a stale or locked refusal: `proposal`, `role`, `refusal`, `refusals`, `requests`, `input_tokens`, `output_tokens`,
  `cost_usd`, `unknown_cost_attempts`) and `refused_proposals_total` (`proposals`, `requests`, `input_tokens`,
  `output_tokens`, `cost_usd`, `unknown_cost_attempts`, each attempt counted once), beside the unchanged session `usage`.
- **FR-005**: Proposals later accepted, rejected, or never refused MUST NOT be listed.
- **FR-006**: Records hold ids, labels, codes and counts only: no prompts, answers or credentials.
- **FR-007**: Offline only in tests: the scripted mock provider; 0 USD, zero outbound connections.

### Key Entities

- **Proposal refusal record**: proposal id, code (`ws.service.stale` | `ws.merge.locked`), time.
- **Refused-proposal cost line**: per proposal, the summed charge of its run's attempts in the session.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a stale refusal, budget show lists exactly 1 refused-proposal line whose tokens equal the run's billed
  tokens.
- **SC-002**: The session total is unchanged by the listing (the refused spend is shown beside it, not moved out of it).
- **SC-003**: Accepted and rejected proposals add 0 lines.

## Assumptions

- The mock provider's cost is 0 USD (as for every studio mock call); tokens are the billed quantity in tests.
- The charge of a role run is opt-in (`--session`) so existing runs and their records are unchanged.
- Reversible lead default: the refusal is recorded by the accept command (the only command that refuses a proposal as
  stale or locked in the studio CLI).
