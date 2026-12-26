# Feature Specification: The studio finishes a plan that was cut at the length limit once

**Feature Branch**: `feat/mg-4325-studio-continues-a-cut-plan-once`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4325: "When the model's plan is cut at the length limit, the studio stops; the paid part is lost and the person starts again." Specified again on 2026-12-23 through the Spec Kit skills (the first pass was written without them); the code lines were read again in this version and still hold.

**The fault in this version**: Read in the code, not reproduced.

- The planner can continue a cut plan once since MG-1128, but only when it is switched on (`include/midigenesis/orchestration/llm_song_plan.h:445-446`: "default off: the studio
  and the GUI flow keep their behaviour"). Nothing under `src/` switches it on.
- So in Compose with AI a plan cut at the length limit ends as a failed request (`src/orchestration/llm_song_plan.cpp:923-928`, code `provider.max_tokens`), and the page
  says "AI planning is not available: the plan request failed (incomplete, provider.max_tokens)" (`src/gui/ai_song_flow.cpp:308-310`). The paid part is not used; the person
  can only ask again from the start, which pays for the whole plan once more.
- If the continuation were switched on as it is, the page would say "The plan was not valid; asking once more with the reasons" for it (`ai_song_flow.cpp:251-253`), because
  the planner hands a continuation back with the same status as a repair.
- The second route, Generate > Compose with a local model (`src/gui/mainwindow.cpp:2291`, `ai::planWithFallback` → `requestPlan`, `src/ai/ai.cpp:315-345`), cannot tell a cut
  answer from a wrong one: it sends the request again with "Your previous reply was rejected", which is cut again at the same limit.

## Clarifications

### Session 2026-12-23

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Is the first request refused when the limits have room for only one? → A: No. It is sent as today; the person is told before that a cut answer cannot be continued. Refusing would take away a plan that usually fits.
- Q: Is the person asked before the continuation is sent? → A: No. The consent and limits of the first request cover it, both worst cases are reserved before the first send, and the page says it continues once. A question would leave a paid half-answer waiting. (Flagged to the lead as a spending reading.)
- Q: Is the cut part kept when the attempt ends after a second cut? → A: Only as today (its hash in the record; raw text only where transcripts are on). Keeping more would be new stored text.
- Q: Does the Compose route get a continuation of its own? → A: No. It stops and says so; its provider interface has no turns. A continuation there would need its own id.
- Q: Is the repair after a continued plan counted in the reservation before the first send? → A: No. The repair keeps its handling of today (MG-1128 allows it); only the two requests of this feature are reserved together.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cut plan is finished once (Priority: P1)

**Why this priority**: the person pays for an answer and gets nothing; asking again pays for it again.

**Independent Test**: scripted test provider: first answer cut at the limit with text, second answer the rest: two sends, one whole plan in review, the page said "continuing once" in between.

**Acceptance Scenarios**:

1. **Given** a plan request, **When** the answer is cut at the length limit with text, **Then** the studio sends one continuation, the page says that it continues once, and the
   joined plan is checked and shown as any plan.
2. **Given** the continuation is cut too, **Then** nothing more is sent; the page says that the plan was cut twice, names the length limit and how to raise it, and offers to
   continue offline.
3. **Given** the joined plan is not valid, **Then** it is treated like any invalid plan (one repair as today).

### User Story 2 - The second request is paid for only if there is room (Priority: P1)

**Independent Test**: limits with room for one plan request only: the first is sent, the page said before it that a cut answer cannot be continued, and a cut answer ends
without a second send.

**Acceptance Scenarios**:

1. **Given** limits with room for both requests, **Then** both worst cases are reserved before the first request is sent.
2. **Given** limits with room for one, **Then** the page says before the send that a cut answer cannot be continued under these limits; a cut answer then ends without a second
   send and says so.
3. **Given** the continuation's fate is unknown (sent, no answer), **Then** it is never sent again; the page says so as for any uncertain request.

### User Story 3 - Compose with a local model tells a cut answer (Priority: P2)

**Independent Test**: Generate > Compose with a scripted local provider whose answer is cut: no second send with "rejected", and the note names the cut.

**Acceptance Scenarios**:

1. **Given** a cut answer on this route, **Then** it is not sent again, the note says that the answer was cut at the length limit and how to raise it, and the announced
   built-in planner is used as today. The text "The plan was not valid" or "rejected" is not used for it.

### Edge Cases

- A cut answer without any text: no continuation (MG-1128); it ends as today with the cut named.
- A cut answer of a repair request: no continuation (MG-1128); ends as today.
- The person cancels during the continuation: as a cancelled request today; nothing more is sent.
- Consent was withdrawn or the network mode changed between the two sends: the continuation is refused before sending, as any request, and the page says so.
- The song is closed during the continuation: as any request in flight today.
- Reopened in the middle: the recorded continuation keeps its unknown outcome; nothing is sent by itself.
- The test provider and a mock are named as such, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Compose with AI MUST continue a plan answer cut at the length limit with text exactly once, through the continuation of MG-1128.
- **FR-002**: Before the first plan request the worst cases of both requests MUST be reserved together; if only one fits, the first MAY be sent, and the page MUST say before
  the send that a cut answer cannot be continued.
- **FR-003**: While the continuation runs, the page MUST say that the plan was cut and is continued once; it MUST NOT say that the plan was not valid.
- **FR-004**: A second cut MUST end the attempt with no further send; the page MUST name the cut, the length limit and how to raise it, and MUST offer the offline planner.
- **FR-005**: A continuation whose fate is unknown MUST never be sent again.
- **FR-006**: Generate > Compose MUST NOT send a cut answer's request again; its note MUST name the cut and the length limit.
- **FR-007**: The continuation MUST use the same connection and consent as the first request, with no switch and no fallback without an announcement. The text of the
  continuation is MG-1128's; no other text sent to an AI changes.
- **FR-008**: The raw text of the answers MUST be stored only as today.
- **FR-009**: The guide MUST say that a cut plan answer is continued once in Compose with AI, what is checked before the first send, and that Generate > Compose stops at a
  cut answer.

### Tests and planted faults

| Req | Test (scripted test provider, offline) | Planted fault |
|-----|------|------|
| FR-001 | `gui.ai_plan_cut_continued_once`: cut then rest; 2 sends, plan in review | continuation left off (today) |
| FR-002 | room for one: 1 send, the warning before it; room for two: both reserved before send 1 | reservation of one request only |
| FR-003 | page text during the continuation | "The plan was not valid" shown |
| FR-004 | cut twice: 2 sends, cut and limit named, offline offered | a third send |
| FR-005 | continuation sent, no answer, reopen: 0 further sends | automatic resend |
| FR-006 | `gui.compose_cut_not_resent`: Compose route, 1 send, the note names the cut | the "rejected" resend (today) |
| FR-007 | the continuation's request bytes equal MG-1128's; connection and consent unchanged | a switched provider |
| FR-008 | stored files after a run: raw text only where transcripts are on | raw text kept elsewhere |
| FR-009 | the guide page holds the three sentences | page unchanged |

### Key Entities

- **Plan attempt**: first request, at most one continuation, at most one repair, as MG-1128 records them.

## Success Criteria *(mandatory)*

- **SC-001**: A cut-once plan ends in review after exactly 2 sends, in 1 of 1 runs with the test provider.
- **SC-002**: A cut-twice plan ends after exactly 2 sends with the cut named.
- **SC-003**: With room for one request, 0 continuations are sent and the person was told before the first send.
- **SC-004**: On the Compose route a cut answer gives 1 send, not 2.

## Assumptions

- MG-1128 (passed) is not edited; its continuation and reservation are used as they are.
- MG-4068 (whole-action check before the first request) may give the shared check; this feature needs only its own two requests.
- Same place, other ids: MG-1128, MG-4068, MG-4043 (`ai_song_flow.cpp`), MG-585 (announced fallback), MG-1977 (planner deny list).
