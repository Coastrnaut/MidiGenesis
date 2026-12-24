# Feature Specification: Same-cell retry on an authorized key after a confirmed credit rejection (MG-1321)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1321-mg-1321-privacy-provider-evaluation-harmony-operator-create`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1321 (source CAP-0035, unit R-IDEA-7049, drafted by research, actor operator, no predecessors), started under
owner decisions 311 and 323. Acceptance: mock a confirmed credit rejection before processing; rotate only to an
explicitly authorized eligible key, same cell, bounded retry, separate ledger entry. Plant a replay after an ambiguous
disconnect.

Name note: the ledger name "evaluation: harmony, operator: create" does not describe the acceptance (it came from the
research allocation draft); this spec follows the acceptance and the CAP-0035 source and leaves the name to the lead.

## Background

The Claude key ring (MG-871) holds up to five labelled keys with caps. When a sent request meets a credit-exhausted
refusal, the ring marks that key exhausted and, announced and recorded, makes the next usable key active; it never resends
the request itself (one send makes at most one call). The owner's standing rule for paid lanes (2026-12-09 and
2026-12-10, CLAUDE.md "Paid key switching") is that a spend refusal switches to the lane's next approved key and reruns
the refused song as the same cell (row, brief, seed, settings, order) as attempt 2, keeping attempt 1's record, and that
a rate limit never switches keys. Today the rerun is done by hand or by a lane driver; nothing in the product checks
that the new key was approved for that use, that the rerun is the same cell, that retries are bounded, or that an
ambiguous disconnect (the request may have been processed and billed) is never retried as if it had been refused.

This feature adds a bounded same-cell retry for exactly one case: the provider confirmed a credit rejection before it
processed the request. The retry goes only to a key the person explicitly authorized for retries, sends the same request
bytes, is bounded, and writes its own ledger entry per attempt. An ambiguous outcome never triggers a retry or a key
change, and a replay of such a cell is refused.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Who sends the retry: the existing key-ring send wrapper or a separate step? → A: A separate, opt-in retry step
  around the existing wrapper, used only by callers that pass a cell id; the wrapper keeps its "one send, one call" rule.
- Q: How does the key ring know an authorization came from a person? → A: Through the person-facing studio CLI keys
  command with an explicit flag (`--i-authorize`); no MCP or role tool exposes these actions, and a session call by any actor other than a person is refused
  with `keyring.not_permitted`.
- Q: How is an uncertain attempt resolved so the cell can run again? → A: By a person-only command that records the
  outcome of that attempt (`answered` or `not_billed`) with time; until then any replay is refused.
- Q: Which keys count toward the bound "min(2, authorized keys)"? → A: Authorized keys other than the key of attempt 1;
  with none, the bound is 1 attempt (no retry).
- Q: What is the "request content hash"? → A: SHA-256 of the canonical request (model, system text, turns, output schema,
  tools and settings) computed in memory; only the hash is stored, never the text.

### Session 2026-12-23

Independent reader's repair (reader acc0, 2026-12-23), recorded as the answer of this autonomous run.

- Q: Is a rate limit one of the uncertain outcomes whose planted replay is refused? → A: No; FR-006 lists the uncertain
  outcomes and a rate limit is not one of them. After a rate limit FR-007 holds: 0 retries and 0 key changes (SC-003).

## Operator and agent parts

- **Operator-run (never done by an agent)**: authorizing keys for retries, running paid lanes, and any real credit
  rejection on a real key. Agents never contact a provider, never use a real key and never authorize a key.
- **Agent-doable (this feature)**: the retry rule and its ledger entries in the key ring, the person-only authorization
  commands, and tests with a mock provider that returns planted confirmed credit rejections and planted disconnects.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A confirmed credit rejection retries the same cell on an authorized key (Priority: P1)

An operator has authorized keys B and C for retries. A cell is sent on key A; the provider answers with a credit
rejection before processing (no tokens used). The ring marks A exhausted and makes B active as it does today; because B
is authorized and eligible (usable, has its terms, covers the worst case), the same request is sent once more on B as
attempt 2 of the same cell. Each attempt has its own ledger entry with the cell, the attempt number, the key label and
the outcome.

**Why this priority**: the acceptance's main flow; it keeps the work of a paid lane without manual reruns.

**Independent Test**: a mock provider refuses with a confirmed credit rejection on A and answers on B; the cell ends with
two attempt entries (A refused, B answered), the same request hash on both, and one announced rollover.

**Acceptance Scenarios**:

1. **Given** keys A (active), B and C, B and C authorized, **When** the mock confirms a credit rejection on A, **Then**
   the cell is sent again on B with byte-identical request content, and the ledger holds two entries for the cell
   (attempt 1 on A `credit_rejected`, attempt 2 on B `answered`).
2. **Given** the same, but B also confirms a credit rejection, **When** the retry runs, **Then** it moves to C as attempt
   3 only if the bound allows it, else it stops with `keyring.retry_bound` and the cell is kept for later.
3. **Given** a key ring without any retry authorization (a ledger written before this feature), **When** a confirmed
   credit rejection arrives, **Then** behaviour is exactly as today: the rollover is announced and recorded, nothing is
   resent, and the caller gets the refusal (old route).

---

### User Story 2 - Retry only to an explicitly authorized, eligible key (Priority: P1)

The next key in ring order may not be authorized for retries, or may be unable to take the request (exhausted, removed,
missing credential, missing terms, not enough cap). The retry never goes to such a key; the cell is stopped and kept, and
the reason is shown.

**Why this priority**: "rotate only to an explicitly authorized eligible key".

**Independent Test**: planted rings where the next active key is unauthorized, without terms, or below the worst case;
no second send happens and the stop reason names the key and the reason.

**Acceptance Scenarios**:

1. **Given** B becomes active after A's credit rejection but B is not authorized, **When** the retry rule runs, **Then**
   nothing is resent and the cell stops with `keyring.retry_not_authorized` naming B.
2. **Given** B is authorized but has no recorded terms or cannot cover the worst case, **When** the rule runs, **Then**
   nothing is resent and the cell stops with `keyring.retry_ineligible` naming B and the reason.
3. **Given** a request that only a person may authorize, **When** an agent or role tries to authorize a key for retries,
   **Then** it is refused with `keyring.not_permitted`.

---

### User Story 3 - An ambiguous disconnect is never retried or replayed (Priority: P1)

A cell is sent and the connection drops, or the request times out, after it may have reached the provider. That outcome
is uncertain: the worst case stays reserved, the key stays active, nothing is resent and no key changes. A later attempt
to replay the same cell automatically is refused until a person resolves the uncertain attempt.

**Why this priority**: the acceptance's plant; an ambiguous outcome may already have been billed and produced output.

**Independent Test**: a mock provider drops the connection after the request is sent; the rule records one uncertain
attempt, sends nothing more, and a planted replay of the cell is refused with `keyring.retry_uncertain`.

**Acceptance Scenarios**:

1. **Given** a mock disconnect after sending on A, **When** the rule runs, **Then** no retry and no rotation happen, the
   attempt entry says `uncertain`, and A's worst case stays reserved.
2. **Given** that uncertain attempt, **When** a replay of the same cell is attempted, **Then** it is refused with
   `keyring.retry_uncertain` and nothing is sent.
3. **Given** a rate limit or an overload on A, **When** the rule runs, **Then** no key changes and nothing is resent by
   this feature (a rate limit never switches keys).

### Edge Cases

- A credit refusal from the key ring itself before sending (cap reached, combined cap, hard stop) is not a provider
  rejection; it follows the existing preflight rollover and is not counted as a retry attempt.
- A credit rejection with reported usage above zero tokens is not "before processing": it is charged as reported and not
  retried.
- A cancellation by the person ends the cell; nothing is retried. It is recorded `cancelled` and, because the request
  may already have reached the provider, it blocks a replay like an uncertain attempt until a person resolves it.
- The bound counts attempts per cell across keys; a person may start a new run of the cell later, which is a new attempt
  number with its own entry, never a silent resend.
- Removing a key's retry authorization takes effect for the next decision; an attempt in flight is not cancelled by it.
- Mock providers never count as real models; their attempts are marked mock in the entries.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The key ring MUST distinguish a confirmed credit rejection before processing (the provider refused for
  credit with an error status and reported no tokens used) from every other outcome.
- **FR-002**: Only after a confirmed credit rejection MAY the same cell be sent again, and only on the key the ring made
  active by its announced rollover, when that key is explicitly authorized for retries and eligible (live, not
  exhausted, credential present, terms recorded, cap covers the worst case).
- **FR-003**: A retry MUST send byte-identical request content (same cell: same request, model and settings); the ring
  MUST refuse a retry whose content hash differs from attempt 1 (`keyring.retry_changed`).
- **FR-004**: Retries per cell MUST be bounded: at most 1 + min(2, number of authorized keys other than attempt 1's key)
  attempts in total; past the bound the cell stops with `keyring.retry_bound`.
- **FR-005**: Every attempt MUST have its own entry in the key-ring ledger: cell id, attempt number, key label, request
  content hash, outcome (`answered`, `credit_rejected`, `refused`, `uncertain`, `cancelled`), time, and mock flag.
  Attempt 1's entry is never changed by later attempts.
- **FR-006**: An uncertain outcome (disconnect, timeout, overload, server error, malformed reply; and a cancellation,
  recorded `cancelled`) MUST
  NOT trigger a retry or a key change by this feature, and any replay of a cell with an unresolved uncertain attempt
  MUST be refused with `keyring.retry_uncertain` until a person records that attempt's outcome (`answered` or
  `not_billed`).
- **FR-007**: A rate limit MUST never trigger a retry or a key change.
- **FR-008**: Authorizing and revoking a key for retries MUST be person-only actions, recorded with time; agents and
  roles are refused with `keyring.not_permitted`. Authorization is offered through the studio CLI keys commands.
- **FR-009**: A ledger without retry fields (written before this feature) MUST behave exactly as today: no retry, the
  existing announced rollover, the existing tests unchanged.
- **FR-010**: Entries hold labels, hashes, codes and times only: never key text, prompts, responses or account e-mail.
  Tests use mock providers and planted ledgers only and make zero outbound connections.
- **FR-011**: Every retry and every stop MUST be announced through the existing key-ring notices; there is no silent
  switch and no resend outside the bound.

### Key Entities

- **Retry authorization**: key label, authorized at, by (person); revoked at when revoked.
- **Cell attempt entry**: cell id, attempt number, key label, request content hash, outcome, time, mock flag.
- **Confirmed credit rejection**: provider credit refusal with an error status and no tokens used.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the mock run, a confirmed credit rejection on an authorized next key yields exactly one retry with an
  identical content hash, and two separate entries, in 100% of runs.
- **SC-002**: In every planted case with an unauthorized or ineligible next key, 0 retries are sent.
- **SC-003**: In every planted ambiguous case (disconnect, timeout, overload) 0 retries and 0 key changes happen and the
  planted replay is refused; after a rate limit 0 retries and 0 key changes happen.
- **SC-004**: No cell ever exceeds the attempt bound across 100 planted runs (seeded mixes of credit rejections and
  answers over 1 to 5 keys with 0 to 4 authorized).
- **SC-005**: All existing key-ring tests pass unchanged on ledgers without the new fields.

## Traceability

- "Mock confirmed credit rejection before processing" → User Story 1, FR-001, SC-001.
- "Rotate only to explicitly authorized eligible key" → User Story 2, FR-002, FR-008, SC-002.
- "Same cell, bounded retry" → FR-003, FR-004, SC-004. "Separate ledger entry" → FR-005.
- "Plant replay after ambiguous disconnect" → User Story 3, FR-006, FR-007, SC-003. Old route → FR-009, SC-005.

## Assumptions

- "Before processing" is read as the provider's confirmation that it billed nothing: a credit refusal with an error
  status and no reported usage, the case the key ring already releases instead of charging.
- The cell id is supplied by the caller (a lane driver or the factory) and is opaque to the key ring.
- Per-lane key mapping (owner 2026-12-10, "7A per-lane keys") is expressed by which keys the operator authorizes for the
  lane's ring; lanes with separate rings stay separate.
- The keys panel in the studio window showing authorizations and attempt entries is a GUI split for the studio window slot.
