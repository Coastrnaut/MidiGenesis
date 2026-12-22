# Feature Specification: Paid block end check (MG-1333)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1333-mg-1333-privacy-provider-song-workspace-operator-create`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1333 (source CAP-0047, unit R-IDEA-43902, drafted by research; started under owner decisions 311 and 323).
Capability: "automate paid block end check" for the operator on the song workspace of a paid batch. Behaviour: flags,
checkpoint summary, tally, model pin and songs hash are checked, hash-only. Ledger acceptance: "On wholly synthetic block,
independently compare registered options, attempts, model IDs and artifact hashes. Plant swapped output with preserved
count." Planted fault of the source row: checking song contents instead of hashes. Test name from the ledger source:
`backlog.cap_0047.ac01_automate_paid_block_end_check`.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization (decisions
311 and 323), not owner approvals.

- Q: Where does the end check put its report? → A: Printed on standard output; with `--out FILE` also written to FILE,
  which must lie outside the block folder (a path inside it is refused with `factory.endcheck_out`, nothing written).
- Q: Does the check also cover songs delivered from the block into album folders (factory post and deliver)? → A: No;
  it covers the block folder only (plan, attempts, replies, joined texts). Delivered song folders keep their own hash
  check (`factory state`). This is the smallest testable reading of "songs hash".
- Q: Does a failing check stop the other checks? → A: No; all four checks always run and every failing cell is listed;
  the exit code is 5 when any fails.
- Q: How is an interleaved batch (several run folders under one order plan) checked? → A: One run folder per command;
  an interleaved batch is checked folder by folder, and each report stands alone.
- Q: Which attempts are compared by the options and model checks: only the last one per cell, or all? → A: Every attempt
  folder of every cell (earlier attempts of a rerun included), so a rerun with other settings is caught; the tally uses
  the last attempt only.

## Who runs what

- **Operator-run, never by an agent**: the paid block itself (a factory batch with real sends, consent and spend). An agent
  never starts, resumes or reruns a paid block and never contacts a provider for this feature.
- **This feature (agent-buildable)**: a read-only end check that a person (or the lead) runs on a block folder after the
  block has finished, and its tests on wholly synthetic block folders made with the mock route. The check sends nothing,
  reserves nothing, spends nothing and changes no file of the block.

## Background

The research end-check list for paid blocks (common checks K01..K15 of the RC1 supplement) was carried out by hand:
compare each run line with its registered line flag by flag, read the checkpoint summary (replayed, refused, uncertain,
dispatched without result), count the cells, confirm every dispatch and answer named the pinned model, and re-hash every
song listed in the index without opening it. The product's paid batch driver is now the factory run folder (owner
decision 201: the plan is approved once; every cell's brief and request hash, the arm, N and the caps are recorded in
the folder's plan). Each attempt of a cell has its own record with its request hash, the model pinned and served, its
state and the sha256 of its reply. Nothing checks all of these together, from the files themselves, once a block ends.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One command says whether a finished block is clean (Priority: P1)

A paid block has finished. The operator runs the end check on its folder and gets one report: for each check (options,
attempts and tally, model pin, artifact hashes) pass or fail, with the cells that failed and why. The report is written
next to nothing in the block folder; it is printed or written to a path the operator names outside the block.

**Why this priority**: it replaces a long hand check that decides whether a paid block's songs can be used.

**Independent Test**: a synthetic block folder made with the mock route (3 cells, every cell replied) passes every check;
the report lists 4 checks, all pass, and the block folder is byte-identical before and after.

**Acceptance Scenarios**:

1. **Given** a finished synthetic block whose every attempt matches its plan, **When** the end check runs, **Then** every
   check passes, the tally says 3 cells, 3 replied, 0 uncertain, 0 failed, 0 not run, and the exit code is 0.
2. **Given** the same block, **When** the end check runs, **Then** no file in the block folder is created, changed or
   removed, and nothing is sent.
3. **Given** a folder that is not a factory run, **When** the end check runs, **Then** it is refused with
   `factory.run` and no report claims a pass.

---

### User Story 2 - The checks compare independently, from the files (Priority: P1)

Each check reads its own inputs and never trusts a summary written by the runner: the registered options and request
hashes come from the plan, the attempts from the attempt folders on disk (not from the status table), the model pin from
the plan's arm and each record's served model, and the artifact hashes by re-hashing each reply file. Where the runner's
own summary (status table, counts) disagrees with what the files show, the check fails and names the difference.

**Why this priority**: the ledger acceptance asks for independent comparison; a check that copies the runner's own counts
would pass a broken block.

**Independent Test**: plant each fault in a copy of the clean synthetic block, one at a time; each is caught by exactly
the check that owns it.

**Acceptance Scenarios**:

1. **Given** two cells' reply files swapped (the count of replies is unchanged), **When** the end check runs, **Then** the
   artifact-hash check fails for both cells, naming each cell and "reply does not hash to its recorded sha256", and the
   exit code is not 0.
2. **Given** an attempt record whose request hash differs from the plan's hash for that cell, **When** the end check runs,
   **Then** the options check fails for that cell.
3. **Given** an attempt whose served model differs from the pinned model, **When** the end check runs, **Then** the model
   pin check fails for that cell (a mock block names its mock model; it still must equal the pin).
4. **Given** a cell with an attempt left sending or recovered as uncertain, or a cell with no attempt, **When** the end
   check runs, **Then** the attempts check fails and the tally counts it under uncertain or not run.
5. **Given** a status table whose counts differ from the attempt folders, **When** the end check runs, **Then** the
   attempts check fails with "runner summary differs from the attempt folders".

---

### User Story 3 - Hash-only: song contents are never opened (Priority: P2)

The check reads reply and song files only as bytes to hash them. It never parses, decodes, plays or shows a reply, plan
or song, and the report holds hashes, cell numbers, states and codes only, never content.

**Why this priority**: research must stay blind to song contents during the runs (K15); the source's planted fault is a
check that opens song contents.

**Independent Test**: a synthetic block whose reply files are not valid text or JSON (random bytes with recorded hashes)
still passes the hash check; the report contains no byte of any reply.

**Acceptance Scenarios**:

1. **Given** reply files of arbitrary bytes whose sha256 equals the recorded value, **When** the end check runs, **Then**
   the artifact-hash check passes (contents are not interpreted).
2. **Given** any block, **When** the report is written, **Then** it contains no reply text, brief text, prompt or song
   content; only paths relative to the block, hashes, states, codes and counts.

### Edge Cases

- A cell with several attempts (an explicit `factory rerun`): only the last attempt is the cell's outcome; earlier
  attempts must each have an ended or recovered state, and every attempt's request hash must equal the plan's.
- A held cell (`factory.seam_unresolved`) or a joined reply: the joined text's recorded sha256 is checked as well as the
  reply's; held counts as its own tally state, not as replied.
- A record without a reply hash for a replied state is a hash failure ("replied without reply_sha256").
- An attempt folder whose record cannot be read is an attempts failure (never skipped).
- A pilot block waiting for release: cells not released are "not run (pilot)"; they do not fail the attempts check when
  the plan's pilot marks them.
- Old records (written before the model pin field, MG-3798): the served model is compared with the arm's model in the
  plan instead; a missing stored field takes the old route.
- A live runner still holds the block's runner lock: the end check refuses with `factory.runner_busy` (the block has not
  finished); nothing is read further.
- A path in a record or index that leaves the block folder, or names a holdout folder, is refused and reported, never
  hashed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer a read-only block end check for one factory run folder that produces one report
  (schema `mg.factory.endcheck/1`) with four checks: `options`, `attempts`, `model_pin` and `artifacts`, each pass or
  fail, with the failing cells and a reason code per cell.
- **FR-002**: `options` MUST compare, for every attempt of every cell, the attempt record's request hash, arm label,
  assigned route (and that the route actually used matched it) and seed with the plan's row and arm, and MUST require
  one flag set (route identity) for every attempt of the block, equal to the block envelope's flags when the envelope
  exists; any difference fails that cell.
- **FR-003**: `attempts` MUST read the attempt folders on disk, count each planned cell exactly once by its last attempt
  (replied, held, refused, failed, uncertain, not run, not run (pilot)), fail any cell left sending or uncertain or
  without an attempt (except pilot cells not released), and compare that tally with the runner's own checkpoint summary:
  its status table (state and attempt count per cell) and its event log (every send start has an end or a recovery line
  for the same cell and attempt); any difference fails with "runner summary differs from the attempt folders".
- **FR-004**: `model_pin` MUST compare the served model of each ended attempt that names one (an attempt still sending
  or refused before any answer names none and is left to `attempts`) with its pinned model (the plan's arm model for
  records without a pin) and fail every difference; a mock attempt in a non-mock arm fails too.
- **FR-005**: `artifacts` MUST re-hash every reply file (and joined file) of every ended attempt and compare it with the
  sha256 recorded in that attempt's record; a missing file, a missing recorded hash for a replied attempt or a different
  hash fails that cell.
- **FR-006**: The check MUST be hash-only: reply, joined, brief and song files are read only as bytes for hashing,
  never parsed or shown, and the report MUST hold no content of them.
- **FR-007**: The check MUST NOT write, create, rename or remove any file in the block folder, MUST NOT take the runner
  lock, and MUST refuse (`factory.runner_busy`) while a live runner holds it.
- **FR-008**: The check MUST send nothing, reserve nothing and contact no provider; it needs no consent because nothing
  leaves the machine.
- **FR-009**: Records written before a field existed MUST take the old route (for example no model pin: the arm model;
  no joined part: only the reply is hashed); a missing field never counts as a pass of a check that needs it when the
  record's own state requires it (a replied record without `reply_sha256` fails).
- **FR-010**: The exit code MUST be 0 when every check passes, 5 when any check fails (report written first), and 2 with
  a code for a usage error (`cli.usage`), a folder that is not a factory run (`factory.run`), a live runner
  (`factory.runner_busy`) or an `--out` file inside the block (`factory.endcheck_out`). All four checks always run; a
  failure in one never skips another.
- **FR-011**: The report MUST be printed on standard output and, with `--out FILE`, also written to FILE; a FILE inside
  the block folder MUST be refused with `factory.endcheck_out` before anything is written.
- **FR-012**: The check covers one run folder per command; delivered song folders outside it are not read.

### Key Entities

- **Block**: one factory run folder: its plan (`run.json`), its attempt folders (`cells/<cell>/attempt-<k>/`), its status
  summary and its event log.
- **End check report** (`mg.factory.endcheck/1`): run label, plan sha256, the four checks with pass/fail and failing cells
  (cell, attempt, code), the tally per state, and the checker version.
- **Tally**: planned cells counted once each by their last attempt's state.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a clean synthetic block, 4 of 4 checks pass and the block folder's file list and hashes are identical
  before and after the check.
- **SC-002**: Each of the 5 planted faults is caught by its own check in 100% of runs, and the other three checks still
  pass: swapped replies with preserved count -> `artifacts`; request hash changed -> `options`; served model changed ->
  `model_pin`; cell left sending -> `attempts`; status table changed -> `attempts`.
- **SC-003**: A block of reply files with arbitrary bytes passes the hash check, and the report contains 0 bytes of any
  reply.
- **SC-004**: An operator gets the whole end-of-block verdict from one command instead of the 15-item hand check list.

## Traceability

- Ledger acceptance "independently compare registered options, attempts, model IDs and artifact hashes" -> FR-002..FR-005,
  User Story 2, SC-002. "Plant swapped output with preserved count" -> User Story 2 scenario 1, SC-002. Source "hash-only"
  and planted fault "check opening song contents instead of hashes" -> FR-006, User Story 3, SC-003.

## Assumptions

- "Paid block" means one factory run folder (the product's paid batch driver since owner decision 201). The older
  real_validation run lines (a test tool) are not covered; their checks stay as written in the research checklist.
- "Song workspace" in the capability label is the place a paid batch keeps its songs, here the block folder; the studio's
  song workspace database is not read.
- Spend and caps (K06, K07) are already reported by the factory's own spend rule; this check reports the block's tally
  and leaves money totals to that rule. Binary custody (K09), lock order (K08) and time stops (K13) are operator process
  checks outside the block folder and are not part of this feature.
- The synthetic block is made by the existing mock route; mocks never count as real models, and a mock block's report
  says route mock.
