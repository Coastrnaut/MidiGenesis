# Feature Specification: Interleaved, order-seeded factory runs (MG-3690)

**Feature Branch**: `feat/mg-3690-factory-interleaved-order`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Ledger MG-3690 (round 10, research check 12, the X4 plan). "A run plan may declare interleave with an order
seed; cells of all arms run in the seeded interleaved order; each cell records its position in the posted order and the
seed; the envelope pins the order hash; a resume continues in the same order; planted tests show byte-identical order for
the same seed and a different order for a different seed." Predecessors: MG-3656 (the factory batch runner) and MG-3679
(the arm evidence envelope).

## Meaning of "arm" and "run"

A factory run folder holds one factory arm label (route, prompt sheet, model, CLI version) and one pool of cells (MG-3656).
Comparing two arms means two run folders. Today the person runs them one after the other, so the time of day, the
provider's load and the usage window differ between the arms. An **interleaved run** sends the cells of several run
folders in one seeded, mixed order, so no arm gets all the early or all the late sends.

## Clarifications

### Session 2026-12-17

Autonomous run: each answer is the recommended default, recorded as a reversible decision.

- Q: Which exit code does `factory interleave` return? → A: The same codes as `factory run`: 0 when every position
  is done, 3 when a cell is open (pending, uncertain or failed), 4 when paused (including the cap), 5 when stopped, and 2
  when refused. A halt returns the halting run's code.
- Q: Which programs offer the command? → A: Every program that offers `factory run` (midigenesis, with the mock route,
  and midigenesis_ws, with the CLI route). Each run resolves its own arm's route there. A route the host lacks is
  refused with `factory.route_unavailable` at that run's first position.
- Q: When does a resume move past a cell that was left uncertain? → A: At once. Its position counts as handled (it
  has an attempt), and it is never resent. The exit code is 3 while it stays open; `factory rerun` on its run settles
  it.
- Q: What does the order hash cover? → A: The canonical JSON of `{order_seed, positions}`, where positions are
  `[{position, run, cell}]`, so two plans with the same runs, cells and seed share the hash. The plan's sha256 is
  recorded beside it.
- Q: Can a run folder of an interleave be run alone with `factory run`? → A: Yes. Its pin keeps the interleave facts,
  and each record still gets its order stamp. The interleave then skips that cell's position, because the cell already
  has an attempt. The person loses the mixed order for those cells, and the records show that.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan an interleaved order and see it before anything is sent (Priority: P1)

A researcher writes an interleave plan that names 2 to 16 runs (each run: a name, an arm file, a pool file and a run
folder) and an order seed. The planning step pins every run folder with the interleave facts, writes the order (every
position with its run and cell) and prints the hash of each run's plan, which the person approves per run. Nothing is
sent.

**Why this priority**: The order must be fixed and inspectable before any send. Consent covers it.

**Independent Test**: Plan the same interleave twice from fresh folders with the same seed and compare the order files.
Then plan with another seed and compare again. Both use the mock arm on dev fixtures.

**Acceptance Scenarios**:

1. **Given** an interleave plan with seed S over two runs of 3 cells each, **When** it is planned with `--dry-run`,
   **Then** an order of 6 positions is written, each run folder's plan holds the seed, the order hash and its cells'
   positions, and nothing is sent.
2. **Given** the same plan in fresh folders, **When** it is planned again, **Then** the order file is byte-identical.
3. **Given** the plan with seed S+1, **When** it is planned, **Then** the order differs.
4. **Given** a plan with one run, 17 runs, two runs with the same name or folder, a missing seed or an unknown field,
   **When** it is planned, **Then** it is refused with `factory.interleave` and nothing is written.

### User Story 2 - Send the cells in the interleaved order (Priority: P1)

The researcher runs the interleave. Cells are sent one at a time in the order's positions, each as the first attempt
of its own run folder, through that run's usual gates: consent, the usage guard, the PAUSE and STOP files, and the
record written before the send. Each attempt record names its position, the seed and the order hash. Each run's envelope
pins the seed and the order hash.

**Why this priority**: This is the ledger acceptance: cells of all arms run in the seeded interleaved order.

**Independent Test**: Run a two-arm mock interleave. Each record's position matches the order, and send start times
follow the positions. Each envelope names the order hash.

**Acceptance Scenarios**:

1. **Given** a planned interleave and both runs approved, **When** it runs, **Then** every cell is sent once in
   position order, and each record carries `order {seed, position, order_sha256}`.
2. **Given** a run whose consent is missing (a subscription route), **When** its first position comes up, **Then** the
   interleave stops there with that run's refusal, and nothing more is sent.
3. **Given** a finished interleave, **When** each run's envelope is checked, **Then** its parameters hold
   `order_seed` and `order_sha256`, and the envelope check passes.

### User Story 3 - Resume in the same order (Priority: P1)

An interleave stops: the cell cap, a pause, a stop, a spend refusal or an interrupted runner. When the researcher
starts it again with the same plan, it continues from the first position that has no attempt, in the same order.

**Why this priority**: A long X4 run will stop and resume. The order must survive that.

**Independent Test**: Run with `--cap-cells 2`, then run again. The positions sent across both invocations are
1..N in order, with no cell sent twice.

**Acceptance Scenarios**:

1. **Given** an interleave stopped after 2 of 6 positions, **When** it runs again, **Then** positions 3..6 are sent in
   order, and positions 1 and 2 are not sent again.
2. **Given** a changed plan (another seed, another run, a changed pool) in the same output folder, **When** it runs,
   **Then** it is refused with `factory.order_changed` (or the run's own `factory.mixed`), and nothing is sent.
3. **Given** an attempt left `sending` by a dead runner, **When** it resumes, **Then** that cell is uncertain and is not
   resent (MG-3669 rule). The interleave goes on to the next position, and the cell is reported as open.

### Edge Cases

- A halt from any run (pause, stop, spend refusal, rate limit, cap) stops the whole interleave at that position. Later
  positions of other runs are not sent, and nothing switches to another run's route.
- A run folder planned earlier without interleave, or by another interleave, is refused (`factory.mixed`).
- A cell rerun stays on `factory rerun --cell N` of its own run. Its record keeps the same position.
- Interleave plans have no pilot. `--pilot` is refused with `factory.interleave`.
- The output folder and every run folder must not be in MidiGenesis-out (`factory.out_repo`, the MG-3656 rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An interleave plan file (`mg.factory.interleave/1`) MUST hold exactly `schema`, `order_seed` (a whole
  number 0..2^63-1) and `runs`: 2..16 entries of exactly `{name, arm, pool, run}`. Names are 1..64 characters from
  letters, digits, `-` and `_`. Names and run folders are unique, and paths are relative to the plan file. Any other
  shape is refused with `factory.interleave`.
- **FR-002**: The order MUST be one seeded permutation of every (run, cell) pair, taken from the canonical plan order:
  runs in plan order, and cells in each pool's order. It is a function of the seed and those pairs only, so the same
  plan gives byte-identical order on every host. The order file (`mg.factory.order/1`) MUST hold the seed, the plan
  file's sha256, every run's name and pool sha256, the positions (1..N, each `{position, run, cell}`) and
  `order_sha256`: the sha256 of the canonical JSON of the seed and positions.
- **FR-003**: Planning MUST pin every run folder's plan (`run.json`) with `interleave {name, order_seed,
  order_sha256, positions: [{cell, position}]}`. The pin is part of the plan hash that consent approves (owner decision
  201). A run folder whose plan differs (no interleave, another interleave, another arm or pool) is refused with
  `factory.mixed`, and nothing is written.
- **FR-004**: `factory interleave --plan FILE --out DIR` MUST send the cells one at a time in position order. Each
  send is the first attempt of its cell in its own run folder, through that run's gates (consent, usage guard, PAUSE
  and STOP, record before send, no resend). A position whose cell already has an attempt is skipped.
- **FR-005**: Each attempt record of an interleaved run MUST carry `order {seed, position, order_sha256}`. This holds
  for the first attempt and for any later `factory rerun`. The order, progress and stamp files hold run names, cell
  numbers, positions, states, codes and hashes only: no brief, prompt or reply text.
- **FR-006**: Each run's envelope (MG-3679) MUST pin `order_seed` and `order_sha256` in its parameters when the run is
  interleaved.
- **FR-007**: Any halt from a run (paused, stopped, the cap, a spend refusal, a rate limit, a refusal such as
  `consent.required`) MUST stop the interleave at that position with that run's code and exit code. The next
  invocation resumes at the first position without an attempt. A cell left open (uncertain, failed or held, exit 3)
  is not a halt: the interleave goes on, and the final exit code is 3.
- **FR-008**: A second invocation MUST recompute the order from the plan and compare it with `DIR/order.json`. Any
  difference is refused with `factory.order_changed`, and nothing is sent.
- **FR-009**: `--dry-run` MUST plan and write the order, print each run's plan sha256 and the order sha256, and send
  nothing. `--cap-cells N` MUST bound the sends of one invocation across all runs.
- **FR-010**: `DIR/progress.tsv` MUST get one line per position handled in this invocation, in send order:
  position, run, cell, state and code. It is written after the run's record.
- **FR-011**: Tests MUST use the scripted mock route and dev fixtures only. Nothing reaches a model.

### Key Entities

- **Interleave plan**: the seed and the runs (name, arm, pool, run folder).
- **Order**: the seeded positions over every (run, cell) pair, and the order hash.
- **Interleave pin**: a run folder's part of the order, in its plan, so consent covers it.
- **Order stamp**: an attempt record's `{seed, position, order_sha256}`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The same plan and seed give a byte-identical order file in 2 out of 2 fresh plans. A different seed
  gives a different order (planted test).
- **SC-002**: In a two-arm mock interleave, 100% of attempts carry the position the order gives them, and sends start
  in position order.
- **SC-003**: A capped run followed by a resume sends every position exactly once, in order (0 duplicates).
- **SC-004**: Every run envelope of an interleave names the same order hash as the order file, and the envelope check
  passes.
- **SC-005**: A changed plan in the same output folder is refused, with 0 sends.

## Assumptions

- Sends are one at a time (no parallel jobs), so the start order is exactly the position order. X4's runs are small
  enough for this.
- The per-run commands (status, watch, rerun, consent, usage, pause, stop) work unchanged on each run folder of an
  interleave.
- The order algorithm is fixed for `mg.factory.order/1`. Changing it needs a new schema version.
- Owner decisions 195, 201 and 207 and the MG-3656 and MG-3669 runner rules hold unchanged.
