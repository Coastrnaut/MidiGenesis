# Feature Specification: An answer that can't be used counts at the higher price of two models

**Feature Branch**: `feat/mg-5239-paid-client` (id MG-5268, spec folder `specs/5268-mg-5268-unusable-answer-higher-price`), built on MG-5239 in commits of its own

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5268: "The worst case of an unusable answer counts at the higher price of the asked model and the model that answered." Source: ruling 477, on a finding of the author of MG-5239. If the price of the model that answered isn't known, rulings 452 and 454 hold: the reservation stays, the cost is called unknown, and it is never lower than the reservation.

## Background (facts at MG-5239)

Words used below:

- **Worst case**: the highest estimate of a request before it is sent, at the price of the model asked for. It is reserved first.
- **Answer without a full usage**: an answer that names a model but gives no complete, usable count of its tokens. Either the program can't use the answer (a damaged part, or it broke off after it named its model), or the answer is good and its usage is missing or incomplete.
- **Dearer model**: here, a model at whose prices this request's worst case costs more than at the prices of the model asked for.
- **The four limits**: the studio counts money in four places: one session, one song project, one single AI action, and one batch.

What is wrong today: MG-5240 set the rule for an answer without a full usage. It counts as the worst case, and a usable count replaces its part when it is higher. The price is always that of the model asked for. When a dearer model answers, the real cost can be several times that, and the limit counts too little.
MG-5239 keeps the name of the model that such an answer gives, and repaired the key's own limit and the paid test client. It also made the session limit take the higher price, because that limit looked at the name already and would otherwise have counted less than before. The other three limits don't look at the name.

Where the line runs between the two features: MG-5239 keeps the name on every connection, and changes the session limit only as far as needed so that no amount gets lower. MG-5268 changes the song project, the single AI action and the batch, gives all four limits one shared rule, and adds the words of the reason.

## Clarifications

### Session 2026-12-28 (documented decisions; reversible)

- Q: Does the rule hold only for damaged answers? → A: No, for every answer that names a model and gives no full usage. A good answer without a usage has the same fault, and one rule is easier to check than two.
- Q: Which price is "higher" when one model is dearer for input and the other for output? → A: The whole worst case is worked out at each model's prices, and the higher sum counts. The answer came from one of the two models, never from a mix.
- Q: The model that answered has no known price. Why not the highest known price, as in the paid test client? → A: Rulings 452 and 454: in the studio the reservation stays and the cost is called unknown. The paid test client stops after such an answer; the studio doesn't, and MG-5240 decided this for it.
- Q: Does the studio stop after a dearer model's answer? → A: No. That isn't part of this feature.
- Q: What does the reason say when the dearer model's price counts? → A: The words that the batch already uses for a full usage: "another model answered, the higher price is booked". The session uses the same words.
- Q: The model asked for has no known price, but the one that answered has one. Which amount counts? → A: The worst case at the price of the model that answered. The session does so today for a good answer, and an amount that is known is better than none. The rule "never less than the reservation" holds here too; such a request has no known reservation. If neither price is known, ruling 452 stays: what was reserved stays, and the cost is unknown. Whether the prompt was to be stored can't be seen from an unknown reservation, so the dearer of the two input prices counts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio's limits count what a dearer model can have cost (Priority: P1)

A musician has set a limit in dollars and asks for a cheaper model. The service lets a dearer one answer, and the answer is damaged. The limit counts the higher price, so that the studio stops in time.

**Why this priority**: too little counted means that more money can be spent than the person allowed.

**Independent Test**: scripted answers, no connection. For each of the four limits one damaged answer of a dearer model; compare the counted amount with the amount worked out by hand.

**Acceptance Scenarios**:

1. **Given** a request to a cheaper model, **When** a dearer model answers and the answer can't be used, **Then** the session, the song project, the single AI action and the batch each count the worst case at the dearer price.
2. **Given** the same, **When** the answer also gives one usable count above its part of the worst case, **Then** each limit counts the worst case with that part replaced, at the dearer price.
3. **Given** a request to a dearer model, **When** a cheaper model answers and the answer can't be used, **Then** each limit counts the worst case at the price of the model asked for: never less than was reserved.
4. **Given** a limit with room for one more request at the asked price but not after the dearer amount, **When** the next request is to be sent, **Then** it isn't sent and the person reads the known text about the limit.

---

### User Story 2 - An unknown price is called unknown (Priority: P2)

The model that answered has no known price. The musician doesn't lose the reserved amount from the limit, and the records say that the cost isn't known.

**Why this priority**: nobody can work out a right amount here. The reservation must not get smaller, and a record must not pretend to know.

**Independent Test**: a damaged answer of a model without a price, for each limit.

**Acceptance Scenarios**:

1. **Given** a damaged answer of a model without a known price, **When** it is counted, **Then** each limit keeps the worst case at the asked price, or more when a usable count is above its part.
2. **Given** the same, **When** the session or the batch keeps a reason beside the amount, **Then** the reason says that the cost is unknown and names the model.

### Edge Cases

- The answer names no model: the asked price counts, as today.
- The answer names the asked model with a date behind it: it is the asked model.
- An error that surely cost nothing (the closed list of MG-5240) counts as before, whatever name comes with it: nothing in the session, the single AI action and the batch, and the reservation in the song project (MG-5240 kept that on purpose).
- A request that never left the computer counts nothing.
- The model asked for has no known price, and the one that answered has one: the worst case at that price counts. If neither has one, the cost stays unknown.
- A local server without prices: nothing is counted, as today.
- A stand-in for tests that gives no name: the asked price, as today.
- A request that sends a stored prompt: it is held at the price for storing. The same holds at the prices of the model that answered.
- An answer with a full usage: nothing changes (MG-4969).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For an answer that names a model and gives no full usage, each of the four limits MUST count the higher of two sums: the worst case of the request, with every usable count that is above its part, at the prices of the model asked for, and the same at the prices of the model that answered.
- **FR-002**: For such an answer, no limit may count less than was reserved for the request, and none less than it counts today. What FR-006 names counts as before, also when that is less.
- **FR-003**: If the model that answered has no known price, each limit MUST keep the sum at the prices of the model asked for. Where a limit keeps a reason beside the amount (session, batch), it MUST say that the cost is unknown and name the model; the request's own cost record then books the reservation and gives no billed amount. When the higher sum is that of the model that answered, the reason MUST say that another model answered and the higher price is booked.
- **FR-004**: The four limits and the request's own cost record MUST take the amount from one shared rule, so that they can't differ.
- **FR-005**: The song project's record can't raise a reservation. A higher sum MUST be written as the use of that request, as MG-5240 does for a high count.
- **FR-006**: Errors on the closed list, requests that were never sent, answers with a full usage, answers without a name and servers without prices MUST count as before.
- **FR-007**: The number of tokens that a limit counts doesn't change: a price changes no count.
- **FR-008**: For each of the four limits a planted fault MUST be prepared that turns its test red. It is run only after the owner has agreed.
- **FR-009**: The reason beside an amount of the worst case MUST begin with "usage not reported; worst case counted; ". Until now it said "charged", which isn't true: the amount counts against the person's limits, and what the provider bills isn't known here (entry A29 of the owner's list for gate 12). Lists that were written before keep their words. No confirmation text and no other text for the person changes. The other words of the reason (FR-003) are those that MG-4969 and MG-1329 already use.

### Key Entities

- **Counted amount**: what one request adds to a limit; has the amount and, for session and batch, a reason.
- **Reservation**: the amount held for a request before it is sent.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a damaged answer of a dearer, a cheaper, an unknown and the asked model, with and without a usable count, all four limits show the amount worked out by hand, to the millionth of a dollar.
- **SC-002**: In none of these cases does a limit count less than the reservation.
- **SC-003**: After a dearer model's damaged answer, a request that no longer fits the limit isn't sent: 0 requests.
- **SC-004**: All tests of MG-5240 and MG-5239 that were green stay green. This feature changes one word in them: two checks of MG-5240 expect "worst case counted" instead of "worst case charged" (FR-009).
- **SC-005**: No test connects to a provider or opens the computer's own key store.

## Assumptions

- MG-5239 is in place: every connection keeps the name of the model, also when the answer can't be used. Without it this feature has nothing to work with.
- MG-5240 is the feature before; its recorded spec isn't changed. Its rule for one usable count and its closed list are used, not copied.
- A dearer model of which the program knows no price can cost more than was reserved. Rulings 452 and 454 accept that for the studio.
- Amounts that couldn't be written into the key list are the subject of MG-5261.
- The key's own limit and the paid test client follow MG-5239 and aren't changed here.
