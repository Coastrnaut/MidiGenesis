# Feature Specification: One carried-over attempt after a confirmed credit refusal (MG-1377)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1377-mg-1377-privacy-provider-spend-ledger-system-persist`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1377 (ledger source CAP-0091, unit E-IDEA-0012; actor system; artifact spend ledger; persist), started
under owner decisions 311 and 323. Acceptance (ledger text, no AC labels): "Use confirmed unprocessed credit refusal then
one authorized subsequent key; require same request identity and exactly one subsequent attempt. A timeout must not
replay. Check amounts against independent integer accounting."

**Reading**: the ledger text is short and gives no test names, so this spec takes the smallest testable reading and
splits the sentence into three acceptance items (AC-1 the carried-over attempt, AC-2 the timeout, AC-3 the amounts). The
spend ledger here is the key ring ledger of MG-871 (`mg.keyring_ledger/1`), which already records every key, its spend,
its reservations and every announced rollover.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does the caller learn which carry-over to use for its second attempt? → A: The credit-refusal answer keeps
  the provider's own failure kind and code (callers of MG-871 see no change) and its message gains one sentence naming
  the new carry-over's id; the session also answers "which carry-over is open for this request identity", and the ring
  view lists it. The caller passes that id with the same request.
- Q: Does the second attempt need a further approval beyond the announced rollover? → A: No; the announced
  `credit_exhausted` rollover to a live key with a credential is the authorization (the owner's per-lane key rule
  decides which keys are in the ring). The lane operator who does not want a rerun simply does not ask for it.
- Q: Does an open carry-over expire? → A: No timer; it stays open until used, and it can never be used after the ring's
  hard stop (every send is refused then) or once its target key is removed (refused `keyring.carryover_key`, kept open in
  the record for the audit).
- Q: Is the carry-over marked used when the second attempt's send then fails before reaching the provider? → A: Yes;
  it is marked used before the call, so a second attempt is never made, and the settlement follows the MG-871 amendment
  001 table (a send that never left releases its worst case on the target key).

## Background

The key ring (MG-871) spends from up to five keys. When the active key meets a credit refusal, the ring marks that key
as without credit and announces a rollover to the next key with remaining cap; it never sends anything again by itself
(one request makes at most one call). The owner's paid-key rule says a song refused for credit reruns as the same cell on
the next approved key as attempt 2, keeping the attempt-1 record. Today nothing in the spend ledger ties the second
attempt to the refused first one: the ledger cannot prove that the rerun carried the same request, that it happened only
once, that the first attempt was really unprocessed (nothing billed), or that a timed-out request was never rerun.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refused request is carried to the next key exactly once (Priority: P1)

A request is sent on key A. The provider refuses it for credit before processing it: an HTTP error status, no usage
reported, so its worst case is released and key A is charged nothing. The ring announces the rollover to key B (as
today) and now also records, in the same ledger write, one open carry-over: the identity of the refused request, the key
it was refused on, the key it may go to and the amounts. The caller then sends the same request once more as the
carried-over attempt. The ring checks that the request is the same one, that the carry-over is still open and that key B
is the active, authorized key; it reserves the worst case on key B and marks the carry-over used in one durable write
before the request goes out. Any later attempt to use the same carry-over is refused and sends nothing.

**Why this priority**: AC-1; without the record the rerun cannot be shown to be the same cell, once, on an announced key.

**Independent Test**: a mock provider refuses the first call for credit (HTTP 400, no usage) on key A; the carried-over
send of the same request on key B succeeds once; a second carried-over send is refused; the mock counts exactly two
calls in all.

**Acceptance Scenarios**:

1. **Given** a ring with keys A and B and a mock that refuses on A with a credit refusal (HTTP 400, no usage), **When**
   the request is sent, **Then** key A is marked without credit, a `credit_exhausted` rollover A to B is announced and
   recorded, and one open carry-over naming the request's identity, A, B and the released worst case is stored in the
   same ledger write.
2. **Given** that open carry-over, **When** the same request is sent as the carried-over attempt, **Then** its worst
   case is reserved on B and the carry-over is marked used before the mock is called, the mock is called once, and the
   carry-over records the outcome of attempt 2.
3. **Given** a used carry-over, **When** the carried-over attempt is asked for again, **Then** it is refused with
   `keyring.carryover_used`, nothing is reserved and the mock is not called.
4. **Given** an open carry-over, **When** a different request (another identity) asks to use it, **Then** it is refused
   with `keyring.carryover_mismatch` and nothing is reserved or sent.
5. **Given** an open carry-over whose target key is no longer the active usable key (removed, without credit, or its
   cap cannot cover the worst case), **When** the carried-over attempt is asked for, **Then** it is refused with
   `keyring.carryover_key` and nothing is sent; the ring never picks another key for it silently.

---

### User Story 2 - A timeout is never replayed (Priority: P1)

A request on key A times out (or ends in any other uncertain way: network error, cancellation, server error, overload, a
malformed answer). The provider may have processed and billed it. Its worst case stays reserved on key A as today, and
no carry-over is written, so no second attempt can be made through the ring for it.

**Why this priority**: AC-2; a replay of a request that may have been billed can spend twice.

**Independent Test**: a mock times out on key A; the ledger holds A's worst case reserved and no carry-over; a
carried-over attempt for that request is refused with `keyring.carryover_none` and the mock counts one call.

**Acceptance Scenarios**:

1. **Given** a mock that times out on key A, **When** the request is sent, **Then** key A keeps the worst case
   reserved, no rollover happens, no carry-over is stored and the mock counts one call.
2. **Given** that state, **When** a carried-over attempt is asked for the same request, **Then** it is refused with
   `keyring.carryover_none` and the mock is not called again.
3. **Given** a credit refusal that is not confirmed unprocessed (a billing error inside an answer that had started: no
   HTTP error status), **When** the request is sent, **Then** the key is marked without credit and the announced
   rollover happens as in MG-871, its worst case stays reserved, and no carry-over is stored.

---

### User Story 3 - The amounts match an independent count (Priority: P2)

Every amount the ring stores for the two attempts (released worst case on A, reserved, charged or held amount on B, and
each key's spent and reserved totals) is a whole number of micro-USD and matches a count made independently in the test
from the planted prices and usage.

**Why this priority**: AC-3; the carry-over must never hide a cost or count one twice.

**Independent Test**: the test computes, with its own integer arithmetic, each key's expected spent and reserved
micro-USD for a planted sequence (credit refusal on A, carried-over attempt on B answered with reported usage; and a
second sequence where attempt 2 times out) and compares them with the saved ledger after reloading it from disk.

**Acceptance Scenarios**:

1. **Given** planted prices and a carried-over attempt that is answered with reported usage, **When** the ledger is
   reloaded, **Then** A's spent and reserved are 0, B's spent equals the independently computed charge and B's reserved
   is 0, and the carry-over's stored amounts equal the same values.
2. **Given** a carried-over attempt that times out, **When** the ledger is reloaded, **Then** B keeps the worst case
   reserved, the carry-over is used (no further attempt) and its outcome is uncertain.
3. **Given** a ledger written before this feature (no carry-over field), **When** it is loaded, used and saved again
   without any credit refusal, **Then** its bytes are unchanged apart from what MG-871 already writes.

### Edge Cases

- A credit refusal on the last usable key: the ring stops (`all_keys_exhausted`) as today; no carry-over is stored,
  because no authorized key exists.
- Two carry-overs for the same request identity are never open at once: a second credit refusal of the carried-over
  attempt itself (on key B) stores no new carry-over (`exactly one subsequent attempt`), and the stop or rollover is
  announced as in MG-871.
- A ledger write that fails while storing or using a carry-over: nothing is sent, and the session refuses further
  requests with `keyring.ledger_unsaved` as in MG-871 amendment 001.
- The ledger keeps at most 10 000 carry-over records (the same bound as rollover records); past it the oldest used
  records are not dropped: a new carry-over is refused with `keyring.carryover_full` and the refusal is announced.
- An open carry-over has no timer: after the ring's hard stop or the removal of its target key it can no longer be used
  (refused `keyring.carryover_key` or `keyring.hard_stop`), and it stays in the record as `open` for the audit.
- A mock provider cannot spend; carry-overs on a mock ring are recorded the same way so offline tests exercise the path.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The ring MUST store one carry-over only after a confirmed unprocessed credit refusal: failure kind
  `spend_limit`, an HTTP error status of 400 or above, and no reported usage (the MG-871 amendment 001 "release" case).
- **FR-002**: The carry-over MUST be stored in the same ledger write as the announced `credit_exhausted` rollover, and
  MUST name the request identity, the refusing key, the target key (the rollover's new active key), the released worst
  case, the time and its state (`open`). The refusal answer returned to the caller MUST keep the provider's failure
  kind and code and MUST name the carry-over's id in its message; the session MUST also return the open carry-over for
  a given request identity.
- **FR-003**: The request identity MUST be version 2 of the audit request hash (ruling R168: SHA-256 over model, maximum
  tokens, schema hash, system text and turns, with each turn's tool calls and tool results), so a reworded or retuned request is a different request.
- **FR-004**: A carried-over attempt MUST be an explicit call by the caller naming the carry-over; the ring never resends
  by itself, and an ordinary send of the same request is an ordinary new request (outside this feature).
- **FR-005**: Before the carried-over attempt is sent, the ring MUST check the identity (`keyring.carryover_mismatch`),
  that the carry-over exists (`keyring.carryover_none`) and is open (`keyring.carryover_used`), and that its target key
  is the active usable key that covers the worst case (`keyring.carryover_key`); then it MUST reserve the worst case on
  the target key and mark the carry-over used in one durable write before the call. Any failure sends nothing.
- **FR-006**: The carried-over attempt MUST make exactly one call, and its settlement MUST follow the MG-871 amendment
  001 table (charge reported usage, release or keep the worst case); the carry-over records attempt 2's outcome
  (`charged`, `released`, `uncertain` or `spend_refused`) and amount.
- **FR-007**: A timeout or any other uncertain outcome, and a credit refusal that is not confirmed unprocessed, MUST NOT
  store a carry-over; the worst case stays reserved on the key as in MG-871.
- **FR-008**: A request identity MUST have at most one carry-over ever: a credit refusal of a carried-over attempt, or
  of a later ordinary send of the same request, MUST NOT store a further carry-over while any carry-over (open or used)
  with that identity exists; the key is marked without credit and the rollover or stop is announced as in MG-871.
- **FR-009**: Every amount MUST be a whole number of micro-USD; no floating-point value enters a carry-over or a key
  total.
- **FR-010**: The carry-over field MUST be optional in `mg.keyring_ledger/1` and written only when a carry-over exists,
  so a ledger without carry-overs keeps its bytes and an older ledger loads and behaves as MG-871 (the old route).
- **FR-011**: Storing and using a carry-over MUST be announced in the session notices (labels, codes and amounts only);
  the rollover record handed to the journal sink stays as in MG-871 and the carry-over itself lives in the ledger; no
  key text, request text, answer text or credential is stored or shown.
- **FR-012**: The person-facing ring view MUST list each carry-over (from, to, state, amounts, time) so a refused cell's
  two attempts are visible together.
- **FR-013**: Tests MUST use mock providers and planted keys only; zero outbound connections; a mock never counts as a
  real model. The live lanes that use this on real keys are operator-run and never run by an agent.

### Key Entities

- **Carry-over**: the link between a refused attempt 1 and its one authorized attempt 2: request identity, from key, to
  key, attempt-1 released worst case, attempt-2 reserved worst case, attempt-2 outcome and charged amount, state
  (`open`, `used`), times.
- **Key ring ledger**: the MG-871 record of keys, spend, reservations and rollovers, which gains the optional list of
  carry-overs.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted credit-refusal sequence the mock provider counts exactly 2 calls, whatever the number of
  further carried-over requests (at least 3 extra tries in the test), and every extra try is refused with a stated code.
- **SC-002**: In the planted timeout sequence the mock counts exactly 1 call and no carry-over exists in the saved
  ledger.
- **SC-003**: 100% of stored amounts (per key spent and reserved, per carry-over released, reserved and charged) equal
  the test's independent integer count after reloading the ledger from disk. "Independent" means the test computes the
  amounts from the planted token counts and prices with its own whole-number formula, without calling the product's
  cost or rounding functions.
- **SC-004**: A ledger written before this feature, loaded and saved without a credit refusal, is byte-identical to the
  bytes MG-871 writes for it.

## Assumptions

- The key ring ledger of MG-871 is the spend ledger this id persists to; the evidence attempt ledger and the budget
  journal are unchanged (their own ids cover them).
- "Authorized subsequent key" means the key the announced `credit_exhausted` rollover made active (a live key with a
  credential and remaining cap); per-lane key maps of the paid lanes stay in the operator's lane configuration.
- Wiring the paid-lane drivers (`mg_real_run` ring path, factory runner) to call the carried-over attempt is a later
  consumer change, proposed as its own id; this feature provides and tests the ledger and ring part.
- Paid or live runs on real keys are operator-run only; no agent plans or makes a live call.
