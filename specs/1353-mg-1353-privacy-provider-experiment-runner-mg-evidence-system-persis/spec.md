# Feature Specification: Durable paid-lane cell outcomes, same-cell reruns and key fences (MG-1353)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1353-mg-1353-privacy-provider-experiment-runner-mg-evidence-system-persis`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1353 (CAP-0067; units R-IDEA-44123, R-IDEA-44232, R-IDEA-43317, R-IDEA-43729, NA-0099, NA-0294, NA-0295;
nearest MG-1079), experiment runner (mg_evidence), actor system, capability persist, class
privacy-provider-consent-spend, started under owner decisions 311 and 323. Acceptance:

- AC-1 record outcome class of a paid cell: each cell has an outcome class and an attempt; a wrong model is flagged.
  Test `backlog.cap_0067.ac01_record_outcome_class_paid_cell` [fail: attempt 2 rerun overwriting attempt 1 outcome].
- AC-2 record a spend refusal as a retriable cell: resume retries a credit-refused cell. Test
  `backlog.cap_0067.ac02_record_spend_refusal_retriable_cell` [fail: refused cell marked done and skipped on resume].
- AC-3 rerun a spend-refused cell on the next key: the refused cell reruns as the same cell; a zero-token streak stops;
  mocked 400 test. Test `backlog.cap_0067.ac03_rerun_spend_refused_cell_next_key` [fail: rerun with a new seed or
  skipping to row 4].
- AC-4 fence key 4 off the frozen ledger by one logged command; one writer per ledger. Test
  `backlog.cap_0067.ac04_fence_key_4_off_the_frozen_ledger_by`.
- AC-5 a run of consecutive 0-token rc 3 results stops the driver. Test
  `backlog.cap_0067.ac05_a_run_of_consecutive_0_token_rc_3_re`.
- AC-6 driver-level mocked-400 test in the post-run sweep. Test `backlog.cap_0067.ac06_driver_level_mocked_400_test_in_the_`.

The ledger notes say "corrected AC text pending"; this spec follows the acceptance text as written. The AC-4 fail text
names the ledger tool (mg_ledger) as the planted place; the fenced ledger is the paid key ring's spend ledger, not the
feature ledger (`.autonomy/ledger.json`), so the planted fault is put in the fence step of this feature (noted in the
report).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: What does recording read for one attempt? → A: The attempt's own paid-client output folder (its `result.json` and
  wire log, read only), the cell file the driver ran, and the exit code the driver saw (given as an option, since the
  client's exit code is not stored in its folder). Tokens are the wire log's input plus output tokens over its result
  lines.
- Q: How is a spend refusal told apart from other failures? → A: A sent request that failed with an HTTP 400, 402 or
  403 whose recorded (bounded, redacted) failure message contains "credit balance", "usage limit", "spend limit",
  "spending limit" or "usage_limit" (the phrases the factory already stops on). A 429 is always `rate_limit`. The
  client's own local cap refusals (codes starting `budget.` or `keyring.`) are `failed` with the note `local_cap`, never
  a key switch: the lane's own cap is not an account balance.
- Q: Where do a lane's approved keys and its ledger come from? → A: A lane key map file written by the operator (lane
  name, key labels in order, ledger label); the fences are kept in one append-only fence file beside it. A key label
  appears in at most one lane's map.
- Q: When is a key "live" in a key-ring ledger? → A: When the ledger (read as plain data, never changed) lists the label
  with `removed` false; a removed key is fenced off in that ledger.
- Q: What are the exit codes? → A: 0 done, 5 the lane must stop (zero-token streak reached, no next key), 7 refused with
  nothing written (existing attempt, rate-limit switch, fenced key, two writers, damaged record), 3 unreadable, 2 usage.

## Background

Paid lanes run songs as cells: one cell is one row of a lane's plan (row, brief, seed, settings, order). The owner's
lane rules (CLAUDE.md "Paid key switching") say: a spend refusal stops the driver at once; the refused song reruns as
the same cell on the lane's next approved key as attempt 2, keeping the attempt-1 log; a 429 rate limit never switches
keys; keys are mapped per lane (the frozen ring uses key 3 and then key 5, P1 uses key 4 only), and no lane writes to
another lane's key or ledger. On 12-10 these steps were done by hand-written drivers, and the records did not always say
what happened to each cell: a rerun could replace the first attempt's outcome, a refused cell could look done on resume,
and a run of zero-token failures (every request refused before any token) kept going.

This feature gives the evidence tool durable cell outcome records and the checks a lane driver calls between cells:
record one attempt's outcome (never overwriting another), list what resume must run, write the same-cell rerun on the
next key, stop on a zero-token streak, and fence a key to one lane's ledger with one logged command.

**Who runs what**: paid lanes and their sends are owner- or operator-run only; no agent runs one, reads MidiGenesis-out
or uses a key. This feature reads and writes records in a lane's run folder only; it never starts the paid client, a
provider or a connection, never reads a credential and never changes the key ring's spend ledger. Its tests use planted
run folders and mock-made records only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each attempt of a cell keeps its own outcome (Priority: P1)

After the paid client finishes one attempt of a cell, the lane driver records the attempt's outcome. The record names
the cell, the attempt number, the key label, the outcome class and whether the model that answered is the model the
lane is pinned to. A second attempt of the same cell gets its own record; the first attempt's record is never changed.

**Why this priority**: AC-1; without it no other step can trust the records.

**Independent Test**: record attempt 1 (spend refusal) and attempt 2 (ok) of one cell; both records exist unchanged;
recording attempt 1 again is refused.

**Acceptance Scenarios**:

1. **Given** a finished attempt that answered with the pinned model, **When** recorded, **Then** its outcome class is
   `ok` and `wrong_model` is false.
2. **Given** a finished attempt whose answers name a different model, **When** recorded, **Then** `wrong_model` is true
   and the record names the pinned and served model labels.
3. **Given** attempt 1 already recorded, **When** attempt 2 is recorded, **Then** both records are present and attempt
   1's bytes are unchanged.
4. **Given** attempt 1 already recorded, **When** attempt 1 is recorded again, **Then** the command refuses
   (`evidence.lane_cell.attempt_exists`) and nothing is written (the planted fault "attempt 2 overwrites attempt 1" must
   not happen).

---

### User Story 2 - Resume reruns a credit-refused cell (Priority: P1)

When a lane resumes, the driver asks which cells still need a run. A cell whose last attempt ended in a spend refusal is
not done: it is listed as "rerun" with its next attempt number. Cells with a final outcome are skipped; cells never
started are listed as "run".

**Why this priority**: AC-2.

**Independent Test**: a planted lane with one ok cell, one credit-refused cell and one cell not started; resume lists the
refused cell (attempt 2) and the new cell, and skips the ok cell.

**Acceptance Scenarios**:

1. **Given** a cell whose only attempt is a spend refusal, **When** resume is asked, **Then** the cell is listed as
   `rerun` with attempt 2, never as done.
2. **Given** a cell whose last attempt is `ok` or `failed`, **When** resume is asked, **Then** it is skipped as done.
3. **Given** a cell that halted on a spend refusal twice, **When** resume is asked, **Then** it is listed as
   `double_halt` (reported, never retried), as the attempt ledger already rules.

---

### User Story 3 - The rerun is the same cell on the next key (Priority: P1)

For a cell refused on spend, the driver asks for the rerun. The rerun specification is the same cell (row, brief, seed,
settings and order unchanged), the next attempt number and the lane's next approved key. A rate limit never switches
keys. When the lane has no further approved key, the rerun is refused and the lane stops with the refused cell kept.

**Why this priority**: AC-3 and the owner's key rule.

**Independent Test**: planted lane with keys `key-3, key-5`; a cell refused on key-3 reruns on key-5 with the same row,
brief, seed, settings and order; a cell refused on key-5 is refused with "no next key".

**Acceptance Scenarios**:

1. **Given** a spend refusal on the lane's first key, **When** the rerun is written, **Then** it names the next key,
   attempt N+1 and the same row, brief, seed, settings and order (the planted faults "new seed" and "skipping to row 4"
   are caught).
2. **Given** the last attempt ended on a 429 rate limit, **When** a rerun on another key is asked, **Then** it is refused
   (`evidence.lane_cell.rate_limit`).
3. **Given** a spend refusal on the lane's last key, **When** the rerun is asked, **Then** it is refused
   (`evidence.lane_cell.no_next_key`) and the lane is reported stopped.
4. **Given** a zero-token streak already reached in the lane, **When** a rerun is asked, **Then** it is refused.

---

### User Story 4 - A zero-token streak stops the driver (Priority: P1)

When the paid client exits with code 3 and the attempt used zero tokens (refused before any token was spent), that is
an operational refusal, not a study failure. If several such results come in a row, the driver must stop rather than
burn through the plan. Recording the result that completes the streak returns the stop exit code, and later reruns and
resumes refuse until the operator clears the streak with a logged note.

**Why this priority**: AC-5.

**Independent Test**: three planted zero-token exit-3 attempts in a row; the third recording returns the stop code;
an exit-3 attempt with tokens in between resets the count.

**Acceptance Scenarios**:

1. **Given** two consecutive zero-token exit-3 results, **When** a third is recorded (default limit 3), **Then** the
   record is written and the command exits with the stop code (`evidence.lane_cell.zero_token_streak`).
2. **Given** a zero-token exit-3 result followed by an `ok` result, **When** the next zero-token result is recorded,
   **Then** the count starts again at 1.
3. **Given** a stopped lane, **When** resume or rerun is asked, **Then** both refuse until a `streak-clear` line with a
   reason is logged.

---

### User Story 5 - One logged command fences a key to one lane's ledger (Priority: P2)

The operator fences key 4 to lane P1 so that the frozen ring's ledger never writes it. One command records the fence
(key label, owning lane, owning ledger) and logs it in the lane log; a check then refuses a lane setup where a fenced
key is still live in another lane's key-ring ledger, or where two lanes name the same ledger as theirs.

**Why this priority**: AC-4; protects the per-lane key mapping.

**Independent Test**: fence key-4 to P1; a planted frozen ledger that still lists key-4 as live fails the check; a
planted lane map where P1 and the ring name one ledger fails the check; the fence line is in the lane log.

**Acceptance Scenarios**:

1. **Given** no fence, **When** the operator fences key-4 to lane P1, **Then** one fence record and one lane-log line are
   written.
2. **Given** the fence, **When** the check reads a frozen-ring ledger listing key-4 as live, **Then** it refuses
   (`evidence.lane_cell.fenced_key_live`) naming the ledger and key label.
3. **Given** two lanes naming the same ledger file, **When** the check runs, **Then** it refuses
   (`evidence.lane_cell.two_writers`).
4. **Given** a rerun whose next key is fenced to another lane, **When** asked, **Then** it is refused.

---

### User Story 6 - The whole chain runs on a mocked 400 in the post-run sweep (Priority: P2)

The post-run sweep runs one driver-level test: a mocked HTTP 400 "credit balance too low" on a cell's first attempt is
recorded as a spend refusal, resume lists it, the rerun goes to the next key as the same cell, and the mocked second
attempt is recorded ok; the attempt-1 record is unchanged at the end.

**Why this priority**: AC-6.

**Independent Test**: the chained planted run; every step's record and exit code checked.

**Acceptance Scenarios**:

1. **Given** a mock-made attempt-1 folder with an HTTP 400 credit refusal, **When** the sweep runs the chain, **Then**
   the final records show attempt 1 `spend_refusal` on the first key and attempt 2 `ok` on the next key with the same
   cell fields.

### Edge Cases

- A cell record without a key label or pinned model (older lanes): takes the old route; the outcome is recorded with
  `wrong_model` unknown and the rerun refuses (`evidence.lane_cell.no_key_map`) rather than guessing a key.
- A 429 on the lane's last key: a rate limit, never a spend refusal; no key switch, no lane stop.
- A spend refusal that happened before anything was sent (the cap or the credit gate refused): still a spend refusal;
  zero tokens; counts toward the zero-token streak only when the exit code is 3.
- A torn or damaged outcome record or lane log: refused, nothing written.
- A mock-made record is labelled `mock` and never counted as a real model's evidence.
- Failure messages are read only to classify (billing words); no message text, request id, account, credential or
  absolute path is written into any record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The evidence tool MUST record one attempt's outcome of a lane cell as a separate durable record (cell id,
  attempt, key label, backend, exit code, token count, outcome class, pinned and served model labels, `wrong_model`,
  `mock`), and MUST refuse to record an attempt that already has a record (no overwrite).
- **FR-002**: The outcome class MUST be one of `ok`, `failed`, `spend_refusal`, `rate_limit`, `uncertain`, taken from the
  attempt's exit code and its request records; a spend refusal is a provider refusal whose message names a usage, credit
  or spending limit on an HTTP 400, 402 or 403, never a 429 and never the client's own local cap refusal (`failed`,
  note `local_cap`). When several signals appear, the first rule that holds wins: spend refusal, then rate limit, then
  exit code 0 → `ok`, then a request dispatched without a result → `uncertain`, else `failed`.
- **FR-003**: `wrong_model` MUST be true when any answered request names a model other than the lane's pinned model,
  false when all match, and unknown (empty) when no pinned model is given (older lanes).
- **FR-004**: Each recorded outcome MUST also be appended to the stage's existing append-only attempt ledger with the
  matching status. The attempt ledger's rules are checked before any write; the writes go outcome record, then ledger
  line, then lane-log line; a write that fails part-way exits as unreadable/failed-write and is never repaired silently
  (a second record of the same attempt refuses, and the operator inspects).
- **FR-005**: Resume MUST list cells not started (`run`), cells whose last attempt is a spend refusal (`rerun`, next
  attempt), cells whose last attempt is a rate limit (`retry_same_key`, never a key switch), cells that halted twice
  (`double_halt`, never retried) and skip cells whose last attempt is `ok`, `failed` or `uncertain` (an uncertain
  request is never resent automatically).
- **FR-006**: The rerun MUST keep row, brief, seed, settings and order of the cell unchanged, set the next attempt
  number, keep the earlier attempt's record and log, and name the lane's next approved key; it MUST refuse for a rate
  limit, for no next key, for a key fenced to another lane and while a zero-token streak stop holds.
- **FR-007**: Recording MUST count consecutive attempts of a lane with exit code 3 and zero tokens; when the count
  reaches the limit (default 3, operator option 1..20) the command MUST exit with the stop code; resume and rerun MUST
  refuse until the operator logs a streak clear with a reason; resume and rerun count the streak themselves, so a
  missing stop line never lets the lane go on.
- **FR-008**: One fence command MUST record that a key label belongs to one lane and one ledger, and log it in the lane
  log; the fence check MUST refuse a fenced key that is live in another ledger, a key live in two ledgers with no fence
  (one writer per key) and a ledger named by two lanes.
- **FR-009**: Every command MUST read and write only the files named or the lane's run folder, start no program, read
  no credential or environment variable, open no connection and never change the key ring's spend ledger.
- **FR-010**: Records MUST hold labels, codes, counts and hashes only: no prompt, answer, failure message, request id,
  account or absolute path.
- **FR-011**: Tests MUST use planted run folders and mock-made records only, with zero outbound connections; mock
  records never count as real-model evidence.

### Key Entities

- **Lane cell**: the planned cell (cell id, brief id, row, seed, order, settings, attempt, backend, mock) as the lane
  driver already writes it.
- **Attempt outcome record**: one per cell attempt; never rewritten.
- **Lane key map**: the lane's approved keys in order and its ledger.
- **Key fence**: key label, owning lane, owning ledger, time, reason.
- **Zero-token streak**: the lane's running count of consecutive zero-token exit-3 attempts and its clear lines.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted lane with 2 attempts of one cell, both outcome records exist after the run and attempt 1's
  record is byte-identical to the one first written; a third write of attempt 1 is refused with nothing changed.
- **SC-002**: On a planted lane of 3 cells (ok, credit-refused, not started), resume lists exactly 2 cells, the refused
  one with attempt 2.
- **SC-003**: Of the cell's own fields, the rerun of a refused cell changes exactly 2 (attempt and key label; it adds
  only the rerun-of-attempt number and the earlier outcome's hash and stays on the API backend); a rate-limit
  stop, a last-key refusal and a fenced key are each refused.
- **SC-004**: A third consecutive zero-token exit-3 attempt returns the stop code in 1 of 1 planted runs; an interleaved
  `ok` resets the count.
- **SC-005**: The fence check refuses all three planted faults (fenced key live elsewhere, key live in two ledgers with
  the fence step skipped, two writers on one ledger) and
  passes the fixed setup.
- **SC-006**: The mocked-400 sweep ends with 2 outcome records and 2 ledger lines for the cell; tests make 0 outbound
  connections and start 0 provider processes.

## Traceability

- AC-1 → User Story 1, FR-001..FR-004, SC-001. AC-2 → User Story 2, FR-005, SC-002. AC-3 → User Story 3, FR-006, SC-003.
  AC-4 → User Story 5, FR-008, SC-005. AC-5 → User Story 4, FR-007, SC-004. AC-6 → User Story 6, SC-006. Privacy,
  offline, old route → FR-009..FR-011.

## Assumptions

- The lane driver keeps calling the paid client itself; this feature adds the record and decision steps it calls
  between cells (no new driver program).
- The key ring's spend ledger stays owned by the studio key commands; the fence is a lane-side record and check, not
  an edit of that ledger (removing a key there stays the operator's studio step).
- Sibling MG-1220 (backend switch) owns the switch to the CLI backend; this feature's rerun stays on the API backend
  and on the lane's own keys.
