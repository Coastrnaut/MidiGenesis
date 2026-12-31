# Feature Specification: What the operator sees of spend (MG-1338)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1338-mg-1338-privacy-provider-spend-ledger-operator-present`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1338 (ledger source CAP-0052; actor operator; artifact spend ledger; present), started under owner
decisions 311 and 323. Ledger acceptance (named tests given by the ledger):
AC-1 `backlog.cap_0052.ac01_show_cost_accepted_output`: every cost cell matches the answer key; a mock run costs 0 USD
(planted failure: the cost report step skipped). AC-2 `backlog.cap_0052.ac02_show_cost_valid_output`: cost per attempted
and per accepted song shown with a latency distribution (planted failure: cost divided by attempts only, local compute
left out). AC-3 `backlog.cap_0052.ac03_show_duplicate_role_budget_configura`: a duplicate role budget configuration is
reported as a duplicate-state diagnostic in the budget view (planted failure: the step skipped). AC-4
`backlog.cap_0052.ac04_show_share_ring_reservation_separate`: each held reservation listed with request id, date and
resolution, for the share and the key ring apart (planted failure: only an aggregate held amount). AC-5
`backlog.cap_0052.ac05_show_cost_accepted_output` (rule-8 extension of the passed MG-677): every cost cell matches the
answer key; unknown costs are marked as upper bounds (planted failure: the cost report step skipped). The ledger notes
say "Corrected AC text pending"; this spec takes the smallest testable reading of each AC and says so.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does the duplicate role diagnostic appear, and does it change the exit status of the budget view? → A: As a
  `diagnostics` list on each session of the view (code, roles, folded key); the exit status stays success, because the
  view is read-only and the budgets are still valid rows.
- Q: How are the latency percentiles computed? → A: Nearest rank on whole seconds (the value at position
  ceil(p/100 x n) of the sorted list); with no measured value the distribution is empty with count 0.
- Q: Where does the per-song cost view live? → A: In its own read-only factory command beside MG-1376's
  `factory accepted-cost`, reading MG-1376's report and the attempt records' start and end times; it adds no pricing.
- Q: Which held share requests count as the key ring's? → A: Those whose dispatch line names the cloud provider while
  the share runs on the key-ring route; the ring's reserved amount per key minus the sum of those held amounts is
  `unattributed_micros` (never negative: a negative difference is reported as `overattributed_micros`).
- Q: How is the date of a held reservation written? → A: The UTC time the dispatch line recorded, as written; a line
  without one shows `missing` (old route).

### Session 2026-12-31 (before the build; agent's defaults, reversible)

- Q: Which of the two MG-3080 checks belongs to which name? → A: AC-1 runs the check with the five planted audits, because it holds the mock
  run at 0 USD. AC-5 runs the check through the shipped program, because its audit holds the unknown costs with their upper bounds. (The
  first version had them the other way round; the shipped-program check holds no mock run.)
- Q: How is a held request attributed to a key? → A: By the key that its dispatch line names, with the amount that this line gives for
  the key (MG-5239 writes both). A line from before, without a key, counts with its held amount and without a key. The comparison is
  made per key, so that a surplus on one key never hides a gap on another.
- Q: What if the journal has settled a request but the reconcile step can't book it? → A: The next step says that there is nothing to do,
  instead of naming a step that would refuse.
- Q: What if a role looks like a key? → A: The view shows "(not shown)" in its place.
- AC-2 is built as MG-4019, with the test that the ledger names. The journal reader of MG-1336 is on main, so AC-4 is built here.

## Already built

- AC-1 and AC-5 are met on main by MG-3080 (specs/3080-mg-3080-bundled-rr19-0014): the cost block of `studio audit
  export` (the MG-677 export) gives every call a basis (known, upper bound, unbounded), a mock call costs 0 USD, an
  unpriced call is an upper bound only with the person's reservation ceiling, and the cost per approval is undefined at
  zero approvals. Code: include/midigenesis/ai/audit_cost.h, src/ai/consent/audit_cost.cpp, the export in
  src/cli/studio/studio_audit.cpp. Tests: `backlog.rr19_0014.ac01` (tests/core/CMakeLists.txt:2528, sub-case `ac1`,
  answer key per cell) and `backlog.rr19_0014.ac01_host` (tests/cli/CMakeLists.txt:1477, the shipped studio host
  exporting the MG-677 mock audit). This feature adds no new scope for them: it registers the ledger's two names on those
  checks.

## Who does what

- **Operator-run, never done by an agent**: reading these views on real paid-run folders, real budgets and the real
  key-ring ledger; deciding how a held reservation is resolved.
- **Agent-doable (this feature)**: the views and their checks on planted folders, planted ledgers and mock runs only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Honest cost cells in the audit export (Priority: P1)

The operator exports a session audit and reads each call's cost cell: known, upper bound or unbounded; a mock session
costs 0 USD.

**Why this priority**: AC-1, AC-5; already built, so the work is to bind the ledger's names to the existing checks.

**Independent Test**: the existing MG-3080 checks, run under the ledger names.

**Acceptance Scenarios**:

1. **Given** five planted audits, one of them a mock run, **When** reviewed, **Then** every cell equals the answer key and the
   mock run costs 0 USD (AC-1).
2. **Given** a planted audit with known and unknown costs, **When** exported by the shipped host, **Then** every cell equals the
   answer key and an unknown cost appears only as an upper bound or as unbounded, never as a number (AC-5).

---

### User Story 2 - Duplicate role budgets are named (Priority: P1)

The operator lists the song's budgets. When two role budgets of one session differ only in letter case or surrounding
spaces (for example `lead_composer` and `Lead_Composer `), the view reports a duplicate-state diagnostic naming the
session and both roles, instead of showing two independent budgets.

**Why this priority**: AC-3; such a pair is two limits for what the person means as one role, so a request can be
checked against the wrong one.

**Independent Test**: a planted song with a duplicate pair and one without; the budget view's diagnostics match.

**Acceptance Scenarios**:

1. **Given** a session with role budgets `lead_composer` and `Lead_Composer`, **When** the budgets are listed,
   **Then** the session carries one diagnostic `studio.budget.duplicate_role` naming both roles.
2. **Given** a session whose role budgets all differ after folding case and trimming spaces, **When** listed,
   **Then** it carries no diagnostic.
3. **Given** the planted view that skips the check, **When** compared with the answer key, **Then** the test fails.

---

### User Story 3 - Held reservations listed one by one (Priority: P2)

The operator prints the spend totals. For each share and, apart from it, for the key ring, the view lists every
reservation still held: request id, date, amount held and how it can be resolved. Amounts the ring holds that no listed
request explains are shown as unattributed, not hidden.

**Why this priority**: AC-4; an aggregate held amount cannot be checked or resolved.

**Independent Test**: planted share spend files and a planted ring ledger with held, settled and unattributed amounts.

**Acceptance Scenarios**:

1. **Given** a share spend file with two dispatched requests without a result and one with a result, **When** the
   totals are printed, **Then** the share lists exactly the two held requests with id, date, held amount and resolution.
2. **Given** a ring ledger whose reserved amount on a key is larger than the held requests routed through the ring,
   **When** printed, **Then** the ring part shows its reserved amount per key, the requests it can attribute, and the
   rest as unattributed with its amount.
3. **Given** the planted view that prints only the aggregate, **When** compared with the answer key, **Then** the test
   fails.

---

### User Story 4 - Cost per attempted and per accepted song (Priority: P3, proposed split)

After a song factory run the operator reads, per song and for the run: cost per attempted song and per accepted song,
the latency distribution of attempts and songs, and local compute (attempts run as a process on this machine) kept in
every count.

**Why this priority**: AC-2; dividing by attempts only or dropping zero-USD attempts flatters the figure.

**Independent Test**: a planted run folder with four attempts, two accepted songs and one attempt on the local `cli` route.

**Acceptance Scenarios**:

1. **Given** four attempts over three songs, two songs accepted, one attempt on the local `cli` route, **When** the view
   is read, **Then** cost per attempted song is total over 3, cost per accepted song is total over 2, and the local
   attempt counts in both with its cost and its wall time.
2. **Given** attempts with known start and end times, **When** read, **Then** the latency distribution (minimum,
   median, 90th percentile, maximum, count) of attempts and of accepted songs matches the answer key.
3. **Given** the planted view that divides by attempts only or drops the local attempt, **When** compared, **Then**
   the test fails.

### Edge Cases

- A run with no accepted song: cost per accepted song is undefined with the reason "no accepted songs", never 0.
- An attempt without an end time (still running or crashed): its latency is missing and counted as missing, never 0;
  its cost follows the run's spend rule (worst case when not settled).
- An unknown cost in a song: the song's cost and every total it enters are marked "at least" (the MG-1376 rule).
- A role budget pair that differs only inside the name (e.g. `lead composer` vs `lead_composer`): not a duplicate;
  only letter case and leading or trailing spaces fold.
- A spend file line that cannot be read: counted and named by line number in the view, never silently skipped.
- A held request whose journal already has a settle line: listed as resolvable by the existing reconcile step, not as
  plainly held.
- No key-ring ledger: the ring part says it is unreadable (as today) and the share lists still print.
- A mock run: every amount 0 USD and labelled mock.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The ledger names `backlog.cap_0052.ac01_show_cost_accepted_output` and
  `backlog.cap_0052.ac05_show_cost_accepted_output` MUST run the existing MG-3080 checks (the five planted
  audits with the mock run, and the export through the shipped host) without changing them.
- **FR-002**: The budget view MUST report, per session, a diagnostic `studio.budget.duplicate_role` for every group of
  two or more role budgets whose roles are equal after folding ASCII letter case and trimming leading and trailing
  spaces, naming the session and every role of the group.
- **FR-003**: The diagnostic MUST NOT change, merge or remove any budget; the view stays read-only.
- **FR-004**: The spend totals view MUST list, for each share, every held reservation (a dispatched request without a
  result) with request id, dispatch date (UTC; `missing` when the line has none), held amount in micro-USD, role
  (empty when the line has none) and provider label, and its resolution state.
- **FR-005**: The resolution state MUST be one of `awaiting_result` (the share's journal has the request but no final
  settle line), `journal_settled` (the journal has a final settle line; the existing reconcile step books it) or
  `journal_missing` (the journal cannot be read or has no line for the request); the view names the existing operator step for each and never resolves, resends or switches anything
  itself.
- **FR-006**: The view MUST show the key ring's reserved amount per key apart from the shares, list the held share
  requests it can attribute to the ring (those dispatched to the cloud provider through the ring), and show the rest as
  `unattributed_micros`, never folding it into a share.
- **FR-007**: A per-song cost view MUST give cost per attempted song (total over songs with at least one attempt) and
  per accepted song (total over accepted songs), each with its denominator, and the latency distribution (count,
  minimum, median, 90th percentile, maximum, in whole seconds) of attempts and of accepted songs.
- **FR-008**: Attempts of every route (`api`, `cli`, `mock`), local compute included, MUST stay in every count,
  denominator and latency figure, with a per-route row (attempts, cost, wall seconds).
- **FR-009**: Held amounts in the spend totals view MUST be whole micro-USD (the driver's existing round-up of the
  dispatch line's worst case), formatted as USD in text; the per-song view MUST show MG-1376's own cost figures
  unchanged (no second pricing); unknown costs are marked "at least" or "upper bound", never shown as exact.
- **FR-010**: The views MUST hold labels, ids, dates, counts and amounts only: no prompt, answer, key, credential,
  e-mail or path.
- **FR-011**: The views MUST NOT contact any provider, reserve, send, resend or switch a provider or key; reservation
  before send is untouched; they MUST NOT write the song store, a spend file, a journal, the key-ring ledger or a run
  folder.
- **FR-012**: Outputs without the new data (older spend files without dates, run folders without end times) MUST be
  read by the old route: the missing field is shown as missing, and the existing totals stay as they are.
- **FR-013**: The duplicate diagnostic and the held lists MUST leave the exit statuses of the budget view and of the
  spend totals view unchanged; latency percentiles
  MUST use the nearest-rank rule on whole seconds; a ring/share attribution difference below zero MUST be reported as
  `overattributed_micros`, never hidden.

### Key Entities

- **Duplicate role diagnostic**: session label, the folded role key, the roles of the group.
- **Held reservation**: request id, date, held micro-USD, role, provider, resolution state, owner (share or ring).
- **Song cost row**: song, attempts, accepted flag, cost, latency per attempt and per song, route labels.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every planted case (duplicate pair, held reservations, song costs) matches its answer key in 100% of
  fields.
- **SC-002**: Each of the five planted failures (cost step skipped twice, duplicate check skipped, aggregate-only held
  amount, attempts-only division without local compute) is caught (5 of 5; 4 of 4 in part 1, the fifth with the AC-2 split).
- **SC-003**: The two already-built checks pass under the ledger names with no change to their code.
- **SC-004**: The checks contact no provider and cost 0 USD.

## Traceability

- AC-1 → US1, FR-001. AC-5 → US1, FR-001. AC-3 → US2, FR-002, FR-003. AC-4 → US3, FR-004..FR-006. AC-2 → US4,
  FR-007, FR-008. Shared rules → FR-009..FR-013.

## Assumptions

- "Accepted output" in AC-1/AC-5 is MG-3080's approval (an accepted score in the audit); "show" is the audit export.
- "Song" in AC-2 is a song factory cell; "accepted" follows MG-1376 (a delivered cell, or a picked one with picks);
  the costs come from MG-1376's accepted-cost report, so this feature adds no second pricing.
- "Local compute" is the smallest testable reading: attempts whose work runs as a process on this machine (factory
  route `cli`, the headless CLI, and `mock`), as opposed to route `api`; they are kept in every count with their wall
  time and with whatever cost MG-1376 gives them (a CLI attempt's USD-equivalent, a mock's 0); there is no separate
  compute price.
- "Share" and "ring" are the paid-run driver's spend shares and the MG-871 key ring; "snapshot" is the driver's spend
  totals view.
- AC-4's resolution states read the share's journal through MG-1336's journal reader, so AC-4 is built after MG-1336 is
  on main; AC-2 reads MG-1376's report, so the proposed AC-2 split is built after MG-1376 is on main. Neither view is
  built with a stand-in.
- The studio window has no part in this feature.
