# Feature Specification: A consent read survives another program's write (MG-4201)

**Feature Branch**: `fix/mg-4201-consent-read` (from main 8cc7df6f5f)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Batch P's follow-up found that recording consent for several songs at once sometimes fails with
`ws.consent.store_io` "the consent store cannot be opened" (the batch reports failed songs; it passes alone). The cause
was proven on 2026-12-22 at 22:45 EST. A run with many writers at once refused one song for every failed run with that
code (the proof run's notes are kept outside the repository).

## Clarifications

### Session 2026-12-22

- Q: Should the fix move the consent check's early read under the store's lock, or should every read of the store try again? → A: Every read tries again. The early read stays outside the lock (it refuses a damaged store before a song is touched), and provider lookups, which read the same way, get the same protection (FR-001).
- Q: Which failures does a read try again? → A: Only a store file that exists but cannot be opened. A failure to check whether the file exists, and a file that opens but is damaged, are refused at once as today (FR-001, FR-003).

### Session 2026-12-26

Requirements review of 2026-12-25; answers are the recommended options, taken autonomously under the owner's standing
rule (decision 449) as reversible decisions.

- Q: Why is User Story 3 priority P2? → A: It guards against a loss the fix could cause but that was never seen: the
  found fault refused consents, it never lost recorded ones, so US1 and US2 come first (User Story 3).
- Q: How does the specification name the many-writers test? → A: By its CTest name and mode: the mode `many` of the
  consent single-store check, and the shared-store test `backlog.mg4201.ac01_programs_share_one_store`; it never names a
  source file, line, internal counter or task id (Input, FR-006, US1, US3, SC-004, Dependencies).

## Background: what was found

- **The run**: 12 rounds of 8 programs at once, each recording consent for two songs (96 runs, from the shared build
  q-try-8aff65a9b8). Each run used a consent store of its own, with two writers (two threads of the one program) inside it;
  the 8 programs did not share a store (reader EE, 2026-12-23: mg4201-proof/run.sh gives each program its own folder). 93 passed and 3 failed. Every failure was "song 2 call 1: ws.consent.store_io the consent
  store cannot be opened".
- **Why**: before taking the store's lock, a song's consent check reads the store once, to refuse a damaged store
  before the song is touched. On Windows another program's write briefly makes the file unopenable while its new copy
  replaces the old one. A read that falls into that moment fails at once.
- **What it means for the person**: a consent they had just recorded, or one they were recording, was refused with a store
  error. They had to try again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Several songs record consent at once (Priority: P1)

The person, or a factory batch, records consent for several songs at the same time. Each song's consent is recorded, even
while other songs write the same store.

**Why this priority**: this is the fault that was found. It makes batches fail without anything being wrong.

**Independent Test**: 12 rounds of 8 programs at once on one shared store (`backlog.mg4201.ac01_programs_share_one_store`), against the fixed build. Every run passes, and no song is refused with
`ws.consent.store_io`.

**Acceptance Scenarios**:

1. **Given** 8 programs that record consent for two songs each in one store at the same moment, **When** they run 12
   rounds, **Then** all 96 runs pass and no refusal says `ws.consent.store_io`.
2. **Given** a read that meets the moment of another program's replace, **When** the read is tried again within the store's
   lock wait, **Then** it reads the new store and the song's consent is recorded.

---

### User Story 2 - A store that stays unreadable is still refused (Priority: P1)

If the store cannot be opened for the whole wait, or is damaged, the person gets the same refusal as today, and nothing
counts as consent.

**Why this priority**: the retry must never turn a real fault into a consent.

**Independent Test**: a store held unopenable for longer than the wait, and a damaged store.

**Acceptance Scenarios**:

1. **Given** a store that cannot be opened for the whole lock wait, **When** consent is checked or recorded, **Then** it
   ends with `ws.consent.store_io` "the consent store cannot be opened", after the wait, and no consent is found or written.
2. **Given** a damaged store, **When** consent is checked, **Then** it is refused at once with `ws.consent.store_damaged`,
   as today, with no wait.
3. **Given** no store file, **When** consent is checked, **Then** there is no consent, as today, with no wait.

---

### User Story 3 - No recorded consent is ever lost (Priority: P2)

A consent that was recorded stays recorded, however many programs write at the same time (limits: the two older cases in
the AC-4 section).

**Why this priority**: P2, because the found fault refused consents and never lost one; this story guards against a
loss the retry could cause, after US1 and US2.

**Independent Test**: after the shared-store run (`backlog.mg4201.ac01_programs_share_one_store`), every song that passed has its consent in the store.

**Acceptance Scenarios**:

1. **Given** the shared-store run (`backlog.mg4201.ac01_programs_share_one_store`), **When** it ends, **Then** every consent each program recorded is in the store.

### Edge Cases

- A read retries only opening the file. Once open, a file that does not parse is damaged; that is not retried.
- The planted fault is a read with a single attempt. The many-writers run, or the test that holds the file unopenable for a
  moment shorter than the wait, must catch it.
- The wait is the store's lock wait. A read never waits longer than a writer would.
- Linux and macOS replace a file without a moment where it cannot be opened. The retry changes nothing there.

## Could a recorded consent ever have been lost? (AC-4)

Not by what this feature is about: a read that met another program's write was only refused. Two older cases remain and
are not changed here. A program that stands still for more than 60 seconds inside a write (a sleeping computer) loses the
lock and can then write over another program's change. A record that this build cannot read, for example from a newer
build, is dropped at its next write. A consent lost in one of these cases is asked for again. If the change that was
written over was a withdrawal, the older consent stands again until the person withdraws it once more.
Nobody is told, and until then a request may be sent without asking again. MG-4365 owns this.

The ordinary case: every write takes the store's lock, then reads the store, changes it and puts a complete
new copy in place of the old one. So no reader ever sees half a file, and while
the lock holds no write overwrites another one's change. A read
that failed wrote nothing, so the refused song had no consent recorded. A consent already recorded stayed in the store.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every read of the consent store (the consent check's early read, the read inside a write and provider
  lookups) MUST try opening the file again, for up to the store's lock wait and at its lock step, when the file exists but
  cannot be opened. No other failure is tried again.
- **FR-002**: A store that still cannot be opened after the wait MUST end with today's refusal, `ws.consent.store_io` "the
  consent store cannot be opened". An unreadable store MUST never count as consent.
- **FR-003**: A damaged store (it opens but does not hold a valid consent store) MUST be refused at once with
  `ws.consent.store_damaged`, as today. A missing store MUST mean no consent, as today. Neither waits.
- **FR-004**: Every write MUST keep today's order: lock, read, change and replace. No consent written by one program may
  be lost by another's write (limits: the two older cases in the AC-4 section).
- **FR-005**: Nothing else changes: no new command, option, message or stored field.
- **FR-006**: The many-writers run MUST stay repeatable: the consent single-store check's mode `many` (in CTest) prints the
  code of the first refusal per song, and the proof runs it 12 rounds of 8 at once, each program on a store of its own;
  the shared-store run is `backlog.mg4201.ac01_programs_share_one_store` (AC-1).

### Key Entities

- **Consent store**: the one file holding every provider and song consent, shared by all programs of one person.
- **Lock wait and lock step**: how long a writer waits for the store's lock and how often it tries. The read uses the same
  two values.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 12 rounds of 8 programs on one shared store, 0 of 96 runs fail (before the fix 3 of 96 failed even with a
  store for each program).
- **SC-002**: A store unopenable for less than the wait is read, and the song's consent is recorded. The planted fault,
  a single attempt, fails this check.
- **SC-003**: A store unopenable for longer than the wait ends with `ws.consent.store_io` after the wait. A damaged store
  ends with `ws.consent.store_damaged` without waiting. Neither gives consent.
- **SC-004**: After the shared-store run (`backlog.mg4201.ac01_programs_share_one_store`), the store holds every consent the programs recorded.

## Assumptions

- The store's existing lock wait is long enough for a replace to end: a writer already waits that long for its own
  replace.
- The Windows behaviour was shown by the many-writers run. It is the only platform where the read fails.
- The consent check's early read stays outside the lock. It exists to refuse a damaged store before a song is touched.

## Dependencies

- MG-3889 / batch P's consent single store (the consent single-store check and its mode `many`).
- fix/q-load-tests (faf0a80cfd): prints the code of the first refusal per song.
