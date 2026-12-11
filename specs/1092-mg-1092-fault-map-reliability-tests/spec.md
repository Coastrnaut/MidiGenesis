# Feature Specification: Fault map and reliability tests

**Feature Branch**: `round8/mg-1062-1093-faults` (group G21 with MG-1093 and MG-1062; spec folder
`specs/1092-mg-1092-fault-map-reliability-tests`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1092 (Round 8, handle F40-A, group G21, wave 4). Plan entry "MG-1092 — F40-A" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F40 ("RAII, bounded inputs, cancellation/timeouts,
process cleanup, atomic workspace/artifact saves, stale revision/concurrency, disk full ..., kill/restart, malformed
MIDI/MGL") and §6 acceptance R8F40-AC01 (crash save), AC02 (concurrency), AC03 (disk full), plus the plan's MAL
(malformed SMF/MGL/JSON corpus) and PROC (process cleanup) items. Files: `tests/reliability/` (new). Shared files: none.
Predecessors MG-1025 (one durable atomic writer and bounded reader), MG-1034 (test families with a per-test temporary
folder), MG-1059 (scoped regeneration, a writer of song revisions). Successor MG-1093 (paths, links, device names,
Unicode) adds its cases to the same family and map. Start: PRE; separate processes; product (F08) changes only by
request.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Which list decides whether a test named in the fault map is "registered"? → A: The CTest test list of the same
  build tree the check runs in (the check asks CTest for the list, it does not parse CMake files), so a test that is
  declared but filtered out by a platform condition counts as not registered on that platform.
- Q: What exactly does the crash child write, and through which product path? → A: The product's song project file
  (the `.mgproj` format) of a small song whose content changes every revision; the loop rounds use the product's
  project save (which goes through the shared atomic writer), and the paused round uses the shared atomic writer
  directly with the same project bytes and its "hold before replace" test switch.
- Q: How many crash rounds and over what delay range? → A: 20 seeded random rounds with kill delays between 20 ms and
  400 ms after the child's first reported save, plus 1 paused round; at least 15 of the 20 must reach a file.
- Q: How is the per-input time bound for malformed inputs enforced? → A: Each parse is timed in the test process and an
  input over 2 s fails the case naming the input; an endless loop is caught by the test's own CTest timeout (600 s),
  which also fails the case.
- Q: What counts as a "success record" in the write-failure cases? → A: A small record file the test writes beside the
  target only after the save returned success (the pattern of export callers: artifact first, record after); after a
  failed save it must not exist.

## User Scenarios & Testing *(mandatory)*

The users are the person whose song must survive a crash, a full disk or two edits at once, and the independent
reviewer (QA) who has to see, in one place, which fault is covered by which test and which is not.

### User Story 1 - One fault map says which fault is tested where (Priority: P1)

A reviewer opens one table that lists every fault the product is expected to survive (crash during a save, concurrent
accepts, disk full, malformed MIDI, malformed MGL, malformed JSON, a child process left running, and the existing
Round 3 storage and crash rows), the component it hits, its acceptance id, the tests that cover it and a status. A check
test fails when a named test does not exist or when an acceptance id has no covered row.

**Why this priority**: without the map the other tests are an unconnected pile; the map is what the reviewer confirms.

**Independent Test**: run the map check on the shipped map (passes and prints row, covered, gap and pending-review
counts) and on planted maps (a row naming an unregistered test, an acceptance id with no covered row, a malformed row,
a gap row without a reason, a row the author marked confirmed by itself): each planted map is refused with a reason naming the row.

**Acceptance Scenarios**:

1. **Given** the shipped map, **When** the check runs against the registered test list, **Then** every named test is
   registered, AC01, AC02, AC03, MAL and PROC each have at least one covered row, and the summary counts rows by status
   and review state.
2. **Given** a map row naming a test that is not registered, **When** the check runs, **Then** it fails naming the row
   and the missing test.
3. **Given** a row with status `gap` or `not_applicable`, **When** the check runs, **Then** the row must carry a reason
   and is reported, never counted as covered.

---

### User Story 2 - A killed save never leaves a broken song (Priority: P1)

A process saving successive song revisions is killed, either at a random moment or while it is held just before the
replace. On restart the song file is exactly one complete revision that the process wrote, it loads, and the last
revision the writer reported as accepted (or a later complete one) is what is on disk; a left-over temporary file is
never taken for the song (R8F40-AC01).

**Why this priority**: losing the last accepted version is the worst integrity failure a person can see.

**Independent Test**: the test starts its own program as a child writer in the test's temporary folder, kills it, then
reads the file, compares its hash with the set of revision hashes the child reported, loads it with the product song
reader and saves once more to show the folder is usable.

**Acceptance Scenarios**:

1. **Given** a child writing revisions in a loop, **When** it is killed at a seeded random delay (several rounds),
   **Then** the file's hash is one of the hashes of complete revisions the child wrote, not older than the last one it
   reported as accepted, and the file loads.
2. **Given** a child held just before the replace of revision 2, **When** it is killed, **Then** the file is revision 1
   byte for byte, the temporary file is left beside it and is not loaded, and the next save replaces the file correctly.

---

### User Story 3 - Two accepts on the same version: one wins, nothing is lost (Priority: P1)

Two proposals prepared against the same song revision are accepted at the same moment from two threads, through the
workspace service directly and through the single writer queue. Exactly one is stored; the other is refused as stale
and stores nothing; a person's edit is never overwritten silently (R8F40-AC02).

**Why this priority**: a lost edit is invisible until much later.

**Independent Test**: many rounds on the thread-safe in-memory workspace store; after each round the history holds
exactly one new version whose content is one of the two proposals, and the refused caller got the stale code.

**Acceptance Scenarios**:

1. **Given** two threads released together with requests on the same base token, **When** both commit, **Then** one
   commit succeeds, the other returns `ws.service.stale`, and the branch head is the winner's version.
2. **Given** a person's manual edit racing a non-person writer's change (the system actor) on the same branch,
   **When** the other writer wins, **Then** the person's call is refused stale with nothing stored and the person's
   request is returned to the caller unchanged, ready to re-apply (never merged or dropped silently); **When** the person
   wins, the other change is refused the same way. (Agents cannot commit to the main branch at all, so an agent race is
   not this scenario.)
3. **Given** the same race submitted through the writer queue, **When** both futures resolve, **Then** the same
   one-wins rule holds and the queue does not retry or rebase.

---

### User Story 4 - A failing write keeps the old file and reports why (Priority: P2)

An artifact write fails (full disk simulated at each step of the atomic writer, and real failures: the parent path is a
file, the target is a folder). The caller gets a typed error that names the path; the old file is byte-identical; no
temporary file and no success record are left (R8F40-AC03).

**Why this priority**: a silent half-written export or a record claiming success is a data-loss trap.

**Independent Test**: one case per writer step plus the real-failure cases, each checking the error code, the path in
the message, the old file's hash, the folder listing and that the test's success record is written only after a
successful save.

**Acceptance Scenarios**:

1. **Given** an existing file and a write failing at create, write, flush, backup or replace, **When** the save runs,
   **Then** the code is the documented one per step (create: `io.open`; write and flush: `io.write`; backup:
   `io.backup`; replace: `io.rename`), the message names the target,
   the old bytes are unchanged and no temporary file remains.
2. **Given** a target whose parent is a regular file, or a target that is an existing folder, **When** the save runs,
   **Then** it fails with a typed code naming the path, the folder (or file) is unchanged and no success record exists.

---

### User Story 5 - Malformed MIDI, MGL and JSON never crash or hang the reader (Priority: P2)

A corpus of malformed inputs - hand-written cases and systematic derivations of small valid samples (every truncation
point, single-bit flips at seeded positions, oversized chunk and string lengths, deep nesting, invalid UTF-8) - is fed
to the product's SMF reader, MGL parser and JSON parser. Each input ends with a typed error or a valid result, within a
per-input time bound, with no crash and no unbounded allocation (MAL).

**Why this priority**: imported files come from outside the product.

**Independent Test**: one case per format; each prints the number of inputs, typed errors, valid results and the
slowest input's time; a crash ends the test process (fails), a hang trips the per-input bound.

**Acceptance Scenarios**:

1. **Given** each malformed input, **When** it is parsed, **Then** the result is either a typed error with a non-empty
   code or a valid value, and parsing takes at most the per-input bound.
2. **Given** an input declaring a length far beyond its bytes (for example a track chunk of 4 GiB), **When** it is
   parsed, **Then** it is refused without allocating the declared size.

---

### User Story 6 - Stopping a child process leaves nothing behind (Priority: P2)

A child process that started a grandchild is stopped on a timeout; the grandchild is gone too. The product's command
runner, used many times with input text and discarded error output and with failing children, leaves no temporary
files (PROC).

**Why this priority**: orphaned processes hold song locks and files; leaked temporary files fill the disk.

**Independent Test**: the grandchild holds a named process lock; after the timeout kill the test can take the lock at
once (the grandchild ended). The runner case counts the files in the test's own temporary folder before and after.

**Acceptance Scenarios**:

1. **Given** a child that started a grandchild holding a named lock, **When** the test's timeout kills the child,
   **Then** the lock is free within a short bound.
2. **Given** 20 runs of the product runner with input text, discarded error output and a mix of zero and non-zero exit
   codes, **When** they finish, **Then** the temporary folder holds the same files as before.

### Edge Cases

- The kill lands before the child's first save: no song file exists; this round is reported as `no_file` and does not
  count as a pass for that round (at least the configured number of rounds must reach a file).
- The kill lands after a replace but before the child reported it: the file is a newer complete revision than the
  last reported one; accepted (complete, loads), counted as `newer_than_reported`.
- Two committers where the store's writer lock times out (`ws.store.busy`): the round is retried with the same base
  token, never with a refreshed one, so the stale rule is still exercised.
- A malformed input that the reader accepts as valid: allowed (a valid result), counted; the reader is not required to
  refuse every derived input.
- Named locks unavailable on a platform: the process-tree case reports skipped with the reason, never pass.
- A failing test leaves its temporary folder for diagnosis; a passing test removes what it created.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A fault map file `tests/reliability/fault-map.tsv` MUST list one row per fault with: row id, fault,
  component, acceptance id (R8F40-AC01..AC03, MAL, PROC, or the Round 3 / MG-1025 id it came from), covering tests
  (semicolon list of CTest names), status (`covered`, `gap`, `not_applicable`), reason (required unless `covered`) and
  review (`pending` or `confirmed:<reviewer>`).
- **FR-002**: The map MUST include the existing fault coverage of Round 3 storage and crash work (MG-558..567) and of
  the atomic writer (MG-1025) as rows naming their existing tests, besides the rows of this feature.
- **FR-003**: A map check test MUST fail when a named test is not in the CTest test list of the same build tree, when a required acceptance id has no
  covered row, when a row is malformed, or when a non-covered row has no reason; it MUST print counts of rows by status
  and by review state. The author of a row never sets `confirmed:`; rows start `pending`.
- **FR-004**: Crash save (AC01): a child process writes successive complete song revisions through the product's atomic
  writer and reports each accepted revision's hash; the test kills it at 20 seeded random delays (20-400 ms after
  the first reported save; at least 15 rounds must reach a file) and once while it is held before the replace; after each kill the file MUST be a complete revision the child wrote, not
  older than the last reported one, loadable by the product song reader; the temporary file is never loaded; a further
  save succeeds.
- **FR-005**: Concurrency (AC02): two threads commit requests prepared against the same base token on the thread-safe
  in-memory workspace store, through the service and through the writer queue, for many rounds; exactly one MUST
  succeed per round, the other MUST get `ws.service.stale` and store nothing; the branch history MUST hold only winners;
  a person's refused edit is reported, never merged or dropped silently.
- **FR-006**: Write failure (AC03): the atomic writer failing at each step, and real failures (parent is a file, target
  is a folder), MUST return the documented typed code with the path in the message, leave the old bytes unchanged and
  leave no temporary file; the test's success record (a file written beside the target only after the save returned success) MUST not exist after a
  failed save.
- **FR-007**: Malformed corpus (MAL): hand-written and derived malformed SMF, MGL and JSON inputs MUST each end in a
  typed error or a valid result within a per-input time bound of 2 s measured in the test (an endless loop is caught by the
  600 s test timeout), never a crash; declared lengths beyond the
  input MUST not cause allocation of the declared size.
- **FR-008**: Process cleanup (PROC): a child that started a grandchild and is killed on timeout MUST leave no
  grandchild (its named lock becomes free within 10 s); 20 runs of the product command runner MUST leave the test's
  temporary folder as it was.
- **FR-009**: All reliability cases MUST be registered as one test family (so each case has its own temporary folder
  under the build tree), with ASCII names `core.r8_reliability_<case>` (the two map checks, which read the build tree's CTest list, are
  named `governance.r8_fault_map` and `governance.r8_fault_map_planted` so the Qt-free core presets skip them), and MUST create files only inside that folder;
  a passing case removes what it created.
- **FR-010**: The tests MUST use only the product's Qt-free libraries and the test harness: no Qt, no network, no
  provider, no registry or machine-wide setting, and they kill only processes they started.
- **FR-011**: A real product defect found by these tests is recorded in the feature's evidence as a finding for the
  owning area (F08 by request), and a `gap` row with that reason is added to the map; the test prints the known defect as a `FINDING` line
  limited to that exact case (any other occurrence still fails), so it is never hidden and never weakens other checks.

### Key Entities

- **Fault map row**: id, fault, component, acceptance id, covering tests, status, reason, review state.
- **Reliability case**: one registered test of the family, with its temporary folder and its printed counts.
- **Revision report**: the hash of each revision the crash child says it saved, in order.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The map check passes on the shipped map with AC01, AC02, AC03, MAL and PROC each covered by at least one
  registered test, and refuses 5 of 5 planted bad maps with the row named.
- **SC-002**: In at least 20 kill rounds (at least 15 reaching a file), 100% of song files after a kill are complete
  revisions the writer produced, none older than the last accepted one, all loadable.
- **SC-003**: In at least 200 concurrent rounds per path (service and queue), exactly one commit succeeds in 100% of
  rounds and the other is refused stale with no extra version stored.
- **SC-004**: 100% of write-failure cases (5 injected steps; 2 real failure kinds - parent is a file, target
  is a folder - through 2 product callers, the project save and the MIDI file writer) return the documented code with the path
  and leave the old file byte-identical and no temporary file.
- **SC-005**: At least 1,000 malformed inputs across the three formats, 0 crashes, 0 inputs over the time bound.
- **SC-006**: The grandchild is gone within 10 s of the kill in 100% of runs; 0 leftover temporary files after 20 runner
  calls.

## Assumptions

- "Workspace write" in AC01 is covered for the Qt-free song file path by this feature and for the SQLite workspace by
  the existing Round 3 crash tests (MG-558..562), which the map names; no new SQLite test is added here.
- Disk full is simulated through the atomic writer's documented test switch and through real system failures; no
  real disk is filled and no volume is created.
- Kills are process kills only; no power cut or device flush failure is claimed.
- The per-input time bound of 2 s is generous for inputs of at most 64 KiB on the development machine.
- Reviewer confirmation of map rows is a later independent step (QA); this feature ships every row `pending`.
