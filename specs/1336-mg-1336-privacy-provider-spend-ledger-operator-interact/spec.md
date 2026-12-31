# Feature Specification: Operator spend reconciliation of a paid run (MG-1336)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1336-mg-1336-privacy-provider-spend-ledger-operator-interact`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1336 (ledger source CAP-0050; units R-IDEA-11807, R-IDEA-7047, R-IDEA-44234, R-IDEA-7214; actor operator;
artifact spend ledger; interact), started under owner decisions 311 and 323. The ledger acceptance has four items and no
AC numbers or test names; they are numbered here in ledger order. AC-1: compare billing for cache hits, cache writes and
batch discounts against an independent price fixture and calculate bookings under a registered accounting policy;
planted failure: a discounted bill conflated with an uncached booking. AC-2: with known billed usage plus an unresolved
accepted dispatch, reconcile the provider total, the booking and the held difference by request; planted failure: an
unresolved booking counted as billed. AC-3: an unanswered request and a confirmed billed request appear separately, and a
replay changes neither total; planted failure: absent usage displayed as zero. AC-4: compare synthetic per-lane
dispatch and refusal sets with an independent manifest and the billed and held subtotals; planted failure: an omitted
lane with a balanced grand total.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How exact must the provider total and the billed total agree, given that a provider page may show only cents? → A:
  The provider-total file states its unit (`unit_micros`, 1 or 10000); the lane's billed total is rounded half up to that
  unit and must then be equal; any other difference is a mismatch. No other tolerance exists.
- Q: Which accounting-policy choices are allowed, and how is "registered" checked? → A: Cached requests are booked at
  `billed_rates` or `uncached`; batch requests `discounted` or `undiscounted`; unanswered requests are always held at
  their worst case. The command takes the policy's SHA-256 from the run registration (`--policy-sha256`) and refuses a
  policy file with another hash (`spend.policy_unregistered`).
- Q: How is each planted failure tested when the product reconciler is correct? → A: The check program holds an
  independent answer key and five planted faulty reconcilers (conflation, unresolved-as-billed, absent-as-zero,
  omitted-lane, difference-not-rounded) in test code only; each planted output must be caught by the answer-key comparison, and the product
  report must match the answer key exactly.
- Q: Which ledger settlements map to which state? → A: `charged` with reported usage → `billed`; dispatched with no
  settlement, or last settled `uncertain` → `unanswered`; `rate_limited` or `spend_refused` → `refused` (booked 0);
  reserved, never dispatched, or `not_sent` → `released`. An `uncertain` line followed by a final settlement counts only
  the final one.
- Q: Where does the independent manifest come from? → A: The operator or lane driver writes it
  (`mg.spend_lane_manifest/1`) from its own attempt records; the reconcile command never derives it from the spend
  ledger, so the two sources stay independent. Tests use synthetic manifests.

### Session 2026-12-23

- Q: Which requirements does the Traceability list owe for exit codes, input hashes, the policy and the settlement map?
  → A: The independent reader's repair (reader aa4d, requirements.md R13): a Traceability line maps them to FR-011,
  FR-012, FR-016 and FR-017 and to the planted fixtures of US1-US4 and the other-hash policy Edge Case.
- Q: Which choices did the implementation make where this spec was silent? → A: Reversible defaults of the build
  agent, recorded here: two more finding codes, `spend.duplicate_request` (one request name on more than one ledger
  request) and `spend.usage_unsettled` (an unanswered or refused request with reported usage); report fields
  `reserved_remainder_micros`, `unnamed`, `policy`, `provider_read_utc` and `unit_micros`; a usage row whose lane differs
  from the ledger pot is refused `spend_reconcile.usage_invalid`; in the tariff only `batch_tier` may carry a factor
  other than 1/1; the mismatch exit (5) carries the code `spend_reconcile.mismatch`.

## Who does what

- **Operator-run, never done by an agent**: running a paid lane, and reading the provider's own usage or billing page
  and typing its totals into the provider-total file. The tool never fetches anything; an agent never runs a paid lane
  and never contacts a provider for this feature.
- **Agent-doable (this feature)**: an offline read-only reconciliation command over files the operator already has, and
  its checks on planted, synthetic inputs only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cached and batch calls are billed and booked by stated rules (Priority: P1)

After a paid lane that used prompt caching or the batch route, the operator runs the reconciliation over the lane's spend
ledger, the provider-reported usage per request, a dated tariff and the registered accounting policy of the run. For
every request the report shows three separate amounts: what the provider bills for the reported usage (cache reads,
cache writes and batch discounts at the tariff's rates), what the spend ledger booked, and what the request would have
cost with nothing cached and no discount (the uncached-equivalent). Whether the booking should equal the bill or the
uncached amount is decided by the accounting policy, never guessed.

**Why this priority**: AC-1; a paid study that caches or batches cannot be reconciled when a discounted bill and an
uncached booking are compared as if they were the same number.

**Independent Test**: planted requests (one cache write, one cache read, one batch, one plain) whose expected billed,
booked and uncached-equivalent amounts are computed by the test from its own price fixture (the answer key); every
report cell must match it.

**Acceptance Scenarios**:

1. **Given** a cached request with 1,000 cache-write and 4,000 cache-read input tokens, **When** it is reconciled,
   **Then** its billed amount uses the cache-write and cache-read rates of the tariff, its uncached-equivalent uses the
   plain input rate for all 5,000 tokens, and both match the answer key to the micro-USD.
2. **Given** a batch request and a policy that books batch requests at the discounted rate, **When** the booking equals
   the discounted bill, **Then** the request reconciles; **When** the booking equals the undiscounted amount instead,
   **Then** the report names a policy mismatch for that request.
3. **Given** the planted reconciler that compares the discounted bill with the uncached booking and calls them equal,
   **When** its output is compared with the answer key, **Then** the check fails and names the conflated request.

---

### User Story 2 - Provider total, booking and held difference per request (Priority: P1)

The operator compares the provider's total for a lane with the spend ledger. The report lists, per request, the billed
amount (from reported usage), the booked amount and the held amount (a dispatched request whose outcome is unresolved
stays held at its worst case and is never counted as billed). The lane line shows the provider total the operator typed
in, the sum of billed amounts, the difference between them, and the held total that explains a booking above the bill.

**Why this priority**: AC-2; an unresolved booking counted as billed makes the ledger look reconciled while a worst case
is still outstanding.

**Independent Test**: planted lane with two billed requests and one accepted-but-unresolved dispatch; expected values
from the answer key.

**Acceptance Scenarios**:

1. **Given** two billed requests and one unresolved dispatch, **When** reconciled against a provider total equal to the
   two bills, **Then** the lane reconciles, billed equals the provider total, and the unresolved request appears only as
   held with its worst case.
2. **Given** the same lane and a provider total that differs from the sum of bills, **When** reconciled, **Then** the
   report states the signed difference and exits with a mismatch.
3. **Given** the planted reconciler that adds the unresolved booking to billed, **When** compared with the answer key,
   **Then** the check fails and names the request.

---

### User Story 3 - Unanswered and billed requests stay apart, and a replay adds nothing (Priority: P1)

A request that was sent but never answered (no reported usage) is listed as unanswered with its booked worst case and an
absent billed amount, never as a zero bill. A confirmed billed request is listed with its bill. Reconciling again, or
after the operator replays recorded answers of the run (which sends nothing), gives the same totals.

**Why this priority**: AC-3; an absent usage shown as zero under-reports spend and hides a held worst case.

**Independent Test**: planted lane with one unanswered and one billed request, reconciled twice and again after a planted
replay of the run; the three reports carry the same totals.

**Acceptance Scenarios**:

1. **Given** one unanswered and one billed request, **When** reconciled, **Then** the unanswered request has an absent
   billed amount (shown as absent, not 0) and its booked worst case, and the billed total counts only the billed request.
2. **Given** the same inputs, **When** reconciled twice, **Then** the two reports are byte-identical.
3. **Given** the manifest lists replayed requests (served from recorded answers, never dispatched), **When** reconciled,
   **Then** replayed requests add nothing to billed, booked or held, and the totals equal those without the replay.
4. **Given** the planted reconciler that shows absent usage as 0, **When** compared with the answer key, **Then** the
   check fails and names the request.

---

### User Story 4 - Every lane is checked against an independent manifest (Priority: P2)

Several lanes spend in one run. For each lane the report compares the set of dispatched requests and the set of refused
requests in the spend ledger with the lane's independent manifest (written by the lane driver from its own attempt
ledger), and gives billed and held subtotals per lane. A lane present in the manifest but missing from the ledger, or the
reverse, is a mismatch even when the grand total balances.

**Why this priority**: AC-4; refusals must be audited across every lane, not only the first, and a grand total can
balance with a whole lane missing.

**Independent Test**: three synthetic lanes, one with a credit refusal; the answer key holds each lane's sets and
subtotals.

**Acceptance Scenarios**:

1. **Given** three lanes whose ledger sets equal the manifest, **When** reconciled, **Then** each lane reconciles and the
   report lists its dispatched and refused counts and billed and held subtotals.
2. **Given** a lane whose refused request is missing from the ledger, **When** reconciled, **Then** that lane is a
   mismatch naming the request.
3. **Given** the planted reconciler that omits one lane and still balances the grand total, **When** compared with the
   answer key, **Then** the check fails and names the omitted lane.

### Edge Cases

- A request in the usage file but never dispatched in the ledger: reported as `not_dispatched`; counted in no total.
- A dispatched request with partial usage (some usage columns absent): refused as damaged input; nothing is guessed.
- A usage class, tier or fee the tariff does not price: the request's bill is unknown, the lane is a mismatch naming it,
  and the bill is never taken as 0.
- A provider total missing for a lane in the ledger: that lane is reported unreconciled (`provider_total_missing`).
- A lane in the provider-total file but in neither the ledger nor the manifest: mismatch (`unknown_lane`).
- A refused request (provider refused before billing, booked at 0): listed as refused, billed absent, booked 0.
- A request settled uncertain and then finally settled: counted by its final settlement only.
- Quarantined (damaged) ledger lines: the count is reported and the reconciliation exits as a mismatch.
- An accounting policy whose hash differs from `--policy-sha256`: refused with `spend.policy_unregistered`.
- Any path containing `holdout`, `bin-root`, `freeze` or `reserve-build`: refused before any file is opened.
- `--out` is one of the inputs, or the hidden file `.<name>.tmp` that the report is written through is one: refused, and
  every input keeps its bytes. A copy of an input under that name is refused as well. An older report under that name is no input and is replaced.
- `--out` is a folder, or a file that another program has locked: exit 3, and it stays as it was.
- Amount arithmetic overflow: refused, naming the request.
- Block reservations (MG-1150): a block is not a request; requests dispatched inside a block are reconciled like own
  requests, and a block's unspent remainder counts in no billed, booked-for-request or held total (it is listed as the
  lane's reserved remainder).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command `mg_evidence spend-reconcile` MUST read, offline and read-only, a lane spend ledger
  (`mg.budget_journal/1`), a provider-reported usage file (the MG-1153 usage columns), a dated tariff, the run's
  registered accounting policy, the operator's provider-total file and an independent lane manifest, and write one
  report; it MUST NOT write any other file, change any input, contact any provider or open a network connection. An
  `--out` that is one of the six inputs MUST be refused before anything is written (exit 7,
  `spend_reconcile.out_is_input`), also when another spelling or a link names the file, and when the system can't tell
  whether the two are the same file. A file under `--out` that holds the same bytes as an input MUST be refused too. This
  is on purpose, although a mere copy could be replaced without harm: through a network share the system can call one file
  two, and then only its bytes show it. A report never has the bytes of an input. An `--out` that can't be written, such
  as a folder or a file that another program has locked, MUST end with exit 3 (`evidence.io.write`) and stay as it was.
- **FR-002**: For every dispatched request with reported usage, the billed amount MUST be computed in integer micro-USD
  from the tariff's separate rates for input, cache read, cache write (5-minute and 1-hour) and output, the batch
  discount when the request's batch tier is priced as discounted, and priced fees: each class is rounded up to the next
  micro-USD, the batch discount factor is applied once to the sum of the classes and rounded up, and fees are added
  after the discount.
- **FR-003**: For the same request the uncached-equivalent MUST count every input-side token at the plain input rate
  and output at the output rate, plus priced fees, with no discount (the B_ue of MG-1153); it MUST be reported apart
  from the billed amount.
- **FR-004**: The expected booking of a request MUST follow the registered accounting policy (cached requests booked at
  the billed cache rates or at the uncached-equivalent; batch requests booked discounted or undiscounted; unanswered
  requests held at their worst case). For a request that is both cached and batched, the cached choice picks the base
  (billed cache rates or uncached-equivalent) and the batch choice then applies or omits the batch factor to that base.
  A booked amount that differs from the expected booking MUST be reported as `spend.policy_mismatch` naming the
  request.
- **FR-005**: Each request MUST be classified into exactly one state: `billed` (settled charged; when its usage row is
  absent its billed amount stays absent and the lane is a mismatch with `spend.usage_missing`), `unanswered`
  (dispatched, no usage, unresolved or settled uncertain), `refused` (refused before billing, booked 0), `released`
  (reserved, never dispatched), `replayed` (listed as replayed in the manifest) or `not_dispatched` (usage without a
  dispatch).
- **FR-006**: An unanswered request MUST carry an absent billed amount (never 0) and its held worst case; only billed
  requests MUST count in the billed total; held amounts MUST count only in the held total.
- **FR-007**: Per lane the report MUST give the provider total as typed by the operator, the billed total, their signed
  difference, the booked total and the held total; the billed total MUST be rounded half up to the provider-total
  file's `unit_micros` before comparing, and any remaining difference MUST make the lane a mismatch. The lane's booked
  total counts the requests that the report lists and those it only counts as `unnamed`. Opening amounts and corrections that belong to no listed request are
  not in it, and the report doesn't show them: such a lane's booked total is lower than the ledger's own read-out.
  Showing them is planned under an id of its own (see Assumptions).
- **FR-008**: Per lane the dispatched and refused request sets of the ledger MUST be compared with the manifest's sets;
  any request in one and not the other, and any lane present in one source and not another, MUST make the run a
  mismatch, whatever the grand total.
- **FR-009**: Replayed requests MUST add nothing to any total; a replayed request that has a dispatch in the ledger MUST
  be reported as `spend.replay_dispatched`.
- **FR-010**: The report MUST be canonical and deterministic: the same inputs give byte-identical reports.
- **FR-011**: Exit codes follow the MG-1023 table: 0 reconciled, 5 mismatch (report written, every mismatching request
  and lane named), 7 input refused (no report), 2 usage, 3 io.
- **FR-012**: Each input file's SHA-256, the tariff date and the policy hash MUST be recorded in the report.
- **FR-013**: The report MUST hold request ids, lane names, counts, amounts and codes only: no prompt, answer, key,
  credential, account e-mail or path.
- **FR-014**: A spend ledger written before this feature MUST be read unchanged (the journal format is not changed),
  and the existing journal read-out used by lanes and the preflight MUST keep its results and behaviour; a request
  without a name in the ledger is counted only in lane sums and reported as `unnamed`.
- **FR-016**: The command MUST refuse an accounting policy whose SHA-256 differs from `--policy-sha256`
  (`spend.policy_unregistered`); allowed policy values are `billed_rates`/`uncached` for cached requests and
  `discounted`/`undiscounted` for batch requests; unanswered requests are always held at their worst case.
- **FR-017**: Ledger settlements MUST map to states as stated in Clarifications (charged → billed; open or last
  uncertain → unanswered; rate_limited or spend_refused → refused; never dispatched or not_sent → released).
- **FR-015**: The command MUST never reserve, send, resend, retry or switch provider or key; it only reads records of
  sends that already happened (reservation before send, no resend and no silent switch stay with the lane driver).

### Key Entities

- **Spend ledger**: the append-only `mg.budget_journal/1` of a run; one pot per lane; per request its reservation,
  dispatch and settlement.
- **Usage file**: one row per request with provider-reported usage per class, tiers and fees; `-` means not reported.
- **Tariff**: dated per-class rates in micro-USD per million tokens, batch discount, fee prices.
- **Accounting policy**: the registered rule for booking cached, batch and unanswered requests, identified by its hash.
- **Provider-total file**: per lane, the total the operator read from the provider's own page, with its date.
- **Lane manifest**: per lane, the dispatched, refused and replayed request ids written independently by the driver.
- **Reconciliation report**: per request, per lane and run totals, states, differences and findings.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every planted fixture, 100% of report cells (billed, booked, uncached-equivalent, held, states,
  subtotals) equal the answer key computed independently by the test, and the report holds the SHA-256 of each input,
  the tariff date and the policy hash (FR-012), and no prompt, answer, key, credential, e-mail address or path (FR-013).
- **SC-002**: Each of the five planted faulty reconcilers is caught by its check (5 of 5) and the failing request or lane
  is named.
- **SC-003**: Reconciling the same inputs twice, and after a planted replay, gives identical totals in 100% of runs.
- **SC-004**: The checks contact no provider, make no network connection and cost 0 USD.

## Traceability

- AC-1 → User Story 1, FR-002..FR-004, SC-001, SC-002. AC-2 → User Story 2, FR-005..FR-007. AC-3 → User Story 3,
  FR-005, FR-006, FR-009, FR-010, SC-003. AC-4 → User Story 4, FR-008. Safety and old route → FR-001, FR-013..FR-015,
  SC-004.
- Exit codes, input hashes, policy registration and the settlement map → FR-011, FR-012, FR-016, FR-017, checked by
  the planted fixtures of US1-US4 (every report records the input SHA-256s, tariff date and policy hash) and the Edge
  Case of a policy with another hash.

## Assumptions

- Smallest testable reading of the ledger text: "the provider total" is a per-lane amount the operator types in from the
  provider's own page; the tool never reads that page.
- The lane is the spend ledger's pot name; the manifest uses the same names.
- "Replay" means serving recorded answers by request hash (MG-1127), which sends and books nothing.
- The MG-1153 usage file and the `mg.budget_journal/1` format are reused unchanged.
- The studio window has no part in this feature.
- Planned under ids of their own, not part of this feature: opening amounts and corrections shown per lane; a request
  sent inside a block listed by its record id; the lane's bill summed exactly and rounded once, with the rule named in the
  report; and no lane called reconciled while the ledger has a damaged line.
