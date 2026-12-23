# Feature Specification: One spend stream per concurrent paid lane (MG-1334)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1334-mg-1334-privacy-provider-spend-ledger-operator-create`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1334 (CAP-0048; unit R-IDEA-7046; nearest MG-677), actor operator, artifact spend ledger, started under
owner decisions 311 and 323. AC-1: run concurrent spend stream own ledger: each stream has its own ledger, run lock,
cap file and key fence. Test `backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg`; planted failure: both streams
writing one shared ledger file.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does a paid run say which stream it uses? → A: Its profile names the lane's stream (`"stream": "<lane>"`); the
  stream folder is the folder of the spend journal the run names, and that folder's stream record must name the same
  lane. A profile without `stream` takes the old route (FR-008).
- Q: Over which streams is a key fenced? → A: Over the sibling streams of one streams folder (the parent of the stream
  folders); the operator keeps one streams folder per machine. Streams in other folders are not compared.
- Q: Can a stream's cap be raised later? → A: No; the cap file is written once and the ledger's cap equals it. A raise
  is a new stream with its new approval (a raise command would need its own id).
- Q: How does `run-all` hold the lock while it starts one `run` per entry? → A: `run-all` takes the stream's lock for its
  whole run and starts its entries with `--stream-held yes`; an entry started that way runs only when it finds the
  lock held (busy) and refuses with `stream_lock_not_held` when the lock is free, so no entry ever runs a stream unlocked.
- Q: What is the run lock's name and reach? → A: `MidiGenesisSpendStream-<lane>`, machine-wide for this user; two
  streams folders with the same lane name share it (conservative: they block each other).

## Background

Paid evidence lanes run side by side, each on its own provider key (owner amendment 2026-12-10, "7A per-lane keys":
the frozen ring, P1, O, P5 and P2 each on named keys). On 2026-12-10 a second lane (P1 on key 4) could only run beside
lane O because a patch on a reserve build gave it its own ledger folder, run mutex and cap file and fenced key 4 out of
the main ledger; that patch never reached main. On main, the registered-run preflight already checks that a paid run
names its lane, its key label (from the lane-to-key map) and its lane's spend journal, but nothing stops two lanes'
profiles from naming the same spend journal, nothing gives a lane its own run lock, and the lane-to-key map may give one
key to two lanes. Two lanes could then book into one shared ledger and under one cap, and one lane's spend could block or
hide the other's.

**Who runs what**: paid lanes are started by the owner or the operator under an approved cap and GO; an agent never
starts a paid lane, never sends to a provider and never reads a key. This feature delivers the tooling the operator uses
to create and check streams before a paid run, the checks the run makes before any spend, and planted tests that run with
no provider and no key.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Create one stream per lane (Priority: P1)

Before two paid lanes run side by side, the operator creates one spend stream for each lane. Each stream is a folder
holding the lane's own spend ledger, its own cap file (the approved cap and the approval words) and a stream record
naming the lane, the one key label fenced to it and the name of its run lock. Creating a stream never overwrites an
existing one, and a key label already fenced to another stream cannot be fenced again.

**Why this priority**: AC-1; without separate streams two lanes can write one ledger.

**Independent Test**: create streams A (key-4) and B (key-5) under one streams folder on planted data; their ledger
files, cap files, run lock names and key labels are all different; creating C with key-4 is refused and changes nothing.

**Acceptance Scenarios**:

1. **Given** an empty streams folder, **When** the operator creates stream A for lane `p1` with key label `key-4`, cap
   195.00 USD and the approval words, **Then** the folder `p1` holds an empty ledger whose cap is 195.00 USD, a cap file
   with the cap and approval, and a stream record with the lane, key label and run lock name.
2. **Given** stream A exists, **When** stream B is created for lane `o` with `key-5`, **Then** every one of B's four parts
   differs from A's (different ledger file, cap file, run lock name, key label).
3. **Given** A fences `key-4`, **When** a stream for lane `p2` is created with `key-4`, **Then** it is refused as a
   fenced key and nothing is written.
4. **Given** A exists, **When** a stream for lane `p1` is created again, **Then** it is refused and A is unchanged.

---

### User Story 2 - A paid run uses only its own stream (Priority: P1)

When a paid run starts, retries or resumes, its preflight checks, before any work or spend, that the spend journal it
names lies in a stream whose record names the run's lane and key label, that the run's cap is not above the stream's
cap file, and that the lane-to-key map gives no key to two lanes. A run whose profile names another lane's ledger is
refused.

**Why this priority**: AC-1's planted failure, two streams writing one shared ledger, is caught here.

**Independent Test**: planted profiles for lanes `p1` and `o`; the `o` profile names `p1`'s ledger; the preflight refuses
it with a shared-ledger refusal and nothing is sent or written; the matching profiles pass.

**Acceptance Scenarios**:

1. **Given** lane `o`'s profile names the ledger of stream `p1`, **When** the preflight runs, **Then** it refuses with
   `stream_shared_ledger`, naming both lanes, before any step runs.
2. **Given** a profile whose key label differs from its stream's fenced key, **When** the preflight runs, **Then** it
   refuses with `stream_key_mismatch`.
3. **Given** a lane-to-key map that gives `key-4` to two lanes, **When** the preflight runs, **Then** it refuses with
   `key_fenced`.
4. **Given** a profile cap above the stream's cap file, **When** the preflight runs, **Then** it refuses with
   `over_stream_cap`.
5. **Given** a profile and journal written before this feature (the profile names no stream), **When** the preflight
   runs, **Then** the spend checks behave exactly as before and the report carries the note `stream_unregistered`.

---

### User Story 3 - Only one run per stream at a time, streams independent (Priority: P2)

A paid run holds its stream's run lock for its whole length. A second run on the same stream is refused at once as
busy; a run on another stream is not blocked. The operator can check, without starting a run, whether each stream's
run lock is free and that the locks are separate.

**Why this priority**: AC-1's "own run lock"; two runs on one stream could double-book, one lane's run must never stop
another lane.

**Independent Test**: on planted streams, the lock check holds stream A's lock and shows that a second holder of A is
refused while B's lock is free; two lock names never coincide.

**Acceptance Scenarios**:

1. **Given** stream A's run lock is held, **When** a second run on A starts, **Then** it is refused with `stream_busy`
   before any step, and nothing is sent or written.
2. **Given** stream A's run lock is held, **When** a run on B starts, **Then** B's lock is taken normally.
3. **Given** two streams, **When** the operator runs the lock check, **Then** it reports each lock free or busy, that A
   and B have different lock names, and that one lock admits only one holder.

### Edge Cases

- Lane names: 1 to 32 characters of lowercase letters, digits and `-`; anything else is refused (also keeps a lane name
  safe as a folder and lock name).
- Key labels only: a value that looks like a key or secret is refused, as in the existing preflight; no key, credential or
  account e-mail is ever read, stored or logged.
- A stream folder inside a sealed folder is refused as `sealed_boundary` without being read.
- A missing or damaged stream record or cap file: the run is refused (`stream_unreadable`); nothing is repaired
  automatically.
- A cap file is written once, at creation, and never edited by the tooling; raising a stream's cap is out of scope
  (the operator creates a new stream with the new approval, e.g. lane `p1-2`).
- The lock cannot be created by the system: the run is refused (`stream_lock_unavailable`), never run unlocked.
- Crash while holding the lock: the lock is released when the process ends; the ledger's own crash rules (uncertain
  requests stay booked, never resent) are unchanged.
- Reservation before send, no automatic resend and no silent switch of key or provider are unchanged: a stream never
  rolls a run onto another stream's key.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The operator MUST be able to create a spend stream for one lane with one key label and one approved cap
  (with the approval words); creation writes the stream record, the cap file and an empty ledger whose cap equals the
  approved cap, all in a new folder named after the lane.
- **FR-002**: Creation MUST refuse, writing nothing, when the stream already exists (`exists`), the lane name is invalid
  (`lane_invalid`), the key label or the approval words look like a secret (`key_secret_like`, `approval_secret_like`),
  the cap is missing or not positive (`cap_invalid`), the approval words are missing or blank (`approval_missing`), the
  streams folder lies in a sealed folder (`sealed_boundary`), or the key label is already fenced by another stream in the
  same streams folder (`key_fenced`).
- **FR-003**: Each stream MUST have its own ledger file, cap file, run lock name and key label; no two streams in one
  streams folder share any of the four.
- **FR-004**: The operator MUST be able to show every stream of a streams folder (lane, key label, cap, ledger file, lock
  name, lock free or busy, used and remaining spend read from a copy of the ledger) without changing anything.
- **FR-005**: The operator MUST be able to run a lock check that reports, for the named streams, whether each run lock
  is free, that the names differ, and that one lock admits only one holder; it starts no run and writes nothing. The
  operator MUST also be able to run one command while holding a stream's lock (refused `stream_busy` when it is held).
- **FR-006**: The registered-run preflight of a paid run whose profile names a stream MUST refuse before any step or
  spend when: the spend journal is not that stream's ledger or belongs to another lane (`stream_shared_ledger`), the
  profile's key label is not the stream's (`stream_key_mismatch`), the lane-to-key map gives one key to two lanes
  (`key_fenced`), the profile's cap exceeds the stream's cap file (`over_stream_cap`), or the stream cannot be read
  (`stream_unreadable`).
- **FR-007**: A paid run (single entry or run-all) whose profile names a stream MUST hold that stream's run lock from
  before it writes anything or runs its first step until it ends, and MUST be refused with `stream_busy` when the lock is held by another run, or
  `stream_lock_unavailable` when it cannot be created.
- **FR-008**: A profile that names no stream MUST take the old route: the existing spend checks unchanged, plus the
  note `stream_unregistered` in the preflight report (never silent, never a refusal).
- **FR-009**: The tooling MUST never send to a provider, read a key or credential, or authorize spend; reservation
  before send, no automatic resend and no silent provider or key switch stay as they are, and a stream never lends its
  key to another stream.
- **FR-010**: Tests MUST use planted streams folders, planted ledgers and stand-in programs only, with zero outbound
  connections; mock or stand-in results never count as real model results.
- **FR-011**: A run started by `run-all` with `--stream-held yes` MUST run only while its stream's lock is held and
  MUST refuse with `stream_lock_not_held` when the lock is free.

### Key Entities

- **Streams folder**: the folder the operator keeps (one per machine) whose sub-folders are the streams; keys are fenced
  across its streams only.
- **Spend stream**: one lane's folder with its stream record, cap file and ledger.
- **Stream record**: lane, key label, run lock name, ledger file name, created time.
- **Cap file**: the approved cap and the approval words, written once at creation; the ledger's own cap equals it.
- **Key fence**: the rule that a key label belongs to at most one stream in a streams folder and one lane in a profile's
  lane-to-key map.
- **Run lock**: a machine-wide lock named after the stream, held by the one run of that stream.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For two planted streams, all four parts (ledger, cap file, lock name, key label) differ in 100% of cases.
- **SC-002**: A profile that names another lane's ledger is refused before any step in 100% of planted cases, with no
  file written (the planted shared-ledger failure is caught).
- **SC-003**: A second fence of a fenced key, a second run on a busy stream, and a key given to two lanes are each
  refused, with the stated code, in 100% of planted cases.
- **SC-004**: A run on one stream is never blocked by a run on another stream (lock check on planted streams).
- **SC-005**: Profiles and journals written before this feature give the same preflight verdict as today, plus the
  `stream_unregistered` note; the existing preflight self-tests pass unchanged.

## Traceability

- AC-1 → User Stories 1-3, FR-001..FR-007, FR-011, SC-001..SC-004. Old route → FR-008, SC-005. Safety → FR-009, FR-010.

## Assumptions

- A "stream" is one paid lane of the registered evidence runs (the `mg_evidence` route with a run profile and a spend
  journal). The studio's own paid routes (the API verb route and the song factory) keep one ledger per data or run
  folder already and are out of scope.
- The paid lanes themselves (sends on real keys) are owner- or operator-run only; agents build and test the tooling on
  planted data.
- The run lock is a lock of this machine; streams on other machines are out of scope.
- Song kinds: not applicable (no song is read or edited; no lock on tracks, chords, notes or regions is involved).
