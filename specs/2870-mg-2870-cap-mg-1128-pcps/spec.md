# Feature Specification: song flow dry-run prerequisites and a refused plan re-opened at its error (MG-2870)

**Feature Branch**: `feat/g-album-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2870 (wrong-target ask CX006-0005 grouped under MG-1128): "Validate real launch prerequisites in dry run without
sending. Re-open an unsuccessful plan at the located MGL error with the exact attempted revision and one-repair limit visible. Retain
successful role work separately." Oracle: the behaviour holds; a planted run where it does not is rejected by the test.

Terms:

- **Song flow**: `studio song create` (brief, plan, review, generate, approve) on a draft branch; `studio song status` shows it.
- **Launch prerequisites**: what must hold before a plan request may be sent: a readable brief, a resolved provider, recorded consent for
  its class and a budget that admits the request.
- **Refused plan**: the model's plan that failed its checks after the one repair turn the planner allows.
- **Located error**: the first check failure that names a place in the plan text (`line:col`), with its code and message.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Does an offline dry run list the prerequisites? → A: No. Offline sends nothing and needs no consent or budget, so the dry run is
  unchanged and gives no list; the list appears only when a provider request would be sent or was refused.
- Q: Which text is the "exact attempted revision"? → A: The plan text the checks refused last (the repair answer), named by the plan
  attempt id and its sha256 and line count; the text itself stays in the planner's record, never in the result.
- Q: Is the refused plan stored when `--fallback offline` continues the flow? → A: Yes, the same `refused_plan` is stored and shown, and
  the announced fallback stays as it is.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A dry run shows every launch prerequisite (Priority: P1)

Before sending a plan request a musician runs the flow with `--dry-run` and sees, for each prerequisite, whether it holds; nothing is sent
and nothing is stored.

**Independent Test**: dry runs with consent and budget in place, without consent, and without budget, through the mock provider.

**Acceptance Scenarios**:

1. **Given** consent and a budget, **When** the dry run reaches the plan request, **Then** the result's outcome is `would_send`, it lists
   `brief`, `provider`, `consent` and `budget` each `ok`, and the provider calls are 0.
2. **Given** no consent, **When** the dry run runs, **Then** it exits with the consent refusal (exit 8) and its error result lists
   `consent` as `refused` and `budget` as `not_checked`; nothing is sent.
3. **Given** consent but no budget, **Then** it exits with the budget refusal (exit 9) and lists `budget` as `refused`.
4. **Given** any dry run, **Then** the project has no new branch and main is unchanged.

---

### User Story 2 - A refused plan is re-opened at its error (Priority: P1)

The model's plan fails its checks twice (the answer and its one repair). The result names the error's place in the plan text, the exact
plan that was tried and that the one allowed repair was used. `studio song status` shows the same refusal later.

**Independent Test**: a mock that answers an invalid plan twice.

**Acceptance Scenarios**:

1. **Given** the refused plan, **Then** the error result has `refused_plan` with the attempt id, the sha256 and line count of the refused
   text, the located error (code, `line:col`, message), `repair_turns_used` 1 and `repair_limit` 1.
2. **Given** the refused plan, **When** `studio song status` runs, **Then** it shows the same `refused_plan`.
3. **Given** a planted result without the located error or the repair limit, **Then** the test's check rejects it.

---

### User Story 3 - Work already done is kept apart (Priority: P2)

When the plan is refused, what the flow already did stays on the draft branch and the result lists it separately from the failed step.

**Acceptance Scenarios**:

1. **Given** the refused plan, **Then** the error result has `retained` with the draft branch, the steps kept (`brief`) and the draft head
   revision, and the draft branch still exists with that head.

### Edge Cases

- A refusal whose reasons name no place: the located error is the first reason, with `where` empty.
- A dry run on a flow that already has a plan: no request would be sent; the prerequisites are not listed (unchanged behaviour).
- Offline provider: nothing to send; the dry run gives no prerequisite list (unchanged behaviour).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A dry run that reaches the plan request MUST list the prerequisites `brief`, `provider`, `consent`, `budget` in that order,
  each with a status `ok`, `refused` or `not_checked`, and a detail line; it MUST send nothing and store nothing.
- **FR-002**: A consent or budget refusal (dry run or not) MUST carry the same list in its error result, with the refused one marked and
  the later ones `not_checked`; exit codes stay 8 and 9.
- **FR-003**: A plan refused after its repair turn MUST report `refused_plan`: `attempt`, `text_sha256`, `lines`, `located` {`code`,
  `where`, `message`}, `reasons` (count), `repair_turns_used`, `repair_limit`.
- **FR-004**: The refused plan MUST be stored in the flow record of the draft branch (also when `--fallback offline` continues), and
  `studio song status` MUST show it.
- **FR-005**: The refusal result MUST list `retained`: the draft branch, the steps already kept and the draft head revision.
- **FR-006**: No automatic resend and no silent fallback: the refusal still stops the flow unless `--fallback offline` is given, as before.
- **FR-007**: Mock and replay providers only; earlier result fields and exit codes stay as they are.

## Success Criteria *(mandatory)*

- **SC-001**: In every dry run 0 requests are sent and 0 branches are made; the four prerequisites appear with the right status in 3 of 3
  cases (all ok, no consent, no budget).
- **SC-002**: The refused plan's located error, attempt and repair limit appear in the create result and in the status result.
- **SC-003**: The planted results (located error removed, repair limit removed) are both rejected.
- **SC-004**: The existing song flow tests pass unchanged.

## Assumptions

- "Real launch prerequisites" are checked through the same consent and budget path a real provider uses; this machine uses mock and
  replay providers only, which follow that path.
- "Role work" of the song flow before the plan is the brief step on the draft branch; the role-proposal stage stays a studio page feature
  (MG-696 decision), so there is no other role work to keep at this point.
