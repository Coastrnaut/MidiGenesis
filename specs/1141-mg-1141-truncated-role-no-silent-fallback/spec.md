# Feature Specification: Truncated role answers, no silent offline fallback

**Feature Branch**: `feat/mg-1128-1141-safety` (spec folder `specs/1141-mg-1141-truncated-role-no-silent-fallback`)
**Created**: 2026-12-12
**Status**: Draft (Round 8, group G18, Wave 4; after research's T6 verdict; never on the frozen build)
**Input**: MG-1141 (ledger scope and acceptance). Today a role whose model answer stops at the output limit is refused
and the role falls back to its offline part silently, so the AI song still ends with exit code 0 and the run record
cannot tell a fully model-written song from one with offline parts. Source: research acceptance b81 section 2
(research/paper `docs/lab/research-review-audit/agents-1210b/b81-mg1141-1142-acceptance.md`), rulings section 70,
crosswalk T02. Not MG-1128 (plan stage only). Placed before the full-song study ids (MG-1133, MG-1134).

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Which callers get the fallback announcement? → A: The coordinator writes the `fallback` session-log event for
  every caller; the JSON warning and the record fields are in the AI song run record (`real_validation aisong`);
  other subcommands adopt them in later ids.
- Q: When is an offline role outcome a fallback? → A: When it consulted a provider (calls above 0) or carries a
  fallback reason; an offline outcome with neither is "not consulted": not a fallback and not model-written.
- Q: How is Q11 run? → A: As a standalone independent oracle program taking a run record and a wire log, printing
  `q11: pass` or `q11: fail <reason>`, exit 0 pass, 1 fail, 2 usage.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every role fallback is counted and named in the run record (Priority: P1)

A researcher reading an AI song run sees, for every role outcome, whether the model's answer was used, whether any
answer was cut off at the output limit, and, when the role fell back to its offline part, one reason code and the
reason text; per-role counts and a song-level flag say whether every part was written by a real model.

**Why this priority**: the USD 400 study must not count songs with offline parts as model-written; without these
fields the fallback is invisible.

**Independent Test**: mock run with one role's answer cut at the output limit (partial text): that role's outcome has
`truncated` true, `fallback` true, code `truncated`, the per-role counts are 1, `all_roles_answered` and
`all_roles_model_written` are false, and the run still ends with exit code 0.

**Acceptance Scenarios**:

1. **Given** a role whose answer stops at the output limit with partial text, **When** the song runs, **Then** its
   outcome records truncated, fallback, reason code `truncated` and the raw stop reason; `roles_truncated` and
   `roles_fallback` are 1; `all_roles_model_written` is false; the exit code is unchanged.
2. **Given** a role whose answer stops at the output limit with no text, **When** the song runs, **Then** the outcome
   is the same as scenario 1 and the wire log totals count one truncated result.
3. **Given** a tool-loop role whose turn stops at the output limit, **When** the song runs, **Then** the outcome has
   `tool_loop` true and code `truncated`, and the existing tool-loop failure list still names the role.
4. **Given** a role answer cut by the context window, **When** the song runs, **Then** the outcome is a fallback with
   code `context_exhausted` and `truncated` false, and the wire totals count it as context-exhausted, not truncated.
5. **Given** every role answers normally, **When** the song runs, **Then** every count is 0 and
   `all_roles_answered` is true; under a mock provider `all_roles_model_written` is still false (mocks never count as
   real models).

---

### User Story 2 - The fallback is announced, never silent (Priority: P1)

When a role falls back, the run says so where a person reads it: one announcement per fallback in the session log
(naming the role, stage, reason code, reason text and raw stop reason) and one warning line in the command's JSON
output, worded like the planner's existing pattern: `offline fallback (announced): role <role>: <reason>`.

**Why this priority**: the offline rules forbid a silent fallback.

**Independent Test**: the scenario 1 run has exactly one `fallback` log event and exactly one such warning, and
`fallback_announced` is true.

**Acceptance Scenarios**:

1. **Given** one role falls back, **When** the run ends, **Then** there is exactly one `fallback` log event and one
   warning for it, and `fallback_announced` is true.
2. **Given** one step yields two role outcomes and only the second falls back, **When** the run ends, **Then** two
   outcomes are recorded and exactly one `fallback` event names the second (the second outcome is no longer hidden).
3. **Given** a truncated role answer, **When** it is handled, **Then** the provider receives exactly one request for
   it (no automatic resend at any limit).

---

### User Story 3 - The study qualification refuses a song with a fallback part (Priority: P1)

The USD 400 study's qualification check (Q11 "All parts model-written"), computed by an independent study oracle and
not by the product, passes a cell only when the run record and its wire log agree that every role answer was a
model answer, and fails closed otherwise.

**Why this priority**: the qualification is the place where a fallback part stops counting as evidence.

**Independent Test**: planted cells: a clean real-model-labelled cell passes; cells with a truncated role, a budget
skip, a flag/wire disagreement or a missing `role` field fail.

**Acceptance Scenarios**:

1. **Given** a cell whose record says all roles model-written and whose wire log shows every role's last result ok
   with a normal stop, **When** Q11 is computed, **Then** it passes.
2. **Given** a cell with any fallback, a missing field, an unreadable wire log, a wire result without a role, or a
   disagreement between record and wire log, **When** Q11 is computed, **Then** it fails and names the reason.

### Edge Cases

- A role skipped by the call or token budget falls back with code `budget`; a cancelled role with `cancelled`; a
  refused or non-JSON answer with `refusal` or `invalid_answer`; any other provider failure with `provider_failure`.
- A truncated answer recovered by a later accepted answer of the same role (`truncated_responses` above 0,
  `fallback` false) does not fail Q11; it is reported as a process field.
- A role that never consults a provider (calls 0 and no fallback reason) is "not consulted": not a fallback and not
  model-written.
- Wire-log totals count distinct result ids, so an appended wire log of a resumed run counts one truncated send once.
- Older run records without the new fields still parse; Q11 fails closed on them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each role outcome (one per role per stage that ran, in run order) MUST record: role, stage, source
  (`model`, `mock` or `offline`), provider calls, whether it was a tool loop, whether any answer was truncated, the
  number of truncated answers, the raw stop reason of the last answer, whether it fell back, one reason code from
  {`""`, `truncated`, `context_exhausted`, `refusal`, `invalid_answer`, `provider_failure`, `budget`, `cancelled`,
  `policy`} and the existing reason text.
- **FR-002**: A truncated answer is one whose normalized stop reason is the output limit (`max_tokens` for Claude,
  `length` for OpenAI-compatible local servers), with or without text; a context-window stop is not truncation.
- **FR-003**: The AI song run record MUST add, under `generation`: `role_outcomes`, `truncated_by_role`,
  `fallback_by_role`, `roles_truncated`, `roles_fallback`, `all_roles_answered`, `all_roles_model_written`,
  `fallback_announced`; at top level `warnings`; under `wire_log_totals`: `results_truncated`,
  `results_context_exhausted`, `results_truncated_by_role`. The final song block MUST carry
  `all_roles_model_written` too. Every field is additive.
- **FR-004**: Every fallback (an offline outcome that consulted a provider or carries a fallback reason) MUST be
  announced once in the session log, for every caller of the coordinator (event `fallback`, with role, stage, reason
  code, reason text and raw stop reason) and once as a warning `offline fallback (announced): role <role>: <reason>`;
  every outcome of a step with several outcomes is considered, not only the first.
- **FR-005**: A truncated role answer MUST NOT be retried or resent automatically; exit codes MUST stay unchanged.
- **FR-006**: `all_roles_model_written` MUST be true only when no outcome fell back and every outcome's source is
  `model` (mocks never count).
- **FR-007**: A run with no fallback MUST produce a record whose existing fields are unchanged; only the new fields
  are added.
- **FR-008**: An independent study oracle MUST compute Q11 from a cell's final run record and final wire log: pass
  only when the record's `all_roles_model_written` is true, `roles_fallback` is 0, every role's last wire result is
  ok with a stop reason outside {`max_tokens`, `length`, `model_context_window_exceeded`, `refusal`}, and the two
  agree; it MUST fail closed on any missing field, unreadable log or wire result without a role. The oracle shares no
  code with the product; it is a standalone program taking the record and the wire log, printing `q11: pass` or
  `q11: fail <reason>`, exit 0 on pass, 1 on fail, 2 on a usage error.
- **FR-009**: Tests MUST be named per acceptance item: `core.role_fallback_outcomes` (outcome fields and codes, the
  second-provenance event, no resend), `test_real_validation_role_outcomes` (run record, warnings, wire totals,
  clean-run byte identity), `oracle.q11_planted` (Q11 on planted cells).
- **FR-010**: No provider is contacted by any test; mocks and fakes only; no network use is added.
- **FR-011**: The records and announcements carry only role names, codes, counts, stop reasons and the existing
  fallback reason texts (already bounded and secret-redacted); no prompt, answer or score text is added.

### Key Entities

- **Role outcome**: the final provenance of one role step in one session.
- **Fallback**: a role outcome whose contribution did not come from an accepted provider answer.
- **Announcement**: the `fallback` session-log event plus the JSON warning line.
- **Q11 verdict**: pass or fail with a reason, per study cell.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every planted truncation case (partial text, no text, tool loop, local `length`), 100% of affected
  roles have `truncated` true and code `truncated`, and `all_roles_model_written` is false.
- **SC-002**: Every fallback produces exactly 1 log event and exactly 1 warning; 0 silent fallbacks.
- **SC-003**: A truncated role gets exactly 1 provider request (0 resends).
- **SC-004**: A clean run's record equals the earlier record on every earlier field (0 changed values apart from
  run-time values such as times and ids).
- **SC-005**: Q11 passes 1 of 1 clean planted cell and fails 100% of the planted fallback, disagreement and
  missing-field cells.

## Assumptions

- The "song record" is the coordinator's session log (the `fallback` events) and the run record's `final` block.
- Deferred to later ids, recorded in the plan: the GUI per-role notice (b81 2.2 item 2c, T15), the `fallback_effect`
  field (b81 2.2 item 4; Q11 fails every fallback regardless), the `replayed` field and resume cases T8/T9, and the
  `studio song` / MCP session views. Q11 does not depend on any of them.
- The wire `role` label and the granted `max_tokens` on wire lines come from MG-1128 in the same branch.
- No paid send; live runs are not part of this feature.
