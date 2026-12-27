# Feature Specification: A model refusal stops the song plan without repair (MG-1370, CAP-0084)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1370, AC-1 "stop song api refusal stop reason": the song stops without repair, and only on a refusal stop reason. Test `backlog.cap_0084.ac01_stop_song_api_refusal_stop_reason`. The fail mode is a repair loop that runs on a refusal. The full review merged it into CAP-0066 and kept it.

## What already exists on main (checked 2026-12-22)

Most song paths already stop on a refusal without repair:

- **Structured reply loop** (MG-177): a refusal stop ends with `structured.refusal` and no repair turn. Test `test_structured`, case "refusal".
- **MGL song plan** (MG-624/1128): a refusal is never repaired; 1 call is made and the plan ends with `provider.refusal`. Tests `core.llm_song_plan` (US2 block) and `core.plan_continuation`.
- **Role tasks**: a refusal ends with the `refusal` fallback code. Test `core.role_fallback_outcomes`.
- **Tool loop**: a refusal ends with `tool.refusal`.
- **Factory**: a refusal is held with "reword the brief". Test `core.factory_run`.
- **Claude adapters**: both the plain and the streamed path turn a refusal into a failed reply (`claude.refusal`).

**The gap is the JSON song-plan request (MG-061) used by the studio's "Plan with local LLM and compose" and by the provider-backed planner.** Its three adapters copy only "ok", the text and the error, so they drop the stop reason. The compatible server reports a refusal as an answered reply with stop reason `content_filter`, and the Claude command-line stream reports it as `refusal`. The plan request then sees text that is not a plan and sends a repair ("Your previous reply was rejected ... Reply with valid JSON only"). That is the planted fail mode, and it happens on main today. Separately, the structured planner on the Claude studio route stops without repair, but its wrapper then quietly makes an offline plan after the refusal. FR-004 covers that.

## Clarifications

### Session 2026-12-22

- Q: After a refusal, does the shared planner still make a song with the offline planner, as it does after other provider failures? → A: No. For a refusal the planner returns `plan.refused` and makes no offline plan. The studio shows "The model declined this brief; nothing more was sent. Reword the brief, or choose Offline to generate without the model." For every other provider failure the existing announced offline fallback is unchanged. This needs an owner ruling to confirm, because it changes the shared fallback for one case.
- Q: How are the existing paths guarded under this feature? → A: Each one gets an extra CTest name, `backlog.cap_0084.ac01_<path>`, that runs its existing refusal case unchanged. The new check runs under the ledger test name.
- Q: Is the studio message change a GUI split? → A: No. The studio already shows the planner's error text in its job error path, so the message comes from the planner and no src/gui file changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refusal ends the plan request at once (Priority: P1)

A person asks the local model for a song plan. The model declines. The program sends nothing more, does not ask the model to "try again with valid JSON", and tells the person the model declined and that they can reword the brief.

**Independent Test**: a scripted provider answers once with a refusal stop (answered, stop reason refusal, some text), then with a valid plan. The plan request ends after 1 call with `plan.refused`. The retry report shows 1 attempt and records "refused by the model (not repaired)". The second scripted answer is never used.

**Acceptance Scenarios**:

1. **Given** a refusal stop from the compatible adapter path, **When** the plan is requested with up to 3 attempts, **Then** 1 call is made and the result is `plan.refused`.
2. **Given** a refusal that arrives as a failed reply (Claude `claude.refusal`), **When** the plan is requested, **Then** 1 call is made (already true, MG-2570) and the result is also `plan.refused`, not the generic provider-error code.
3. **Given** a reply that is answered with an ordinary stop but is not a valid plan, **When** the plan is requested, **Then** the existing bounded repair still runs. Refusal is the only stop that skips repair here.
4. **Given** the planted fault (the stop reason dropped again), **When** the test runs, **Then** it fails, because 2 calls are made.

---

### User Story 2 - The song paths that already stop keep stopping (Priority: P2)

The paths listed under "What already exists" are guarded by name under this feature's test, so a later change cannot reintroduce a repair on a refusal without failing it.

**Independent Test**: the alias test runs the existing refusal cases of the MGL plan, the structured loop, the role tasks and the factory.

**Acceptance Scenarios**:

1. **Given** each existing path, **When** its refusal case runs, **Then** it passes unchanged.

### Edge Cases

- A refusal stop with no text at all is treated the same way.
- A refusal from the command-line backend (stop reason `refusal` on an answered reply) is treated the same way.
- The offline planner (no provider) is untouched.
- A stored song made before this change replays unchanged: the change touches only the live request and no stored field.
- `content_filter` counts as a refusal (the existing mapping on main).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The JSON song-plan request MUST know when an answer ended with a refusal stop reason, through all three of its adapters (the plain provider adapter, the studio provider chain and the compatible adapter).
- **FR-002**: On a refusal, the plan request MUST end after that call with `plan.refused`, with no repair turn and no further call, whatever attempt limit was given.
- **FR-003**: The repair turn MUST still run for an answered reply that is not a valid plan and did not end with a refusal (existing behaviour, MG-061/2570).
- **FR-004**: After a refusal, the studio MUST NOT make the song with the offline planner on its own, on either planner route: the JSON plan request (local route) or the structured planner (Claude route, which today falls back offline after a refusal). It reports that the model declined and suggests rewording the brief; the person may then choose offline generation themselves (no silent fallback). The planner returns `plan.refused` with that message and makes no offline plan. The planner's existing announced offline fallback for other provider failures is unchanged.
- **FR-005**: Stored songs, plans and reports replay unchanged; no stored field is added.
- **FR-006**: Tests use scripted providers only, with no network and no spend.

### Key Entities

- **Plan answer**: answered or not, text, model, error, and now whether it was a refusal.

## Success Criteria *(mandatory)*

- **SC-001**: 1 call per refused plan request, in 3 of 3 refusal shapes (compatible `content_filter`, command-line `refusal`, Claude failed reply).
- **SC-002**: The bounded repair still runs for a malformed non-refusal reply, 1 of 1.
- **SC-003**: The planted fault is caught, 1 of 1, and the 4 existing refusal checks still pass.

## Assumptions

- About 1.5 hours. No split: the message comes from the planner and no src/gui file changes (see Clarifications).
- "Only on a refusal stop reason" means a refusal is the one stop reason that ends the plan without repair; other stops keep their existing handling.
- No metric rows are added.
