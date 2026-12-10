# Feature Specification: Share cap, durable reserve, no resend, deadlines, truncation

**Feature Branch**: `round8/mg-1078-1101-paidroute` (group G18; spec folder `specs/1079-mg-1079-share-cap-durable-reserve`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1079 (Round 8, handle F39-B, group G18, wave 4, start X06: branch only, never on the frozen build).
Master plan section R8F39 and acceptance R8F39-AC02 (budget), R8F39-AC03 (uncertain), R8F39-AC05 (truncation); master
plan note on the cumulative `--cap` confusion; workload item W07 (album-bible 4096 output cap); fold register rows for
MG-1079 (configurable cap, shares and end date per study; the Qt-free budget profile). Predecessor: MG-1078
(authorization record, transport spy, provider pin, exact decimal USD parser). Files: `src/ai/budget.cpp`, `src/ai/key_ring.cpp`,
`src/workspace/provider_budget.cpp`, `src/workspace/provider_pause.cpp`, `src/workspace/provider_audit.cpp`, and the
paid-route parts of `tests/tools/real_validation.*`.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What limit applies when `--allowance-usd` is not given? → A: No run allowance; only the cumulative cap, the share and
  the combined cap apply, and the report shows `allowance_usd` as `none`.
- Q: Through which step does a person approve a retry of an uncertain request in the developer tool? → A: The existing
  `resolve` command with its duplicate-charge acknowledgement; no new retry path is added.
- Q: Is a truncated stage output repaired automatically? → A: No. A truncated reply is refused; a repair is only the
  stage's existing bounded repair request, which needs its own reservation and is counted (album bible: 0 repairs, as today).
- Q: How is the concurrency claim of SC-001 exercised? → A: 100 trials of two threads, each with its own ledger handle
  (file lock or store transaction), plus one trial with two mock processes of the tool.
- Q: Are the five limit-report fields written when no profile and no allowance are given? → A: No; they are added only
  when a profile or `--allowance-usd` is given, so runs without them stay byte-identical (US5-1, SC-005).

## User Scenarios & Testing *(mandatory)*

The users are the operators of paid runs and the owner who sets the money limits. Today the limits are compiled in
(1000 USD combined, research 500, engineering 400, reserve 100, hard stop 2026-12-12 23:59 EST), so the next study (the
400 USD peer-reviewed rerun) cannot run after Dec 13 without a code change; `--cap` is a cumulative limit on the share's
whole spend, which an operator easily reads as "this run may spend up to"; amounts are floating point; and a truncated
album bible is reported as a schema error.

### User Story 1 - A request that does not fit is refused before sending (Priority: P1)

Before every paid request its worst case is reserved durably against every limit that applies (the run's allowance, the
share, the combined cap, the key's cap). When the remaining room is smaller than the worst case the request is refused
before it is sent, and two concurrent runs can never together pass a limit.

**Why this priority**: R8F39-AC02; the core money-safety rule.

**Independent Test**: mock adapter and spy; a ledger with planted spend so that the room is one micro-USD smaller than the
worst case; two processes (or two store handles) reserving at once.

**Acceptance Scenarios**:

1. **Given** remaining share room of W - 1 micro-USD and a request whose worst case is W, **When** preflight runs,
   **Then** the request is refused with `budget.over_share` before sending, the spy counts 0 sends and no reservation
   stays open.
2. **Given** remaining room for exactly one worst case and two concurrent reservations, **When** both try, **Then**
   exactly one succeeds and the other is refused (`budget.over_share`), and the durable total never exceeds the cap.
3. **Given** a reservation written and the process killed before the send, **When** the run restarts, **Then** the
   reservation is recovered as uncertain and stays charged at its worst case.

---

### User Story 2 - Cumulative cap and per-run allowance are separate and named (Priority: P1)

An operator states how much this run may spend (`--allowance-usd`, incremental) separately from the share's cumulative
limit (`--cap`, which limits the share's total spend including earlier runs). Every preflight and result shows both,
with the current share total, so nobody mistakes one for the other.

**Why this priority**: master plan: "model cumulative and incremental limits explicitly and test this confusion".

**Independent Test**: a share ledger with 100 USD already spent; `--cap 2.40` refuses every request with a message that
names the cap as cumulative; `--allowance-usd 2.40` lets the run spend 2.40 USD more and then refuses.

**Acceptance Scenarios**:

1. **Given** share spend 100 USD and `--cap 2.40`, **When** a run starts, **Then** preflight refuses with
   `budget.cap_below_spent` and the message states "cumulative cap 2.400000 USD is below the share's spend 100.000000
   USD".
2. **Given** `--allowance-usd 2.40` and enough share room, **When** requests run, **Then** the run's own reserved plus
   spent amount never exceeds 2.40 USD and the request that would pass it is refused with `budget.over_allowance`.
3. **Given** a run with `--allowance-usd` or a profile, **When** preflight and the result are written, **Then** both show `cap_cumulative_usd`,
   `allowance_usd`, `share_spent_usd`, `run_spent_usd` and `run_reserved_usd` as six-decimal strings.

---

### User Story 3 - Uncertain requests are never resent (Priority: P1)

A request may have reached the provider when its outcome is unknown (timeout after dispatch, crash, broken
connection). It is recorded uncertain, charged at its worst case, and never resent automatically; only a person's
explicit decision can retry it, with a new reservation.

**Why this priority**: R8F39-AC03; the constitution's no-automatic-resend rule.

**Independent Test**: a recorded transport that times out after dispatch; a crash between dispatch and result; resume.

**Acceptance Scenarios**:

1. **Given** a mock transport that times out after the dispatch line, **When** the run recovers, **Then** the request is
   `uncertain`, charged at its worst case, and the spy counts 1 send in total (no resend).
2. **Given** an uncertain request on resume, **When** the run continues, **Then** that request fails with
   `real.uncertain`, the rest proceeds, and no send is made for it.
3. **Given** an uncertain request and the explicit retry decision with acknowledgement, **When** the retry is approved,
   **Then** a new reservation is made and one new send happens; without acknowledgement the retry is refused.

---

### User Story 4 - Deadlines: request and campaign (Priority: P2)

Each request has its own time limit; the run (campaign) has an end time from the budget profile. A request whose
request deadline would end after the campaign end time is refused before sending; at the campaign end time every
dispatch stops.

**Why this priority**: R8F39 "distinct request/operation deadline"; the frozen design hard-codes one end date.

**Independent Test**: an injected clock and a profile end time; requests with deadlines that fit and do not fit.

**Acceptance Scenarios**:

1. **Given** a profile end time T and now = T - 100 s, **When** a request with a 300 s request deadline is prepared,
   **Then** it is refused with `budget.deadline_after_end`, 0 sends.
2. **Given** now = T, **When** any request is prepared, **Then** it is refused with `budget.campaign_ended`.
3. **Given** no profile, **When** the same checks run, **Then** the end time is the compiled hard stop and the
   behaviour is byte-identical to the frozen build.

---

### User Story 5 - Limits come from a budget profile, owner-only shares stay closed (Priority: P2)

A study's money limits (combined cap, shares, end time, opening balance, key labels, its own ledger) are given in a
budget profile file. Without a profile the compiled values apply exactly as today. A share marked owner-only cannot be
used by a flag or by the profile alone; it opens only through an entry in the profile's ledger quoting the owner.

**Why this priority**: fold register MG-1079; needed for the 400 USD study; R8F39 "owner-only data caps", "F39
owner-only cap config change cannot be authorized by study file".

**Independent Test**: 12 mock tests on planted profiles and ledgers (listed in FR-013).

**Acceptance Scenarios**:

1. **Given** no profile, **When** a mock run executes, **Then** its outputs are byte-identical to the same run before
   this feature (except the new preflight fields of US2, which are added only when a profile or `--allowance-usd` is
   given).
2. **Given** a profile with combined cap 400 USD and end 2027-01-31, **When** a request over the configured cap is
   prepared, **Then** it is refused; after the end time every request is refused.
3. **Given** a profile whose share `reserve` is owner-only, **When** a run selects it without an opening entry, **Then**
   it is refused with `budget.owner_only_share`; with an opening entry quoting the owner it is accepted.
4. **Given** a profile, **When** a request is dispatched, **Then** its dispatch line carries `budget_profile_sha256`.

---

### User Story 6 - Truncated output is explicit, never accepted (Priority: P2)

When a reply stops at the output limit (for example the album bible at 4096 tokens), the stage records an explicit
truncation (`ab.truncated` for the album bible, `stage.truncated` for other stages), the cost is charged and tracked, and
an incomplete plan is never accepted, even if the cut text happens to parse.

**Why this priority**: R8F39-AC05 and W07.

**Independent Test**: a mock album-bible reply with stop reason `max_tokens` whose text is cut after a complete inner
object.

**Acceptance Scenarios**:

1. **Given** an album-bible reply with stop reason `max_tokens`, **When** it is checked, **Then** the stage is refused
   with `ab.truncated`, the charge is recorded, and no bible is written.
2. **Given** a truncated reply whose text parses as an `mg.album.bible/1` object, **When** it is checked, **Then** it is
   still refused with `ab.truncated`.
3. **Given** a profile that sets the album-bible output limit, **When** the stage runs, **Then** the request uses that
   limit and its worst case is priced with it; without a profile the limit stays 4096.

### Edge Cases

- A profile file that is malformed, has unknown fields, duplicate keys, a cap that is not a six-decimal USD string, an
  end time not in UTC form, or shares whose sum exceeds the combined cap is refused (`budget.profile_invalid` naming the
  field).
- An allowance larger than the share room: the share room governs; preflight shows both.
- A key whose own cap is smaller than the worst case: the existing announced rollover applies (no change).
- Clock unreadable: every dispatch is refused (fail closed), as today's hard-stop check.
- Amounts: all comparisons in integer micro-USD; doubles are not used for any limit decision.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every paid request MUST reserve its worst case durably (written and flushed before the send) against the
  run allowance, the share, the combined cap and the key cap; the request MUST be refused before sending when any limit
  would be exceeded, with `budget.over_allowance`, `budget.over_share`, `budget.over_combined` or the key ring's
  existing code.
- **FR-002**: Reservation MUST be atomic across processes (one lock or one store write transaction covers check and
  write) so concurrent reservations cannot together exceed a limit.
- **FR-003**: A reservation left open by a crash MUST be recovered as uncertain and stay charged at its worst case.
- **FR-004**: `--cap` MUST be documented, named and reported as cumulative (the share's whole spend); a cap below the
  share's spend MUST refuse with `budget.cap_below_spent`. A new `--allowance-usd` MUST limit this run's own spend
  (reserved + spent).
- **FR-005**: When a budget profile or `--allowance-usd` is given, preflight, `dry-run.json` and `result.json` MUST report `cap_cumulative_usd`, `allowance_usd`,
  `share_spent_usd`, `run_spent_usd` and `run_reserved_usd` as six-decimal USD strings (`allowance_usd` is `none`
  without an allowance); without either, the records are unchanged.
- **FR-006**: All limit comparisons MUST use integer micro-USD; `--cap` and `--allowance-usd` MUST be parsed as decimal
  strings with at most six fraction digits (`usage` exit 2 otherwise).
- **FR-007**: An uncertain request MUST never be resent automatically; a retry MUST need the explicit decision with the
  duplicate-charge acknowledgement (the existing `resolve` command) and a new reservation.
- **FR-008**: Each request MUST have a request deadline (its timeout) and each run a campaign end time; a request whose
  deadline ends after the campaign end MUST be refused (`budget.deadline_after_end`), and at or after the end every
  dispatch MUST be refused (`budget.campaign_ended`).
- **FR-009**: A Qt-free budget profile (`mg.budget_profile/1`) MUST hold `profile_id`, `combined_cap_usd`, `shares`
  (name -> {`cap_usd`, `owner_only`}), `end_utc`, `opening_balance_usd`, `key_labels`, `ledger_name` and optional
  `album_bible_max_tokens`; unknown fields, duplicate keys and inconsistent values MUST be refused
  (`budget.profile_invalid`). Without a profile the compiled constants MUST apply and outputs MUST be byte-identical.
- **FR-010**: An owner-only share MUST open only through an append-only opening entry in the profile's ledger with an
  owner quote and time; no flag and no profile field alone can open it (`budget.owner_only_share`). The owner quote is
  kept only in that ledger entry; dispatch, result and wire lines carry the share name and the profile SHA-256, never the
  quote.
- **FR-011**: With a profile, every dispatch line MUST carry `budget_profile_sha256` (an optional dispatch field listed in
  `docs/guides/privacy-security.md`); without one the dispatch line is unchanged.
- **FR-011a**: The `budget.*` codes MUST name run-, share- and combined-level refusals made by the tool; key-level
  refusals and rollovers keep the key ring's existing `keyring.*` codes unchanged.
- **FR-012**: A reply with stop reason `max_tokens` (or context window exceeded) MUST be recorded as truncated, charged,
  and never accepted as a stage output (`ab.truncated`, `stage.truncated`); the album-bible output limit MUST come from
  the profile when set (default 4096); no automatic repair (a repair is only the stage's existing bounded repair request
  with its own reservation).
- **FR-013**: Tests MUST be mock and offline: (1) room W-1 refused; (2) concurrent reservations; (3) crash after reserve;
  (4) cap below spend; (5) allowance exhausted; (6) uncertain timeout, no resend; (7) resume with uncertain; (8) retry
  needs acknowledgement; (9) deadline after end; (10) campaign ended; (11) no profile byte-identical; (12) profile cap
  and end; (13) owner-only share closed and opened; (14) profile sha on dispatch; (15) truncated album bible, including
  a parsable cut; (16) profile album limit; (17) malformed profiles.

### Key Entities

- **Budget profile (`mg.budget_profile/1`)**: one study's money and time limits; its SHA-256 identifies it.
- **Reservation**: one request's worst case held against each limit until settled or recovered as uncertain.
- **Share opening entry**: an append-only ledger line opening an owner-only share, with owner quote and time.
- **Limit report**: the five amounts of FR-005.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (R8F39-AC02): 0 sends for every request whose worst case exceeds the room by at least one micro-USD; in 100
  repeated two-thread trials (separate ledger handles) and one two-process trial the durable total never exceeds the cap.
- **SC-002** (R8F39-AC03): 0 automatic resends in every uncertain scenario; the spy counts exactly the original sends.
- **SC-003** (R8F39-AC05): 2 of 2 truncated album-bible replies (plain and parsable cut) refused with `ab.truncated` and
  charged.
- **SC-004**: the cumulative-cap confusion case is refused with a message that names the cap as cumulative, and the
  allowance case stops at the allowance (2 of 2).
- **SC-005**: without a profile or allowance, the mock regression runs (`test_real_song_production`, the key-ring mock
  tests) give byte-identical result, dry-run, spend and wire files (timestamps and durations masked as those tests do
  today) to the branch base build.
- **SC-007**: the reservation check takes under 5 ms per request with a 10,000-line spend file (Release build).
- **SC-006**: all 17 test cases of FR-013 pass with no key, credential or network access.

## Assumptions

- The workspace provider budget (MG-485) already reserves inside one store transaction; this feature adds tests for the
  concurrency claim and the uncertain recovery and changes it only where a test fails.
- The key ring's announced rollover and its per-key cap stay as they are.
- The profile's ledger is a separate file named by the profile, beside the key-ring ledger; the frozen ledgers are never
  read or written by tests.
- Size: about 9-10 h; per cycle-time rule 7 the lead may split the budget profile (US5, FR-009..011) into a follow-up id;
  this spec keeps it with the fold register's "two slices" note (slice A: US1-US4, US6; slice B: US5).

## Lead decisions 2026-12-10

- The budget-profile slice (User Story 5, FR-009..FR-011) stays in MG-1079; no FR/SC id changes. If the implementation
  of the slice runs over about 3 h it is split into a follow-up id under cycle-time rule 7 and a split note is added
  here and in tasks.md.
