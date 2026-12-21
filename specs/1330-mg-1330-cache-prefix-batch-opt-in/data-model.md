# Data Model: MG-1330

- **Settings**: `cachePrompts` (stored as `providers/claude/cachePrompts`) and `batchOptIn` (`providers/claude/batchOptIn`);
  yes/no, absent or unreadable = no.
- **Prices**: cache-write and cache-read price per million tokens beside the input and output price; blank = unknown.
- **BatchItem**: name (1 to 64 letters, digits, `-`, `_`; unique in the batch) and one request.
- **BatchConditions**, read fresh at the offer and at the send: opt-in, consent recorded, limits, spent totals,
  uncached-equivalent booked so far.
- **BatchOffer**: allowed or refusal code and message; number of requests; input and output tokens; worst-case cost;
  uncached-equivalent amount added; allowance left (absent without a cost limit); one fingerprint per request; accepted;
  used.
- **BatchRecord**: schema `mg.ai.batch/1`; state; the provider's batch name ("" before acceptance); per request its name
  and fingerprint. Never request or reply text.
- **States**: saved -> submitted | refused | uncertain; submitted -> finished | cancelled. The last four never lead to a
  new submission.
- **UncachedEquivalent**: amount, currency, notCounted (requests without a known price).
