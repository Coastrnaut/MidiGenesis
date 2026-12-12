# Feature Specification: MG-1079 amendment 003, one durable budget journal

**Feature Directory**: `specs/1079-mg-1079-share-cap-durable-reserve/amendments/003`
**Branch**: `feat/mg-1079a3-1134-s2b`
**Created**: 2026-12-11
**Status**: Draft
**Input**: MG-1079 amendment 003 (draft `../003.md`, steer 844e3741f + a6314cbee, alloc-eng.md section B row MG-1079,
steer §6, §9, CR-14, CR-26) plus the block-reservation surface MG-1150 needs (MG-1150 research.md D2 (a)-(d), D3).

This folder is the Spec Kit record of amendment 003. It replaces the meaning of MG-1079 FR-002 ("reservation is atomic
across processes") with one durable journal. MG-1079's own spec.md, plan.md and tasks.md are not edited; amendments 001
and 002 stand. MG-1079 is recorded only on a gate whose revision contains this folder.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What is a "pot"? → A: A named spending pool with its own cap inside one journal (a share of a budget profile, or
  an NE6 run's pot). The journal also has one global operating cap over all pots. A share is a pot.
- Q: What do S, H and R mean? → A: Per pot: S is settled spend (requests whose cost is known), H is held spend
  (requests sent or possibly sent whose cost is not yet known, charged at their worst case), R is reserved but not yet
  dispatched (open block or request reservations). kappa is the journal's safety factor, a rational >= 1 fixed when the
  journal is created (default 1/1). The invariant is kappa(S + H) + R <= Cap per pot and summed over pots against the
  global operating cap.
- Q: What does "a 429 is never a spend refusal" change? → A: A rate-limit reply settles the request as not charged
  (cost 0, outcome `rate_limited`), never closes a pot and never switches keys; a spend refusal (billing or credit
  refusal) settles at 0 too but marks the key refused. The two are separate outcomes in the journal.
- Q: Where is the journal file? → A: The caller names it (one file per budget profile ledger or per NE6 run pot set).
  The lock is per canonical path: the same file reached through two spellings takes the same lock.
- Q: How much of real_validation.cpp changes? → A: Only the reservation write and the cap check move into the journal
  call; the surrounding dispatch code and record formats stay as they are (byte-identical outputs without a profile),
  because the file is shared with the S1 group.
- Q: How long does a caller wait for the journal lock held by another process? → A: Up to 30 seconds, then the call
  fails with `journal.lock_timeout` and the caller sends nothing (never waits forever; a killed holder's lock is
  released by the system, so the wait only covers a live holder).
- Q: Where does the validation tool keep its journal, and what happens to spend already recorded? → A: Beside the
  share's existing spend file, named `<spend file name>.journal`; when the journal is created, the spend file's total
  is written once as a settled `opening` line, so earlier spend still counts and is never counted twice (the spend file
  itself keeps being written as before for its readers).
- Q: Where does the global operating cap come from? → A: From the journal header, set when the journal is created: the
  budget profile's combined cap when a profile is given, otherwise the share cap (one pot, global cap equal to it). NE6
  runs pass their operating cap and pots in their parameter file.
- Q: What does settlement of a sent request whose cost is unknown look like? → A: Outcome `uncertain`: it stays in H
  at its worst case until the existing `resolve` decision settles it with a known cost (MG-1079 FR-007); recovery after
  a crash past the send produces the same state.
- Q: How is the worst case and the cost rounded? → A: Exact rational arithmetic on tokens x price, rounded up to the
  next micro-USD once per request (worst case and settled cost alike); never through floating point.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two processes can never overspend one cap (Priority: P1)

An operator runs two paid lanes that share one budget. Each reservation checks the remaining room and writes its
reservation as one step that no other process can split, so the two lanes together never reserve more than the cap.

**Why this priority**: the check-then-append window in the current tool lets two processes both pass the check (steer
§6, CR-14).

**Independent Test**: start several child processes that reserve on one journal at once until the room is used up;
the sum of granted reservations never exceeds the cap, and exactly the amount that fits is granted.

**Acceptance Scenarios**:

1. **Given** a pot whose room is exactly one reservation, **When** two processes reserve it at the same time, **Then**
   exactly one is granted and the other is refused with `journal.over_pot`.
2. **Given** a pot whose room equals the amount, **When** one process reserves it, **Then** it is granted; **Given**
   the room is one micro-USD short, **Then** it is refused.
3. **Given** a reservation that would overflow a 64-bit micro-USD sum, **When** it is requested, **Then** it is refused
   with `journal.overflow` and nothing is written.

---

### User Story 2 - No reservation is lost or silently dropped (Priority: P1)

A reservation is on disk before the request is sent. If the journal cannot be opened, a write is short, the flush fails
or the disk is full, the run halts and nothing is sent.

**Why this priority**: the current writer returns silently when the file cannot be opened (steer §9, CR-26).

**Independent Test**: plant each write fault through the journal's test switch; each halts with its code, the send
counter stays 0 and the journal file is unchanged or ends with a recoverable state.

**Acceptance Scenarios**:

1. **Given** a journal that cannot be opened, **When** a reservation is requested, **Then** it fails with
   `journal.io_open` and the caller sends nothing.
2. **Given** a short write, a failed flush or a full disk, **Then** it fails with `journal.io_write`,
   `journal.io_flush` or `journal.disk_full` and the caller sends nothing.

---

### User Story 3 - A crash at any point recovers to a known state (Priority: P1)

After a crash before reserve, after reserve, after send or after settlement, reopening the journal shows each
reservation in exactly one state and settles each at most once.

**Independent Test**: a child process kills itself at each of the four points; the parent reopens the journal and
checks the recovered states and totals.

**Acceptance Scenarios**:

1. **Given** a crash before reserve, **Then** no reservation exists.
2. **Given** a crash after reserve (not sent), **Then** the reservation is open in R and can be released.
3. **Given** a crash after send (not settled), **Then** recovery moves it to H as uncertain at its worst case; it is
   never resent automatically (MG-1079 FR-003, FR-007).
4. **Given** a crash after settlement, **Then** it is settled once; a second settlement of the same id is refused with
   `journal.already_settled`.
5. **Given** a journal with a corrupt or half-written line, **When** it is opened, **Then** the line is copied to a
   quarantine file next to the journal with its line number, its worst-case amount (when readable) stays counted as
   held, and the open reports `journal.quarantined` with the count; a line is never skipped silently.

---

### User Story 4 - Block reservations for the NE6 driver (Priority: P1)

The NE6 driver (MG-1150) reserves a whole block's amount in one call, tagged with pot, block id and kind; the journal
checks the pot rule, the global cap and the verified key headroom under its lock, and at block end releases the
unspent remainder.

**Independent Test**: reserve blocks against a planted journal; check grants, refusals with stable codes, the
remainder release and the invariant read-out.

**Acceptance Scenarios**:

1. **Given** Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the global sum plus mU within the operating cap and verified
   headroom >= mU + kappa x H_unresolved, **Then** the block is granted with a reservation id.
2. **Given** any of the three fails, **Then** it is refused with `journal.over_pot`, `journal.over_global` or
   `journal.headroom`, respectively, and nothing is written.
3. **Given** a granted block with part dispatched and settled, **When** the remainder is released, **Then** R drops by
   exactly the unspent part and held requests stay in H.
4. **Given** any journal, **When** the invariant is read, **Then** it reports S, H, R, Cap per pot and globally and
   whether kappa(S + H) + R <= Cap holds.

---

### User Story 5 - Prices are exact and recorded (Priority: P2)

Each reservation records the price table it used (date and SHA-256) and its prices as rationals, so a price change
between two reservations is visible and the cost arithmetic never rounds through floating point.

**Acceptance Scenarios**:

1. **Given** two reservations under different price tables, **Then** each line carries its own table date and hash,
   and the totals equal the exact rational products rounded up to the micro-USD once per request.

---

### User Story 6 - A rate limit is not a spend refusal (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a request settled as `rate_limited`, **Then** it is charged 0, the pot stays open and the key is not
   marked refused; **Given** a request settled as `spend_refused`, **Then** it is charged 0 and the key is marked
   refused in the journal.

### Edge Cases

- A killed child that held the lock: the lock is released by the system when the process ends; the next opener
  recovers the journal as in User Story 3.
- The same journal reached by two path spellings takes one lock (canonical path).
- An empty journal file is a valid empty journal; a missing file is created only by an explicit create call with the
  pot caps and kappa.
- Amounts are non-negative integers of micro-USD; a negative amount is refused (`journal.invalid`).
- Settling an unknown id is refused (`journal.unknown_id`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One journal file MUST hold every reservation, dispatch, settlement and release of its pots as appended
  lines; amounts MUST be integer micro-USD and prices rationals (numerator/denominator of USD per million tokens).
- **FR-002**: Every reservation MUST record the price table's date and SHA-256.
- **FR-003**: One lock per canonical journal path MUST be held across check, append and flush, so the check and the
  write of a reservation are one step for all processes of the user on the machine. A caller waits at most 30 seconds
  for the lock, then fails with `journal.lock_timeout` and sends nothing.
- **FR-003a**: Costs and worst cases MUST be computed exactly from rational prices and rounded up to the next
  micro-USD once per request.
- **FR-003b**: A sent request whose cost is unknown MUST settle as `uncertain` and stay in H at its worst case until a
  later explicit settlement with a known cost.
- **FR-004**: A reservation MUST be flushed to the storage device before the call returns success; any failed open,
  short write, failed flush or full disk MUST return its error code (`journal.io_open`, `journal.io_write`,
  `journal.io_flush`, `journal.disk_full`) and the caller MUST send nothing.
- **FR-005**: Opening a journal MUST recover the four crash points: no line (nothing), reserved (R), dispatched without
  settlement (H, uncertain at worst case, never resent), settled (S). Each id MUST settle at most once.
- **FR-006**: A corrupt or partial line MUST be quarantined (copied with its line number to `<journal>.quarantine`)
  and reported; it MUST never be skipped silently. When its id and worst case are readable it stays counted in H.
- **FR-007**: A settlement outcome `rate_limited` MUST charge 0 and MUST NOT close the pot or refuse the key; a
  settlement outcome `spend_refused` MUST charge 0 and mark the key refused.
- **FR-008**: Block reservation MUST take pot, block id, kind, amount mU and the verified headroom, and grant only when
  the pot rule, the global operating cap and the headroom rule (verified headroom >= mU + kappa x H_unresolved) hold,
  all under the lock (FR-003). Refusal codes MUST be `journal.over_pot`, `journal.over_global`, `journal.headroom`.
- **FR-009**: Releasing a block remainder MUST reduce R by the unspent part only; held requests stay in H.
- **FR-010**: The journal MUST expose a read-out of S, H, R and Cap per pot and globally and whether
  kappa(S + H) + R <= Cap holds, for tests and for the NE6 driver's oracle.
- **FR-011**: Any sum that would overflow a signed 64-bit micro-USD value MUST be refused with `journal.overflow`.
- **FR-012**: The journal MUST be Qt-free and offline (part of the Qt-free core); it makes no network contact.
- **FR-013**: The paid validation tool's share reservation MUST go through the journal (the cap check and the
  reservation write), with its existing refusal codes (`budget.over_share`, `budget.cap_below_spent`,
  `budget.over_allowance`, `budget.over_combined`) and records unchanged; a journal error halts the run before the
  send. Without a profile, outputs stay byte-identical. The journal lives beside the share's spend file as
  `<spend file name>.journal`; on creation the spend file's total is written once as a settled `opening` line, and the
  global operating cap is the profile's combined cap (or the share cap without a profile).
- **FR-013a**: In the validation tool, a journal pot refusal MUST be reported as `budget.over_share` and a global
  refusal as `budget.over_combined`; a journal lock or I/O error MUST be reported with the journal's own code; in every
  case nothing is sent.
- **FR-013b**: The validation tool's existing spend-file checks MUST stay in force beside the journal, so spend written
  to the same spend file by a binary that does not use the journal (for example the frozen bin-root) is still counted.
- **FR-014**: The NE6 driver (`mg_evidence ne6 run`) MUST reserve its blocks through this journal (MG-1150 T025), with
  the journal's codes passed through unchanged.
- **FR-015**: Tests MUST be offline with 0 sends and read no key file: CTest `core.budget_journal_faults` covers
  competing processes; cap met exactly and one micro-USD short; crash before and after reserve, send and settlement;
  partial write; disk full; corrupt line; killed child; price change between reservations; overflow; refusal versus
  429; block grant, the three block refusals, remainder release and the invariant read-out.
- **FR-015a**: Journal lines and the quarantine file MUST hold only amounts, ids, pot and block names, kinds,
  outcomes, times, price-table dates, hashes and prices; never prompts, replies, key material, key labels or owner
  quotes.
- **FR-016**: B2 closure: a Windows run of the exact built binary on a fixture journal with the mock path shows 0 sends
  and is recorded in this folder's evidence.

### Key Entities

- **Journal**: one append-only file of lines; header with schema `mg.budget_journal/1`, kappa, pots (name -> cap) and
  the global operating cap.
- **Reservation**: id, pot, kind (`request` or `block`), block id (blocks), amount, price-table date and hash, prices.
- **Event line**: reserve, dispatch, settle (outcome, cost), release (amount); each refers to a reservation id.
- **Read-out**: per pot and global S, H, R, Cap and the invariant flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 20 repetitions of a race for the last reservable amount, exactly one reservation is granted each time.
- **SC-002**: Every planted write fault halts with its code and 0 sends (5 of 5 faults).
- **SC-003**: Every crash point (4 of 4) recovers to the expected state; no reservation is settled twice.
- **SC-004**: A corrupt line is reported in 100% of planted cases; none is skipped silently.
- **SC-005**: Total sends across the whole test set are 0.
- **SC-006**: Without a budget profile, the validation tool's records are byte-identical to before.

## Assumptions

- kappa defaults to 1/1; NE6 runs set their own kappa in the journal header.
- The verified headroom figure is supplied by the caller (MG-1150 D3); the journal never asks a provider.
- The existing MG-1079 spend file format of the validation tool stays readable; the journal is used for new
  reservations, and existing spend totals are imported as settled spend once at journal creation.
- MG-1127 (S1 group) and MG-1134 change other parts of the same tool; this amendment changes only the reservation path.
