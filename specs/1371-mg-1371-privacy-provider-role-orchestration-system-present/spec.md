# Feature Specification: Tell the model its remaining budget each turn (MG-1371, CAP-0085)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1371, AC-1 "tell model remaining budget turn": each turn states the remaining tokens or calls. Test `backlog.cap_0085.ac01_tell_model_remaining_budget_turn`. The fail mode is stating the starting budget on every turn. The full review kept it as a separate feature and noted "conflict 0081.2" (MG-1367 AC-2: requests carry no timing terms).

## What already exists on main (checked 2026-12-22)

- The tool loop (used by role tasks, the studio's role sessions and the full-song workflow) already counts provider calls. Its limit is 1 to 32 calls, 8 by default.
- MG-1954 adds an optional output budget for the whole loop and works out the output tokens left before each send. The model is never told either number: nothing in any request states calls or tokens left. A search of src/ found the phrases only in the studio's own screens and logs.

## Clarifications

### Session 2026-12-22

- Q: Does "calls left" count the MG-1101 final no-tools turn? → A: No. It counts within the conversation's call limit; the final turn is a separate allowance that the notice does not mention.
- Q: Which conversations carry the notice? → A: Only the tool conversation, the one multi-call conversation with a known call limit. The single-repair loops (structured reply, MGL plan) are out of scope; each is one extra call at most.
- Q: How does the notice reach the model on the compatible (local) route? → A: It is the results turn's own text. Both adapters already send a results turn's text after its tool results (the Claude route as a text block after the tool_result blocks, the compatible route as a user message after the tool messages), so no adapter changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The model sees how much is left (Priority: P1)

A person runs a role task that may make several calls. With the budget notice on, every follow-up request tells the model how many calls are left and, when an output budget is set, about how many output tokens are left. The model can then finish in time instead of being cut off at the limit.

**Independent Test**: a scripted tool conversation with a 4-call limit and a 3000-token output budget. The model answers with a tool call 3 times, reporting 500, 700 and 400 output tokens, then ends. The three follow-up requests carry "Budget: 3 of 4 calls left; about 2500 output tokens left." first, then "2 of 4 ... about 1800", then "1 of 4 ... about 1400". Each number is lower than the one before.

**Acceptance Scenarios**:

1. **Given** the notice on and a call limit only, **When** each follow-up request is built, **Then** it states the calls left, counting down by 1 each turn.
2. **Given** an output budget as well, **When** each follow-up request is built, **Then** it also states the output tokens left as the budget minus the reported output so far.
3. **Given** a reply that did not report its usage, **When** the next request is built, **Then** the token part says "output tokens left unknown" instead of a number, and the calls part stays.
4. **Given** the planted fault (the starting budget stated every turn), **When** the test runs, **Then** it fails, because the numbers do not count down.

---

### User Story 2 - Nothing changes when the notice is off (Priority: P1)

The notice is off by default. With it off, every request, request hash, journal and stored run is byte-identical to today.

**Independent Test**: the same conversation with the notice off. The request bodies are identical to those of a run without this feature, and no "Budget:" text appears.

**Acceptance Scenarios**:

1. **Given** the notice off, **When** the conversation runs, **Then** 0 requests contain the notice and the bytes are unchanged.
2. **Given** a journal saved before this feature, **When** the run is resumed, **Then** it replays with no notice and no hash mismatch.

### Edge Cases

- The first request has no notice: the model has not used anything yet and the person's request stays as written.
- The MG-1101 final turn (whole conversation, no tools, "nothing added") gets no new notice. The last follow-up request already said "1 of N calls left".
- The notice is added to the newest user turn, after the tool results. It never goes into the system prompt or the stable song context, so the MG-1368 cache marks and the cached prefix are untouched.
- The notice gives counts only: no times, dates, durations or money. It uses the single word "left", never "remaining", "elapsed" or "allowance", so it also passes MG-1367's timing-term check.
- A replayed run with the notice on rebuilds the same notice from the saved replies' usage, so the request hashes match.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the budget notice on, every follow-up request of a tool conversation MUST state the provider calls left, counting the request that carries the notice, counted within the conversation's call limit (the final no-tools turn is not counted). A request that answers a pause (`pause_turn`) adds no user turn, so it states nothing new; the paused call counts in the next notice.
- **FR-002**: When an output budget is set, the notice MUST also state the output tokens left, computed from the reported usage so far. When usage was not reported, it says the number is unknown.
- **FR-003**: The numbers MUST count down from turn to turn; a fixed starting figure is a failure.
- **FR-004**: The notice MUST be added only to the newest user turn, after the tool results. It is never added to the first request, the final no-tools turn, the system prompt or the declared song-context turn.
- **FR-005**: The notice MUST contain only call and token counts and the word "left". It contains no time, date, duration or money term.
- **FR-006**: The notice MUST be off by default: it is a function that the caller gives, which turns the counts into the text; the product gives none until the owner has agreed the sentence. With it off, requests, hashes, journals and stored runs are byte-identical; a journal saved before this feature replays unchanged.
- **FR-007**: Tests use scripted providers only, with no network and no spend.

### Key Entities

- **Budget notice**: one line of text: "Budget: <c> of <N> calls left", optionally followed by "; about <t> output tokens left" (or "; output tokens left unknown"), and ending with ".".

## Success Criteria *(mandatory)*

- **SC-001**: In a 4-call scripted conversation, the 3 follow-up requests state 3, 2 and 1 calls left, and 2500, 1800 and 1400 tokens left, exactly.
- **SC-002**: With the notice off, 0 of the requests differ from a run without the feature.
- **SC-003**: The planted fixed-figure fault is caught, 1 of 1.

## Assumptions

- About 1.5 hours; no split. Turning the notice on from the studio's settings would be a GUI split (src/gui) and is not part of this feature. Here it is an option that callers can set, off for every existing caller.
- Conflict 0081.2 with MG-1367 AC-2: the rule chosen there (this notice is off by default and, when on, is the only exempt match, declared as its own category) holds. FR-005 avoids every listed timing term anyway.
- No metric rows are added.
