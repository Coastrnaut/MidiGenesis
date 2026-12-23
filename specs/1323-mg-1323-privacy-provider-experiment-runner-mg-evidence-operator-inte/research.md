# Research: MG-1323

## R1 Inputs and refusals
- Decision: reuse MG-1351's `readWire` (dispatch/result pairs: `ok`, `failure_code`, `failure_kind`,
  `failed_before_sending`, `utc`; tests/tools/real_validation.cpp:1208-1290 writes them) and `readFeed`
  (`mg.evidence.status_feed/1`), with its exit codes and codes (`evidence.outage.damaged`, `.providers`, `.feed`,
  `.feed_provider`, `refusedPath`).
- Rationale: one reader means the view and the verdict see the same sequence; FR-001.
- Alternatives: the stage attempt ledger (tools/evidence/attempt_ledger.h) has `failed`/`rate_limit` statuses but no
  failure kind (rejected, as MG-1351 R1).

## R2 Attribution precedence (one per failure)
- Decision, in order, first match wins:
  1. failed before sending → `unrelated` / `not_sent`;
  2. kind not provider-side (anything but overloaded, server_error, timeout, network; e.g. `rate_limited`,
     `invalid_request`, `authentication`, `refusal`, `spend_limit`) → `unrelated` / `kind:<kind>`;
  3. a confirmed incident's span (inclusive; null end = open) covers the time → `incident` / incident id (an open
     confirmed incident covers later times even when the feed was saved earlier: the feed said it was ongoing);
  4. an unconfirmed incident covers it → `ambiguous` / `unconfirmed:<id>`;
  5. no feed → `ambiguous` / `no_feed`;
  6. feed saved strictly before the failure → `ambiguous` / `feed_older`;
  7. otherwise → `unrelated` / `no_incident` (still counted by the shared rule).
- `counted` on a row = provider-side, sent (the shared rule's counting set, MG-1351 R2).
- Rationale: FR-003/FR-004 put the kind rules first, so no feed can turn a 429 into an incident (US2).

## R3 Agreement check (exit 5, `evidence.outage.disagree`)
- status_incident verdict: its incident must be the attribution of the latest counted row.
- consecutive_failures verdict: no answered request (by position in the full sent sequence) lies between the last three counted rows.
- no outage verdict: the latest counted row must not be attributed `incident`, and no three counted rows in a row.
- Rationale: US3; never fires with a correct rule, but catches drift if MG-1351's rule or this view changes.

## R4 The planted fault "outage inferred from one 429"
- Decision: two planted lanes: (a) one `rate_limited` result (http 429) and nothing else, no feed; (b) the same 429 at a
  time inside a confirmed open incident. Both must give `no_outage`, consecutive 0, the row `unrelated`/
  `kind:rate_limited`, and in (b) the incident listed with an empty `covers` list.
