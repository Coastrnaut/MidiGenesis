# Feature Specification: A paid answer of another model is kept

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4969 (ruling 343): "A paid Claude API answer that comes from another model than the pinned one is thrown away, while batch and Claude Code answers are kept. Keep it under AI activity as a refused answer, with both model names. It never becomes a candidate by itself, and later sends stop as they do today."

## Clarifications

### Session 2026-12-25

Autonomous run: these are the author's defaults, not answers of the owner; each can be changed later.

- Q: Is an answer that names no model kept too? → A: Yes. It was billed in the same way; its entry says that the answer did not name its model.
- Q: May the person use a kept plan of another model? → A: Yes, by an action of their own, as with every other refused or kept plan. Nothing is offered for approval by itself.
- Q: Which reason is shown when the answer is also cut or unreadable? → A: The other model. It explains why later requests stop, too.
- Q: Are tool requests in such an answer kept? → A: No. They are not run either; the entry in AI activity is made all the same.
- Q: Is the answer booked as paid? → A: As charged when its cost is known; otherwise its reserved amount stays reserved, because the request left the computer.
- Q: At whose price is the answer booked? → A: At the price of the model that answered. When that model has no price here, or no name, the cost isn't known and the reserved amount stays reserved (judge, 2026-12-26).
- Q: Does a batch follow the same rule? → A: Yes. An answer of a model without a price, or without a name, keeps its worst case booked; before, the price of the model asked for was booked (ruling 452, 2026-12-27).
- Q: The answer's model name is the name asked for with a date behind it (claude-x and claude-x-20261201). Is that another model's price? → A: No. It is the model asked for and costs its price, unless the dated name has a price of its own (ruling 452, 2026-12-27). Whether a pinned run accepts such an answer isn't changed.
- Q: Does the rule hold only for a pinned model? → A: No. It holds on every paid way and is decided by the name in the answer: the AI verbs, the limit of one Claude key, and a paid address of another provider follow it too, also when the answer failed for another reason after it arrived. Only a model on this computer and a mock need not name their model (ruling 454, 2026-12-27).
- Q: The cost isn't known, but the reported usage costs more than the reserved amount even at the price asked for. What counts? → A: The higher of the two, on every way (ruling 455, 2026-12-27).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The notes of a refused answer stay in the song (Priority: P1)

Someone pinned a Claude model and asks for a changed part ("Vary with AI"). The service answers with another model. The answer is billed. Today its notes are gone and nothing shows what was paid for.

**Why this priority**: it is the loss that the ruling names.

**Independent Test**: a stand-in for the service answers with another model name; read AI activity.

**Acceptance Scenarios**:

1. **Given** a pinned model, **When** an answer with notes comes from another model, **Then** AI activity lists it under "Refused AI answers" with its notes and both model names, also after the studio was closed and opened again.
2. **Given** the same, **When** the action ends, **Then** no candidate waits for approval, the song is unchanged and the message says where the answer is kept.
3. **Given** the same, **When** another request is asked for, **Then** nothing is sent, as today, and no second refused answer is listed.
4. **Given** an answer that names no model, **When** it arrives, **Then** it is kept in the same way, and the entry says that the answer did not name its model.
5. **Given** three alternatives were asked for and the second comes from another model, **Then** the first waits for approval, the second is kept as refused, and the third is not asked for.

---

### User Story 2 - A refused plan can be read (Priority: P1)

Someone asks for a song plan ("Ask AI for a plan", or Compose with a provider). The plan comes from another model.

**Why this priority**: a plan is the most expensive single answer.

**Independent Test**: the same stand-in for each of the two ways.

**Acceptance Scenarios**:

1. **Given** "Ask AI for a plan", **When** the plan comes from another model, **Then** it isn't offered for approval, "Show refused plan" shows its text, and the reason names both models.
2. **Given** Compose with a provider, **When** the plan comes from another model, **Then** no song is made from it, and it is listed in "Kept AI plans", also after the studio was closed and opened again.

---

### User Story 3 - A refused answer of the other windows is shown (Priority: P2)

The AI verb panel and the brief editor show the answer text that arrived, marked as not used. An AI session lists the refused answer in AI activity.

**Why this priority**: these ways are used less, and the first two already show answers that weren't used.

**Independent Test**: the same stand-in for the verb route and for a session.

**Acceptance Scenarios**:

1. **Given** the AI verb panel, **When** the answer comes from another model, **Then** the panel shows its text, says that it wasn't used, names both models, and the song is unchanged.
2. **Given** an AI session, **When** a role's answer comes from another model, **Then** AI activity lists one refused answer with both model names, and the session stages nothing from it.
3. **Given** the cost of that answer is known, **Then** it is booked as charged.
4. **Given** a sent batch, **When** an answer comes from a model without a price, or names no model, **Then** the answer is kept as before, its worst case stays counted against the cost limits, and its entry in the cost record says that the cost is unknown.
5. **Given** a request or a batch, **When** the answer's model name is the name asked for with a date behind it, **Then** the price of the model asked for is booked.
6. **Given** a paid connection without a pinned model, **When** an answer comes from a dearer model with a price, **Then** that model's price is booked; **When** the model has no price or the answer names none, **Then** the reserved amount stays counted and the cost isn't known. The same holds for an answer that is refused as unreadable, and for the limit of one Claude key.

### Edge Cases

- A plan is longer than 64 KiB: both models are named, its beginning is kept as the refused plan, and the message says so.
- A plan's answer has no text: both models are named and nothing is kept.
- The other model answered the request for a repair: the text of that answer is kept and the message says that the plan before it is not; when it has no text, the plan before it is kept.
- An answer that the safety check refused is not compared with the pinned model, as before; so it does not stop later requests.
- The connection tests of the Models page and Provider Studio send no request of the person and keep no answer: left out.
- The answer was also cut at the output limit: the other model is named as the reason, and what arrived is kept.
- The answer holds no readable notes: the entry says so and still names both models.
- The answer asks for tools instead of giving text: the entry is made; the tool requests are neither run nor kept.
- A safety check refused the answer's words: that refusal comes first and its rules hold (its words are never written to a file or a record).
- The refused answer can't be stored: the message says so, as for any other answer that can't be stored.
- The refusal of a later request because of an earlier answer has the same code but no answer: it is never listed.
- The song is open read-only, or no song folder exists: nothing can be stored with the song, as today.
- The request names no model, as Compose's: it asks for the connection's own model, which is the pinned one. It is sent, and the record says "held" only when the answer names the pinned model.
- The answer names no model on a connection that never names one and pins none (a model on this computer, a mock; never a paid address): its cost is booked at the price of the model asked for, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An answer of the pinned Claude connection that comes from another model, or that names no model, MUST be handed on as a refused answer together with its text. It MUST NOT count as a successful answer anywhere.
- **FR-002**: The reason MUST name the pinned model and the model that answered, or say that the answer didn't name its model, and MUST say that the answer wasn't used and that nothing was sent again.
- **FR-003**: A contextual AI action MUST store such an answer in the song under "Refused AI answers" with its reason, the model that answered and its notes when they can be read. When no model was named, the entry MUST NOT name one as the answering model.
- **FR-004**: "Ask AI for a plan" MUST keep such a plan as a refused plan that "Show refused plan" can open. Compose MUST list it in "Kept AI plans".
- **FR-005**: The AI verb panel and the brief editor MUST show such an answer as not used. An AI session MUST list it under "Refused AI answers".
- **FR-006**: No candidate, approval, change of the song or plan proposal may come from such an answer unless the person uses it.
- **FR-007**: After such an answer, later requests of the pinned connection MUST be refused before they are sent, as today, and such a refusal MUST NOT be listed as an answer.
- **FR-008**: Such an answer MUST count as a request that was sent: in the number of requests, in the journal of a session (it must not be sent again as if it had never left), and as charged at the price of the model that answered. When that model has no price in the person's price table, or gave no name, the reserved amount MUST stay counted against every cost limit and the record MUST say that the cost is unknown; the price of the model asked for MUST NOT be used, except that the reported usage at that price counts in place of the reserved amount when it is higher. This MUST hold on every paid way, with or without a pinned model, and also for an answer that is not used for another reason (refused by the AI or by the studio, cut off, or cancelled by the person while it arrived whole): the session, the song, the AI verbs, the limit of one Claude key, and a paid address of another provider. The same MUST hold for each answer of a batch; a dearer model with a price is still booked at its own price and a cheaper one at the price of the model asked for (MG-1329). An answer whose model name is the name asked for followed by "-" and a date of eight digits MUST count as the model asked for, unless the dated name has a price of its own.
- **FR-009**: The entries in the song MUST hold notes, codes and the program's own sentences only, never the words of the answer. A refused plan is kept by the rules for refused plans.
- **FR-010**: What is sent to a provider MUST stay byte-identical.

### Key Entities

- **Refused AI answer**: a record in the song with a title, the reason, the model that answered, the time and the notes, if any.
- **Refused plan / kept plan**: the text of a plan that isn't used by itself; the person can read, correct and use it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all five ways (contextual action, plan request, Compose, verb panel or brief editor, session), 100% of the answers of another model can be found afterwards; today it is 0%.
- **SC-002**: 0 candidates and 0 changes of the song come from such an answer without the person's action.
- **SC-003**: After such an answer 0 further requests leave the computer until the person connects again. Not covered: an answer that the safety check refused (see the edge cases).
- **SC-004**: Each entry and each message names both models, or says that no model was named. Not covered: the list "Kept AI plans", which shows the date and time of a plan; the message at the end of Compose names the models.

## Assumptions

- The existing places are used: "Refused AI answers" (MG-4131), refused plans (MG-624), "Kept AI plans" (MG-4802) and the answer box (MG-4260). No new store and no new window.
- MG-1329 decided that such an answer isn't used; its specification stays as it is, and only the loss of the answer changes here.
- Batch and Claude Code already keep such answers; only what a batch books for them changes here. The command line doesn't pin a model.
- The window for revision requests has no connection to a provider in the product, so it isn't changed.
- Not covered here: the paid test client's own guard and the file of its key limits (MG-5239); an error answer without usage, a usage report without token counts, and the thinking text missing in the reserve (MG-5240).
- The wording is a default; the owner may change it.
