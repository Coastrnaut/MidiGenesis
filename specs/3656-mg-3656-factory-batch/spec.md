# Feature Specification: Song factory batch runner over Create (MG-3656)

**Feature Branch**: `feat/mg-3651-factory-batch`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3656 Song factory batch runner over Create, N songs per arm. Owner decisions 195 ('make
create fully implement the song factory') and 197. AC-1: `midigenesis factory run --arm ARM --pool POOL` runs N Create
calls with bounded concurrency, PAUSE/STOP files, the 12-13 usage guard (5-hour pause, 79% weekly stop) and stop on a
spend refusal. AC-2: a cell (brief, seed, arm) re-runs only as the same cell with an attempt number, never a silent
resend; prior attempts are kept. AC-3: multi-turn replies are joined (join_turns) and flagged. AC-4: resumable after
interruption; dry-run plan mode makes no call. AC-5: tests with a fake claude and a mock provider."

## Meaning of "arm" (mapping)

The song factory proposal (decision 195) calls the pair route x prompt sheet an "arm". In this feature that pair is the
**factory arm label**: route (`cli`, `api` or `mock`), prompt-sheet id and version, model, effort and, for the CLI, the
CLI version. One factory run has exactly one factory arm label. MG-3651's **experiment arm** keeps the ledger meaning (one
plan template over items, read together); songs made under two factory arm labels are always two experiment arms there.
The round 8 review fixed this mapping.

## Clarifications

### Session 2026-12-17

Autonomous run: each question was resolved with the recommended default (reversible lead decision under the standing
rule) and recorded here.

- Q: When is a seam "undecidable"? → A: When neither the repeat rule nor the line-end rule applies and the earlier turn
  ends in a space or tab (the harness would have glued two words or two statements without knowing which); those cells
  are held (FR-011). A turn with no text (empty or blank) is not a seam: it is left out, and a reply with one text turn
  is delivered unchanged with no join (parity checklist row 91: seven industrial songs were delivered that way).
- Q: What is the cell seed used for, since Create has no seed of its own? → A: It is recorded in the cell record and the
  request identity for MG-3653's seeded briefs; the Create request bytes do not include it (FR-002, FR-004).
- Q: Do the usage guard and consent apply to the mock route? → A: No: the mock is not the subscription; its records say
  `mock: true` and never count as model evidence. The guard applies to `cli`; `api` will use MG-3655's budget journal
  (FR-009, FR-013).
- Q: How does a run get its mock replies? → A: From a scripted mock file `mg.factory.mock/1` named in the arm (`mock`
  field): one entry per cell number or a default, each a reply text, a list of turns, or a failure kind and code
  (FR-013).
- Q: How many sends may be in flight under the CLI guard? → A: The configured jobs, but each CLI send needs a reading
  taken after the previous send started, so in practice one at a time until MG-3662; the runner never queues a send past
  a refusal (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Make N songs with one command, safely (Priority: P1)

A music operator has a pool of briefs (number, title, the sentence for Create, seed) and wants a song for each through the
same route and prompt sheet. They plan the run, read the exact outbound text of the first cell, give consent, and start
it. The runner sends at most the configured number of Create calls at a time, writes every cell's record before the send
and again before anything is shown, and keeps every reply in the run folder.

**Why this priority**: This is the factory itself (owner decision 195): the 400 songs were made by private scripts; now
the app makes them.

**Independent Test**: With the mock route, plan a four-cell pool, run it with two jobs: four records with replies, never
more than two sends at once, and a run status of done.

**Acceptance Scenarios**:

1. **Given** a valid arm and pool, **When** the operator plans the run, **Then** the run folder holds the pinned arm
   label, the pool hash and every cell's request hash, and the plan prints the exact bytes of cell 1; nothing is sent.
2. **Given** a planned run with consent, **When** it runs with jobs 2, **Then** at most 2 sends are in flight at any time
   and every cell ends with an attempt record (state `replied`, `held`, `refused`, `failed` or `uncertain`).
3. **Given** a run whose CLI route has no recorded consent, **When** it runs, **Then** nothing is sent and the refusal is
   `consent.required`.

---

### User Story 2 - Guards: PAUSE, STOP, usage, spend (Priority: P1)

The window and the weekly limit are shared with every session. The runner honours a PAUSE file and a STOP file in the run
folder before each cell starts. Before every CLI send it re-reads the usage reading the person typed in: a reading that is
missing, older than 10 minutes or taken before the last send started pauses the run with a named reason (no send); a
five-hour reading at or above the pause limit (95% by default, configurable lower) pauses; a weekly reading at or above
79% stops. A spend, credit, login or usage-limit refusal from the route stops the run and names the cell. A rate limit
(429) pauses the run; it never switches route.

**Why this priority**: The owner's 12-13 guards and the no-silent-fallback rule; the round 8 review made the stale-reading
pause an explicit requirement.

**Independent Test**: With the fake claude, a fresh reading lets cell 1 send; cell 2 then pauses `factory.usage_stale`
because the reading is older than cell 1's send start; a new reading lets cell 2 send. A fake usage-limit reply stops
the run with nothing else sent.

**Acceptance Scenarios**:

1. **Given** a PAUSE file, **When** the runner would start a cell, **Then** no cell starts and the run status is
   `paused (pause file)`; removing it (or `factory resume`) and running again continues.
2. **Given** a STOP file, **When** the runner would start a cell, **Then** it stops; nothing more is sent.
3. **Given** no reading or a stale one, **When** a CLI cell would start, **Then** it pauses with
   `factory.usage_unknown` or `factory.usage_stale` and sends nothing.
4. **Given** a weekly reading of 79% or more, **When** a CLI cell would start, **Then** the run stops
   (`cli.usage.weekly_stop`).
5. **Given** a route refusal for spend, credit, login or usage limit on cell k, **When** it arrives, **Then** cell k's
   attempt is `refused` with the code, the run stops, and no other cell starts.
6. **Given** a 429 on cell k, **When** it arrives, **Then** cell k is `refused` (rate limited), the run pauses, and the
   same route is used when the run continues.

---

### User Story 3 - Same cell, new attempt; never a silent resend (Priority: P1)

A cell whose send started but whose result was never recorded (the program was killed) is `uncertain`; a later run skips
it. The operator can re-run a cell only on purpose: `factory rerun --cell N` makes attempt n+1 of the same cell (same
brief, seed, arm label and settings) beside attempt n, which is kept.

**Independent Test**: Plant a cell whose attempt record says `sending` with no result; run: it is listed `uncertain` and
not sent; `rerun` writes attempt 2 beside attempt 1.

**Acceptance Scenarios**:

1. **Given** a cell with a `sending` record and no result, **When** the run continues, **Then** that cell is `uncertain`
   and nothing is sent for it.
2. **Given** `factory rerun --cell 2`, **When** run, **Then** `cells/002/attempt-2` exists beside `attempt-1`, with the same
   request hash.
3. **Given** a finished run, **When** run again, **Then** no cell is sent again.

---

### User Story 4 - Multi-turn replies are joined and flagged (Priority: P2)

Some replies arrive in more than one assistant turn (industrial: 31 of 200). The raw turns stay as they came (attempt 1).
A join derivative is made with the factory's seam rule: repeated lines at the seam are removed, a seam at a line end joins
there, a line cut in two is joined; each seam's kind is recorded, the join has its own hash and names the reply's hash. A
seam the rule cannot decide is left unjoined and the cell is `held` (`factory.seam_unresolved`).

**Independent Test**: Three planted turn pairs give the three seam kinds; the raw reply bytes are unchanged; an ambiguous
pair is held.

**Acceptance Scenarios**:

1. **Given** a two-turn reply, **When** recorded, **Then** the record says `turns: 2`, `joined: true`, the seam kind and
   the join's sha256, and `reply.txt` is unchanged.
2. **Given** an undecidable seam, **When** recorded, **Then** the cell is `held` with `factory.seam_unresolved`.

---

### User Story 5 - Plan and dry run send nothing (Priority: P1)

`factory plan` and `factory run --dry-run` make no call: they write or check the run folder, list every cell's hashes and
print the exact bytes of cell 1.

**Independent Test**: A dry run with a counting route sees zero route creations and zero sends.

### Edge Cases

- A pool with a duplicate number or title, an empty brief, or more than 9,999 cells: refused at plan time.
- A pool or arm changed after planning: refused `factory.mixed` (arms never pool, and a run never mixes pools).
- A run folder planned by another factory arm label: refused `factory.mixed`.
- A reply that is empty or not text: the attempt is `failed` with the reason; never resent.
- Jobs outside 1..16: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis factory plan --arm ARM.json --pool POOL.json --run DIR` pins the factory arm label, the pool
  sha256 and the settings in `DIR/run.json`, writes each cell's request hash, prints one line per cell and the exact
  bytes of cell 1, and sends nothing.
- **FR-002**: The factory arm (`mg.factory.arm/1`) holds the route (`cli`, `api`, `mock`), the prompt sheet (`create-v1`
  today: MG-3589's built-in Create request; MG-3654 adds others), model, effort, max output tokens, the five-hour pause
  limit (1..95, default 95) and, for the CLI, the CLI version. The label is the sha256 of these fields. The pool
  (`mg.factory.cells/1`; lead decision: renamed from mg.factory.pool/1, which is MG-3653's brief pool) holds cells:
  number (1..9999, unique), title (unique), brief (the Create sentence, 1..4000 characters), seed. The commands also
  read an MG-3653 brief pool (`mg.factory.pool/1`, after its own check): each brief becomes a cell (number, title,
  seed, and as the Create sentence "Create a song from this brief." plus MG-3654's brief block); `run.json` pins the
  file's sha256 (`pool_sha256`) and schema (`pool_schema`). Any other schema is refused (`factory.pool_schema`); a
  shape is never guessed.
- **FR-003**: `midigenesis factory run --arm ARM.json --pool POOL.json --run DIR [--jobs N] [--cap-cells N] [--dry-run]`
  plans the run if it is new (FR-001) and then runs each cell that has no attempt yet, in number order, at most N (1..16,
  default 8; owner decision 200 parity, MG-3668 owns the concurrency proof) at a time. A run whose pinned label, pool or settings differ from the given ones is refused
  `factory.mixed`.
- **FR-004**: Each cell's request is MG-3589's Create request for its brief, one user turn, no tools, built by the same
  code as Create (N=1); a cell record equals an N=1 call record plus the run and cell ids.
- **FR-005**: Before a send, `cells/NNN/attempt-K/record.json` is written and flushed with state `sending`, the time, the
  arm label, the request sha256 and the route identity. After the send, the reply (`reply.txt`, raw stream when the
  route gives one) is saved and the record is rewritten with the outcome, usage, stop reason, turns and the reply
  sha256, before the cell's line is printed.
- **FR-006**: A cell with a `sending` record and no outcome is `uncertain`; a run skips it and lists it. Nothing is ever
  resent automatically.
- **FR-007**: `midigenesis factory rerun --run DIR --cell N` makes attempt K+1 of cell N with the same request (its hash
  must match) beside attempt K, which is kept. It passes the same guards.
- **FR-008**: Before each cell starts: a `STOP` file in the run folder stops the run (`factory.stop_file`); a `PAUSE`
  file pauses it (`factory.pause_file`).
  `factory pause|resume|stop --run DIR` create or remove these files. Pause and stop are durable run states in
  `status.json`.
- **FR-009**: Before every CLI send the runner re-reads `DIR/usage.json` (written by `factory usage --run DIR
  --five-hour P --weekly P`, a typed-in reading with the time it was entered). It pauses with `factory.usage_unknown`
  when there is no valid reading and with `factory.usage_stale` when the reading is older than 10 minutes or older than
  the start of the run's last send; it pauses with `cli.usage.five_hour_pause` at or above the pause limit; it stops
  with `cli.usage.weekly_stop` at or above 79%. It never sends on a stale reading. Without an automatic reader (MG-3662)
  the run therefore cannot run unattended: each CLI send needs a fresh reading.
- **FR-010**: A route refusal of kind spend limit, authentication, or a reply naming a usage, credit or spend limit
  stops the run (`factory.spend_refusal`, naming the cell). A rate limit pauses the run (`factory.rate_limited`). No
  failure ever switches to another route, provider or offline generation.
- **FR-011**: A reply in more than one assistant turn is flagged (`turns`), and a join derivative (`joined.txt`) is made
  by the seam rule of User Story 4 with each seam recorded (`repeat`, `line_end`, `cut_line`); the raw reply is never
  edited; an undecidable seam holds the cell (`factory.seam_unresolved`). The seam rule is the same for Create (N=1).
- **FR-012**: `--dry-run` and `plan` create no route, start no program and open no connection.
- **FR-013**: The routes sit behind one route interface: a route creates one provider per worker and names its
  identity. `mock` (a scripted mock: every record `mock: true`) is available in `midigenesis`; `cli` (MG-3588/MG-1208
  Claude Code provider, research isolation flags, auth preflight, never `--bare`, refused when an API-key variable is
  set) is available in `midigenesis_ws factory ...`, which runs the same commands; `midigenesis` names that host when
  asked for `cli` (`factory.route_unavailable`). The API route (MG-3655) plugs into the same interface.
- **FR-014** (owner decision 201, "Approve the plan once"): A CLI run needs the person's approval of the exact recorded
  plan, recorded by `factory consent --run DIR --plan-sha256 SHA` after reading it (`plan` prints the sha256 of
  `run.json`: the arm, every cell's brief hash and request hash, N and the pilot). The approval names the CLI version and
  the model. A run without it, or after any change to the plan, sends nothing (`consent.required`); a send whose bytes
  differ from the approved cell is refused (FR-018); each attempt records its request hash and usage.
- **FR-015**: `--cap-cells N` pauses the run after N sends in this invocation (`factory.cap`, exit 4); the next `run`
  continues with the cells that have no attempt.
- **FR-017** (owner decision 200, parity rows 85 and 174: pilot then release): `factory plan --pilot N` marks the first
  N cells (number order) as the pilot. `run` sends only pilot cells and then reports `waiting_for_release` (exit 4,
  `factory.pilot_hold`) until `factory release --run DIR --author NAME` records the release (author and time in
  `release.json`); later runs send the rest. A run planned without `--pilot` has no hold.
- **FR-018** (parity row 29): plan writes each cell's exact outbound bytes to `cells/NNN/request.txt`; every send uses
  those bytes and checks their hash against the pin, so a planned cell's bytes are frozen. A re-plan that would change
  any cell is refused (`factory.mixed`), so a started cell never changes.
- **FR-016**: `factory status --run DIR [--json]` prints each cell's latest state and the run state. Exit codes of
  `run`: 0 all cells have an outcome; 4 paused; 5 stopped; 3 a cell is uncertain or failed; 2 refused; 7 the route is
  not in this host (`factory.route_unavailable`).
- **FR-019** (owner decision 208, "Run folder per arm"): one run folder holds one factory arm (its MG-3651 label) and
  never mixes arms or pools (`factory.mixed`). The app writes nothing into MidiGenesis-out: a run folder with any path
  part named `MidiGenesis-out` (any case) is refused before anything is written (`factory.out_repo`).
- **FR-020** (owner decision 207, "80% unattended, 95% attended"): every run reports its completion per batch: delivered
  cells (state `replied`) of all cells, the percent and the target (80% for a detached, unattended runner; 95% for any
  other run), and whether the target is met. `run` prints the line `completion: delivered D of N (P%); target T%
  attended|unattended: met|below`; `status --json` carries it as `completion`; `status.json` records `attended`.

### Key Entities

- **Factory arm** (`mg.factory.arm/1`) and its label.
- **Pool** (`mg.factory.cells/1`, or an MG-3653 `mg.factory.pool/1` read as cells).
- **Run folder**: `run.json` (pin), `status.json`, `usage.json`, `consent.json`, `PAUSE`, `STOP`, `cells/NNN/attempt-K/`
  (`record.json` `mg.factory.attempt/1`, `reply.txt`, `stream.jsonl`, `joined.txt`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A four-cell mock run with jobs 2 ends with four records and never more than 2 sends in flight.
- **SC-002**: A dry run or plan makes 0 sends and creates 0 routes.
- **SC-003**: With a stale or missing reading, 0 CLI sends start.
- **SC-004**: After a spend refusal, 0 further sends start.
- **SC-005**: An interrupted cell is resent 0 times without an explicit rerun; a rerun keeps 100% of earlier attempts.
- **SC-006**: Each of the three seam kinds and the undecidable seam is recognised on its planted case.
- **SC-007**: A run folder inside a planted `MidiGenesis-out` path is refused with 0 files written; an unattended run
  with 4 of 5 cells delivered reports 80% and met; an attended run with 2 of 3 reports below its 95% target.

## Assumptions

- Brief building (MG-3653), prompt sheets (MG-3654), the API route (MG-3655), the post-step (MG-3657), delivery
  (MG-3658), the per-song record checker (MG-3659), the factory panel (MG-3661) and the usage reader (MG-3662) are
  separate ids; this runner leaves seams for them.
- Real calls need the owner's yes (subscription use) and stay under the 12-13 guards; tests use only the fake claude by
  absolute path and the scripted mock (zero real calls, zero outbound connections).
- Raw replies stay in the run folder (outside the repository); only hashes go elsewhere.
