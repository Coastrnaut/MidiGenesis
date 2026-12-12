# Feature Specification: Plan stage output limit, bounded continuation and single stop code

**Feature Branch**: `specs/r8-next2` (spec folder `specs/1128-mg-1128-plan-output-limit-continuation`)
**Created**: 2026-12-11
**Status**: Draft (Round 8, group G18, Wave 4; start after the experiments end, never on the frozen build)
**Input**: MG-1128 (round8-plan.md, 13.R2 G3). Research b6 (research/paper 7c01540bd): 32 of 136 M-batch stops were
single plan calls that ended at exactly 8192 output tokens with no repair. Research rulings section 35
(research/paper 336942f6a) asks for aisong observability. Dependency: none. Not MG-1141 (role-loop truncation).

## Clarifications

### Session 2026-12-11

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: What plan limit applies when none is given? → A: 16000 output tokens for Claude; the local model keeps its role
  limit (the earlier plan default, 32768 for the local runner) so no local plan is lowered; both capped at the model's
  known output limit (64000 Claude, 32768 local); the value used is written in the run record. (Implementation-time
  lead-agent default, reversible: the first answer gave 8192 for local, which would have cut the local plan limit
  from 32768.)
- Q: How does the continuation carry what the model already wrote? → A: As the conversation so far: the first reply
  is sent back as the model's own turn followed by one short user turn asking it to continue from the exact point it
  stopped, without repeating; no new brief or plan text is added.
- Q: Does the single-code rule change role-loop calls too? → A: No: it covers plan calls and the aisong run record;
  role calls keep their codes (MG-1141 owns role truncation), but the run record still lists one code per stop.
- Q: How is the new result.json content versioned? → A: The aisong record has no schema field today; it gains
  `"schema": "mg.real.aisong/1"`; new fields are added and no existing field is renamed or removed, so older readers
  keep working.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The plan call has its own output limit (Priority: P1)

A person running an AI song (the studio's AI song flow, or the `real_validation aisong` runner used for paid
experiments) sets the plan call's output limit apart from the role limits, so a long plan is not cut off by a limit
sized for short role turns, and a large role limit does not inflate every plan reservation.

**Why this priority**: the cut-off plans are the largest measured loss (32 of 136 stops); everything else builds on a
separate plan limit.

**Independent Test**: mock A1: a run with a plan limit of 16000 and a role limit of 4096 sends the plan request with
16000 and every role request with 4096; the dry run prices the plan with 16000.

**Acceptance Scenarios**:

1. **Given** a plan limit P and a role limit R, **When** the song runs, **Then** every plan request (first, repair or
   continuation) carries P and every role request carries R.
2. **Given** no plan limit is given, **When** the song runs, **Then** the plan uses the default (16000 for Claude,
   the role limit for the local model, capped at the model's known output limit), and the value is written in the
   run's record.
3. **Given** a plan limit above the model's known output limit, **When** the run starts, **Then** it is refused
   before any send with the existing capability refusal.

---

### User Story 2 - One bounded continuation when the plan stops at the limit (Priority: P1)

When the plan reply stops because it reached the output limit, the planner sends exactly one continuation turn that
asks the model to finish the plan from where it stopped, joins the two parts and checks the joined plan as usual.

**Why this priority**: without it, every cut-off plan is a lost, paid request.

**Independent Test**: mocks A2 and A3: a scripted first reply that stops at max_tokens, then a continuation that
completes the plan, yields a proposed plan with two sends; a shortfall in the reserve refuses before the continuation
is sent.

**Acceptance Scenarios**:

1. **Given** a plan reply that stops at the output limit with plan text, **When** the reply is handled, **Then** one
   continuation request is recorded and sent, and its worst-case cost (input tokens with margin plus the plan limit at
   the output price) is reserved before the send.
2. **Given** the reserve cannot cover the continuation's worst case, **When** the continuation would be sent,
   **Then** nothing is sent, the plan ends with one failure code for the reserve refusal, and the cut-off reply stays
   recorded.
3. **Given** the continuation also stops at the limit, **When** it is handled, **Then** no second continuation is
   sent; the plan ends with the single max-token failure code.
4. **Given** the continuation's outcome is uncertain (a timeout or connection loss after sending), **When** the run
   continues or is resumed, **Then** the continuation is never resent automatically; the plan ends as uncertain and
   the person decides.
5. **Given** the joined plan fails the plan check, **When** a repair turn is still available, **Then** the existing
   single repair turn applies; the continuation does not count as a repair and a repair never triggers a continuation.

---

### User Story 3 - One failure code per stop reason, and an observable run record (Priority: P2)

A researcher reading an aisong run sees exactly one failure code for each stop, and the run record shows the turns
and outcome of every role loop, the role behind each send, the token-budget refusals and the granted output limit of
every call.

**Why this priority**: research needs these facts to explain the M-batch losses; today the same max-token stop is
logged as both `provider.max_tokens` and `response.truncated`.

**Independent Test**: mock A4: scripted stops (max tokens with text, max tokens with no text, refusal, pause, context
window, budget refusal) each yield one code; the run's result.json carries the observability fields listed in FR-008.

**Acceptance Scenarios**:

1. **Given** any one stop, **When** it is recorded, **Then** exactly one failure code appears for it in the plan
   outcome, the run record and the log.
2. **Given** a finished or failed aisong run, **When** result.json is read, **Then** it has, for every role loop, the
   turns used and the outcome (success included), the role on each `wire.results[]` entry, a `budget.tokens` refusal
   counter, the granted max_tokens of every call and the `--plan-max-tokens` value used.

### Edge Cases

- A max-token stop with no text at all (reasoning used the whole limit): it maps to the one max-token code; the
  continuation is sent only when there is plan text to continue (nothing to continue otherwise).
- Pause-turn and context-window stops: no continuation; each keeps its own single code.
- The continuation reply repeats text already received: joining removes nothing; the plan check decides.
- A resumed run whose checkpoint ends after a recorded but unsent continuation: the continuation is sent once on
  resume only if it is recorded as not sent; a sent-but-unanswered one is uncertain (US2 scenario 4).
- Mock and replay runs record the same fields with mock marked; mocks never count as real models.
- Live runs L1-L2 only under an owner-approved cap; without one they are not run and are recorded as not run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan stage MUST take its output limit from a plan-only setting (`--plan-max-tokens` in the runner,
  the derived plan limit in the studio), never from the role limit, and every plan request (first, repair,
  continuation) MUST carry it.
- **FR-002**: The dry run and the budget reservation MUST price plan requests with the plan limit and role requests
  with the role limit, and the plan's request count MUST include the one continuation.
- **FR-003**: When a plan reply stops at the output limit with plan text, the planner MUST send at most one
  continuation turn per plan request chain (first request plus continuation; a repair request gets no continuation).
- **FR-004**: The continuation request MUST be recorded (digest saved) before it is handed out for sending, and its
  worst-case cost MUST be reserved before the send; a reserve shortfall MUST refuse before any send.
- **FR-005**: An uncertain continuation (sent, no answer) MUST NOT be resent automatically, on the run or on resume.
- **FR-006**: The joined plan (first reply text followed by the continuation text) MUST go through the same plan check
  as any plan; provenance MUST count the continuation separately from repair turns.
- **FR-003a**: The continuation request MUST send the conversation so far (the cut-off reply as the model's turn)
  plus one short user turn asking to continue from the exact stop without repeating; it adds no other content.
- **FR-007**: For plan calls, each stop reason MUST map to exactly one failure code: `provider.max_tokens` (with or without text; the
  `response.truncated` code is no longer produced for plan calls), `provider.refusal`, `provider.pause_turn`,
  `provider.context_window_exceeded`, `budget.tokens` for a reserve refusal; the code MUST appear once in the outcome,
  the run record and the log.
- **FR-008**: The aisong result.json MUST record: per role loop the turns used and the outcome (success included);
  the role on each `wire.results[]` entry (`plan` for plan calls); a `budget.tokens` refusal counter; the granted
  max_tokens of every call; the `--plan-max-tokens` value; and the continuation count. The record gains
  `"schema": "mg.real.aisong/1"`; existing fields are kept unchanged.
- **FR-009**: The feature MUST NOT change role-loop truncation handling (MG-1141), provider selection, consent or
  key handling, and MUST NOT add any network use (the continuation goes to the same consented provider and model
  as the cut-off request, never to another one): mocks A1-A4 run offline; live L1-L2 run only under an owner-approved
  cap and are recorded as not run otherwise.
- **FR-010**: The tests for each acceptance item MUST be named: A1 plan limit apart from role limits; A2 one
  continuation with reserve before send; A3 reserve shortfall refuses before send and uncertain continuation not
  resent; A4 one code per stop and the result.json fields; L1 a live plan with a raised plan limit; L2 a live
  continuation.

### Key Entities

- **Plan limit**: the output-token limit of plan requests; given, or the documented default; recorded per run.
- **Continuation turn**: the one follow-up request after a max-token plan stop; recorded, reserved, sent at most once.
- **Stop code**: the single failure code of a stop.
- **Run record (result.json)**: the aisong record with the observability fields of FR-008.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In mock A1, 100% of plan requests carry the plan limit and 100% of role requests the role limit.
- **SC-002**: In mock A2, a plan that stops at the limit once ends as a proposed plan after exactly 2 sends.
- **SC-003**: In mock A3, a reserve shortfall gives 0 sends of the continuation, and an uncertain continuation gives
  0 resends across a resume.
- **SC-004**: In mock A4, every scripted stop gives exactly 1 failure code, and all FR-008 fields are present.
- **SC-005**: A rerun of the b6 stop pattern under an approved cap (L1) ends with 0 plans lost to the 8192 limit
  when the plan limit is raised; without a cap the item is recorded not run.

## Assumptions

- The product planner (MG-593/625) and the runner share the plan stage; the continuation lives in the planner so the
  studio and the runner behave alike. The runner is `tests/tools/real_validation`.
- The continuation prompt asks the model to continue the plan text from the exact point it stopped, with no repeat.
- The observability part stays in this id (lead default); the lead may split it (US3) into its own id at implement
  if the estimate passes about 3 h (cycle-time rule 7); the stories are independent.
- Start after the experiments end; never on the frozen build or its bin-root; no paid send in this feature's tests.
- The continuation is a planner setting, on in the runner (API backend) and off by default elsewhere: the studio and
  GUI flows keep their send loops unchanged and still get the single stop code; turning it on there is a later id.
  The CLI backend (single-turn plan processes) does not continue a cut plan.
