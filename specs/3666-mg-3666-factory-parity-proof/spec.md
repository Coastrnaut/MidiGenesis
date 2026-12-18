# Feature Specification: Song factory parity proof against the 400

**Feature Branch**: `feat/mg-3649-factory-next`

**Created**: 2026-12-17

**Status**: Draft (implementation waits for MG-3656 on proto/1217)

**Input**: MG-3666, owner decision 200 ("we need the full experience to be feature parity from when the funk and
industrial songs were created ... all of it"), factory parity checklist gap G-6 (drop 4). Ledger acceptance: AC-1 the
in-app post-step re-judges the delivered 400 under the judge-400 rule set and reproduces their recorded hold/deliver
outcomes, differences listed with reasons; AC-2 200 cells run end to end against the fake claude with the same counts,
joins and refusals as the harness records; AC-3 no real calls.

## Clarifications

### Session 2026-12-17

Resolved with documented defaults (autonomous run; reversible lead-agent decisions).

- Q: What is the command's name and home? → A: `midigenesis factory parity`, beside the MG-3657 post-step commands;
  `--catalogue DIR --status FILE --profile funk|industrial` may repeat once per profile; `--rules` defaults to judge-400;
  `--out RUN/parity.json`.
- Q: Which columns of the harness status table are read? → A: `number`, `state` and `reasons` by header name (the 19-column
  layout of both catalogues: number, title, state, ..., reasons, remarks, ..., folder); `folder` locates the song's chart
  when present. A missing required column is a refusal naming it (`factory.parity_status_column`). Title, remarks and
  other text columns are never copied into the report.
- Q: How are the recorded states compared? → A: `delivered` agrees with the app's `ready`; `held` agrees with `held`;
  reasons are compared by rule code after mapping the harness wording to the post-step's rule codes in a committed
  table (rule names only, no song content). A state agreement with different reasons is `agree` with a `reasons_differ`
  note, not a `differ`.
- Q: Is the reason mapping committed? → A: No private wording is committed: the operator passes `--reason-map FILE`
  (harness reason prefix → rule code) for the 400; without it reasons are not compared and only the state is. (Implement
  refinement of the answer above, lead-agent decision.)
- Q: Does the 200-cell run use the fake claude program or the scripted mock route? → A: The scripted mock route
  (`mg.factory.mock/1`, per-brief replies, `mock: true` records). The fake claude replays one mode per process, so it
  cannot plant a different reply per cell; the runner treats both the same after the send (records, joins, refusals,
  stop), and the fake-claude CLI route itself stays covered by MG-3656's `cli.factory_cli_route`. Lead-agent decision,
  reported to the lead.
- Q: Where do overrides come from? → A: from the song folder's MG-3659 record when it has one; else from an optional
  `--overrides FILE` (number, rule, author, reason) that the operator writes from the hand-step list (H-1..H-22);
  without either, a recorded delivery the app holds is `differ`.
- Q: What is the expected record of the 200-cell run? → A: a committed JSON of planted events per cell (reply kind,
  refusal kind, timeout, usage-stop index) and the counts they must yield, built from the harness's recorded event
  kinds (joins with and without seam, safeguard refusal reworded, timeout re-run, usage stop and resume); its numbers
  are synthetic, not the private runs' figures.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The app judges the 400 as the harness did (Priority: P1)

The owner asked for 400 songs through the harness and Claude wrote them. Before the in-app factory replaces the
harness, the person running it needs proof that the app reaches the same verdicts. They point the parity proof at the
delivered funk and industrial catalogues (outside the repository) and the two recorded status tables. The app re-reads
every delivered song's chart, re-judges it under the judge-400 rule set with no model call, and writes one report that
lists, per song, the recorded outcome, the app's outcome and, for each difference, its reason.

**Why this priority**: it is the core claim of parity; without it the factory cannot be trusted with a new run.

**Independent Test**: on a synthetic catalogue of a few dev-fixture songs with a recorded status table that plants one
agreeing hold, one agreeing delivery, one recorded override, one disagreement and one missing chart, the report lists
exactly those outcomes and differences.

**Acceptance Scenarios**:

1. **Given** a catalogue folder and its recorded status table, **When** the parity proof runs, **Then** every row of the
   table appears in the report with `recorded`, `rejudged` and `agree`, and the report totals agree, differ and missing.
2. **Given** a song the harness delivered under a recorded override (for example a likeness exemption or a hand
   repair), **When** it is re-judged, **Then** the report shows it as `override` with the override's rule and reason,
   never as a plain pass.
3. **Given** a song whose re-judged outcome differs, **When** the report is written, **Then** the difference names the
   rule that decided each side and the app's reasons.
4. **Given** a delivered MIDI with a recorded sha256, **When** the chart is rebuilt, **Then** the report states whether
   the rebuilt MIDI bytes equal the recorded digest.

---

### User Story 2 - A 200-cell run behaves like the harness run (Priority: P1)

The person runs the in-app batch runner on 200 cells against fake replies (the scripted mock route), with planted multi-turn replies,
safeguard refusals, timeouts and a usage stop, at the harness's concurrency. The run's record must show the same
counts as the plan of planted events: songs delivered and held, joins and their seam kinds, refusals and their
handling (a spend or limit refusal stops, a timeout is re-run as the same cell with a new attempt number), and no
lost cell.

**Why this priority**: the run-time half of parity (concurrency, joins, refusals, attempts) is what made the 400.

**Independent Test**: one CTest run of 200 cells with fake replies, compared with a committed expected record.

**Acceptance Scenarios**:

1. **Given** 200 planned cells and fake replies, **When** the run ends, **Then** every cell is delivered, held,
   refused or stopped, and the counts equal the expected record.
2. **Given** planted multi-turn replies, **When** they are joined, **Then** the number of joins and their seam kinds
   equal the expected record, and a second turn with no text is not a seam.
3. **Given** a planted usage stop, **When** it is reached, **Then** the run stops, the unsent cells stay planned, and a
   resume completes them as the same cells.
4. **Given** a planted timeout, **When** the cell is re-run, **Then** it keeps its brief, seed and arm with attempt 2 and
   the first attempt is kept.

---

### User Story 3 - Nothing leaves the machine (Priority: P1)

The proof never contacts a model: the re-judge makes no call and the 200-cell run uses only fake replies.

**Independent Test**: the run refuses to start when any API-key variable is set or when the configured claude is not
the fake; the report records the backend as the fake.

**Acceptance Scenarios**:

1. **Given** an API-key variable in the environment, **When** the 200-cell run starts, **Then** it refuses.
2. **Given** a finished proof, **When** its report is read, **Then** it states zero real calls.

### Edge Cases

- A status row with no chart, or a chart with no status row: listed as `missing` with the side that is missing.
- A song the harness delivered by hand before the factory (imported): shown as `import`, not judged as a factory song.
- A song held by the harness and later delivered after a recorded rebuild: the latest recorded outcome is compared.
- Report folder inside the out repository: refused (decision 208); the report is written to a run folder.
- Funk and industrial profiles have different thresholds: each song is judged under its own profile.
- The proof never writes into the catalogue folders and never changes a delivered song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** The product MUST offer a parity command that re-judges every song of a delivered catalogue (chart text
  per song) under a named rule set (default judge-400) with no model call, and writes one report
  (`mg.factory.parity/1`) to a run folder.
- **FR-002** The command MUST read the recorded outcome of each song from the catalogue's status table (number, state,
  reasons) and compare it with the re-judged outcome: `agree`, `differ` (both sides with rule and reasons), `override`
  (recorded override, with rule, author and reason), `import` or `missing`.
- **FR-003** The command MUST report per song whether the rebuilt MIDI equals the recorded digest when one is recorded.
- **FR-004** The report MUST carry totals per profile (songs, agree, differ, override, import, missing, MIDI equal) and
  the rule set, profile constants hash and product version, and repeat byte-identically on the same inputs.
- **FR-005** The command MUST refuse a report path inside the out repository or inside a catalogue folder, and MUST not
  write inside the catalogue folders.
- **FR-006** A 200-cell run of the batch runner (MG-3656) against fake replies (the scripted mock route) MUST be part of the proof: planned
  from a synthetic pool, with planted multi-turn replies, safeguard refusals, timeouts and a usage stop, at 12 jobs.
- **FR-007** The 200-cell run's counts (cells planned, sent, delivered, held, refused, stopped, re-run; joins and seam
  kinds; attempts) MUST be compared with a committed expected record, and every difference listed.
- **FR-008** The proof MUST make no real call: the run refuses to start with any API-key variable set or a claude other
  than the fake, and the report states the backend and the number of real calls (zero).
- **FR-009** The committed tests MUST use only synthetic and dev fixtures; the delivered 400 are read only at run time
  from their folders outside the repository, and no chart, prompt, reply or song content of them is committed.
- **FR-010** docs/cli/README.md MUST document the parity command and the report.

### Key Entities

- **Parity report** (`mg.factory.parity/1`): inputs (catalogue folders, status tables, rule set, digests), per-song rows,
  totals, run result of the 200-cell run, backend and real-call count.
- **Status table**: the harness's per-song record of state and reasons (read only).
- **Expected run record**: the committed counts the 200-cell run must reach.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** On the delivered 400, every song appears in the report and every difference carries a reason; the owner
  reads one total line per profile (expected: 400 delivered, the recorded overrides shown as overrides).
- **SC-002** On the synthetic catalogue, the planted agree, differ, override, import and missing rows are reported
  exactly.
- **SC-003** The 200-cell fake run ends with counts equal to the expected record (0 differences) and 0 lost cells.
- **SC-004** 0 real calls in every proof run.

## Assumptions

- MG-3657 (post-step with judge-400 and judge-strict rule sets) is in P10 and MG-3656 (batch runner) lands on proto/1217
  before implementation; until then only specify..tasks are done.
- The status tables of the 400 are the harness's own records outside the repository; their column layout is read as
  recorded (number, state, reasons), and a layout change is a refusal naming the column.
- The delivered 400 proof is an operator run, not a CTest (the build and gate never read private folders); its report
  is attached to the ledger evidence as a hash.
- The real 4-cell pilot of G-6 (e) is out of scope: it needs the owner's subscription consent and is a separate step.
