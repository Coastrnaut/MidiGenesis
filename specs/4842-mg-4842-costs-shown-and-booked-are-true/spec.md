# Feature Specification: The cost that is shown and booked is the true one

**Feature Branch**: `feat/mg-4842-costs-true`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4842 (money): "Five places show or book a wrong amount: an answer that breaks off is booked as 0 by the AI verbs; the plan step shows the cost of a request
without its input; Claude Haiku 5.5 has a second price above 100,000 prompt tokens; an answer under a dated model name costs two different amounts; a declined
answer of the AI verbs is held at the worst case, and their question always says USD."

## Background (read in the code at 9aa4d29e23; reported by the sweep SWEEP-V as V-1, V-3, V-5, V-6 and V-7)

- Amounts are prices the person entered, per million tokens, times the tokens the provider reported. There is no built-in price table.
- Before a send an amount is set aside: the estimated input and the longest answer allowed. It is an estimate; real input can be higher (MG-1374).
- The song's cost record, the session's counter, the AI verbs' record and the exported audit each hold a cost for a request.
- Prices of Claude Haiku 5.5: https://platform.claude.com/docs/en/about-claude/pricing, read on 2026-12-25. USD per million tokens (input, 5-minute cache write, cache
  read, output): 0.10, 0.125, 0.01, 0.50 up to 100,000 prompt tokens; 0.50, 0.625, 0.05, 2.50 for a whole request above that. Cached input counts as prompt.

## Clarifications

### Session 2026-12-25 (nobody could be asked; the recommended option was taken each time, and each is reversible)

- Q: How does the plan step call its amount? → A: "Set aside for one request" (the lead's choice). It is an estimate, so it isn't called a maximum.
- Q: Which cost does a Haiku 5.5 request above 100,000 prompt tokens have? → A: Unknown, with the reason. The program doesn't work out a higher price by itself, because
  the person's prices may differ from the list prices.
- Q: Which served names count as the chosen model? → A: Only the chosen name itself and the chosen name followed by a hyphen and eight digits that form a date.
- Q: Do the session's counter and the AI verbs change for a clearly different served model? → A: No. They keep using the chosen model's price.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An answer that breaks off is not booked as free (Priority: P1)

The person sends an AI verb with live answers on. Words arrive, then the provider reports an error and the answer ends. The provider may still bill it, so the cost
record keeps the whole amount that was set aside.

**Why this priority**: it is the only case that is counted too low, and the cost limit then allows more than it should.

**Independent Test**: a stand-in begins an answer and then reports each kind of error; read the record of the AI verbs.

**Acceptance Scenarios**:

1. **Given** 10,000 estimated input tokens, at most 8,192 output tokens and prices of 4 and 20 USD, **When** an answer has begun and ends with an error of the kind rate limit,
   billing, sign-in, permission or not found, **Then** 0.20384 USD stay booked, each time.
2. **Given** the same request, **When** the provider refuses it with a rate limit or a missing sign-in before any answer, **Then** 0 is booked, as today.
3. **Given** a billing error inside a begun answer, **When** the person sends again, **Then** the AI verbs refuse until the connection is set up anew, as after any billing refusal.

---

### User Story 2 - The plan step shows what is set aside (Priority: P1)

The person chooses a number of layers for a song and reads the line about limits and cost before they ask for the plan.

**Why this priority**: "Cost of one request at most" is wrong when the input is left out, and the person decides by it.

**Independent Test**: write a brief, choose layers, read the amount, ask for the plan with a stand-in and compare with the amount set aside.

**Acceptance Scenarios**:

1. **Given** a paid model with complete prices and a brief, **When** the line is shown, **Then** its amount equals the amount set aside when the plan is asked for with that brief.
2. **Given** a paid model without a complete price, **When** the line is shown, **Then** it says that there is no price for the model yet, and names no amount.
3. **Given** a complete price and a request whose cost can't be known for another reason, **When** the line is shown, **Then** it says that the cost is unknown, and why.
4. **Given** a model on this computer without a price, **When** the line is shown, **Then** it says nothing about cost.

---

### User Story 3 - A long request to Claude Haiku 5.5 is not priced too low (Priority: P2)

The person has entered the lower price of Haiku 5.5. A request with more than 100,000 prompt tokens costs five times as much, which one price row can't say.

**Why this priority**: the amount would be five times too low, but such long requests are rare here.

**Independent Test**: price a request just at and just above 100,000 prompt tokens.

**Acceptance Scenarios**:

1. **Given** a price for Haiku 5.5, **When** a request has 100,000 prompt tokens, **Then** it is priced as entered.
2. **Given** the same price, **When** it has 100,001, cached input included, **Then** its cost is unknown, the reason names the limit, and before a send it is treated like
   any request without a price.
3. **Given** any other model, **When** a request is that long, **Then** nothing changes.
4. **Given** the same price and an AI verb over the Claude API, **When** its request is estimated at 100,001 prompt tokens, **Then** nothing is sent and the answer names the limit and
   the estimate; it doesn't say that the price is missing. At 100,000 the entered price is shown.

---

### User Story 4 - One request has one cost (Priority: P2)

The person chose a model by its short name and entered its price. The provider answers under the dated name of the same model.

**Why this priority**: the song's record then holds the worst case although the cost is known. It is too high, not too low.

**Independent Test**: a stand-in asked by the short name answers under the dated name; compare the song's record, the session's counter and the exported audit.

**Acceptance Scenarios**:

1. **Given** prices of 4 and 20 USD for the chosen name, **When** the dated version answers with 10,000 input and 2,000 output tokens, **Then** all of them hold 0.08 USD.
2. **Given** a price for the dated name itself, **When** it answers, **Then** that price is used.
3. **Given** a clearly different model answers and has no price, **When** the cost is recorded, **Then** the song's record keeps the worst case and the audit says unknown.
4. **Given** the price of the chosen name was used for another served name, **When** the audit is exported, **Then** the export names the model whose price was used.

---

### User Story 5 - The AI verbs book a declined answer and name the currency (Priority: P3)

**Why this priority**: small amounts, on the safe side, but the text is wrong for prices in another currency.

**Independent Test**: a stand-in declines with a known use; show the question with prices in EUR.

**Acceptance Scenarios**:

1. **Given** prices of 4 and 20 USD, **When** Claude declines and reports 10,000 input and 50 output tokens, **Then** 0.041 USD are booked.
2. **Given** prices in EUR, **When** the question about the Claude API is shown, **Then** its amounts say EUR.
3. **Given** a consent that was given for amounts in USD, **When** the same model, key and limit are used again, **Then** it isn't asked for again.

### Edge Cases

- A declined answer without a reported use keeps the worst case.
- An error that comes before the first words but inside an answer that the provider had accepted counts as begun.
- A begun answer that the person cancels: as today.
- A name that only resembles a dated version (another family, a suffix that is no date) counts as a different model.
- The brief is empty: the line shows the amount for the request without it; the amount follows the brief when the line is shown again.
- The repair request can cost more than the first, because it carries the refused plan; the line says that it may follow and gives no amount for it.
- The estimate before a send is on the high side (two characters count as one token), so a Haiku 5.5 request of about half the limit in real tokens can be held back although its
  price is known. The answer names the estimate, so that the person sees why. The opposite case, a real prompt above the limit after a lower estimate, is Known limit 1.
- The AI verbs over the Claude API have no "send without a price", so for a long Haiku 5.5 request they advise a shorter request or another model.
- Changing the currency of the price asks for the consent again, because the amounts in the question have changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An answer that ends with an error after the provider accepted the request MUST be booked by the AI verbs at the amount set aside, for every kind of error.
- **FR-002**: A refusal before any answer MUST be booked as today, and a billing error MUST stop the AI verbs whether or not an answer had begun.
- **FR-003**: The plan step MUST show, as "Set aside for one request", the amount that is set aside for the request that would be sent now, rounded up as in the song's record, and MUST NOT call it a maximum.
- **FR-004**: Without a complete price for a paid model the plan step MUST say so in the words of MG-4890 and name no amount. For another unknown cost it MUST give the reason. For a
  model on this computer without a price it MUST say nothing about cost.
- **FR-005**: A request to Claude Haiku 5.5 with more than 100,000 prompt tokens, cached input included, MUST have an unknown cost, whose reason names the limit. The rule applies to that model and its dated
  versions only. Before a send the estimate decides, and the request MUST be treated like any request without a price. The AI verbs MUST then name the limit and the estimate, and MUST NOT
  say that the price is missing. The program MUST NOT work out the higher price, because only the person's one price row is known.
- **FR-006**: The song's record and the exported audit MUST price a use by the served name; when that has no price and is a dated version of the chosen name, by the chosen
  name. The session's counter already does so. Any other served name without a price MUST stay unknown, and the song's record then keeps the worst case.
- **FR-007**: The audit export MUST name the model whose price was used when it isn't the served one, and MUST stay byte for byte the same in every other case.
- **FR-008**: An answer that Claude declined MUST be booked by the AI verbs at its cost when that is known.
- **FR-009**: The question about the Claude API MUST name the currency of the entered price. A consent given for USD MUST stay valid.
- **FR-010**: Nothing in this feature may send, repeat or block a request that isn't blocked today, except FR-005.

### Key Entities

- **Amount set aside**: the estimated input and the longest allowed answer at the entered prices, rounded up to a millionth.
- **Dated version**: the chosen name followed by a hyphen and a date of eight digits (year, month, day).
- **Begun answer**: the provider accepted the request and started to answer, whether or not words arrived.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the five kinds of error after the start, 0.20384 USD stay booked; before the start, 0.
- **SC-002**: The amount in the plan step equals the amount set aside, to a millionth.
- **SC-003**: 100,000 prompt tokens of Haiku 5.5 have a cost; 100,001 have none.
- **SC-004**: The example of User Story 4 gives 0.08 USD in the song's record, the session's counter and the audit.
- **SC-005**: The declined answer of User Story 5 is booked at 0.041 USD.
- **SC-006**: Each repair, taken out, turns a test red.

## Assumptions

- Only stand-in models are used in the tests; nothing is sent and nothing is spent.
- Whether a broken-off answer is billed isn't documented; the safe side is taken.
- Not part of this feature: token figures without cached input (V-4), a better input estimate (MG-1374) and a second price row for Haiku 5.5.
- **Known limit 1, a longer prompt than estimated (belongs to MG-1374)**: Haiku 5.5 costs five times as much above 100,000 input tokens. When the estimate before the send is below
  that limit and the real prompt is above it, the song's record keeps the amount set aside at the lower price. Example: a prompt of 100,001 tokens with 1,000 out costs 0.0525 USD
  instead of the 0.0105 USD worked out at the lower price, so 0.042 USD too little is booked.
- **Known limit 2, another model answers and has no price**: the song's record keeps the amount set aside and the audit says that the cost isn't known, but the session's counter, the
  record of the AI verbs and the key ring use the price of the chosen model. Example with invented prices: 10,000 tokens in and 2,000 out at 4 and 20 USD per million count as
  0.08 USD. If the model that answered costs 10 and 50 USD, 0.20 USD was spent, so 0.12 USD too little counts against the spending limit. If it is cheaper, too much counts and the
  limit stops too early. The error per request is the difference between the two prices; it has no upper bound in the program, because the second price isn't known.
- The new sentence of the plan step is on the owner's list and is delivered on its own, so it can be changed alone.
