# Feature Specification: Cost per accepted song, retries, discards and fallbacks included (MG-1376)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1376-mg-1376-privacy-provider-spend-ledger-system-measure`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1376 (CAP-0090; unit R-IDEA-23309; actor system, artifact spend ledger), started under owner decisions 311
and 323. AC-1 "measure retrie accepted song cost: retries, discards and fallbacks included per accepted song. Test
backlog.cap_0090.ac01_measure_retrie_accepted_song_cost [fail: Counting only the accepted attempt's cost]". The ledger
text is short; this spec takes the smallest testable reading and says so.

## Measured today (before this feature)

- A song factory run folder holds one cell per song and one attempt folder per send of that cell
  (`cells/NNN/attempt-K/record.json`, `mg.factory.attempt/1`). Each record keeps its state (replied, held, refused,
  failed, uncertain), its route (assigned, actual, match), the mock flag and the route's reported cost of that one send
  (`cost_usd_eq`, with a settled budget receipt on subscription routes).
- The run's spend so far is added up over all attempts (MG-3656 amendment 002): an attempt counts its reported cost only
  with a settled receipt, every other attempt at the cell worst case. The run's completion counts delivered songs (a
  cell whose latest attempt replied, owner decision 207). Nothing joins the two: no figure says what one accepted song
  cost once its failed and refused tries, the replies that were thrown away and the songs never accepted are counted.
- The play-first picks (`picks.json`, `mg.factory.picks/1`, MG-3664) name the cells a person picked.

## Clarifications

### Session 2026-12-22

- Q: Which songs count as accepted? → A: By default a cell whose latest attempt replied (delivered, the run's completion
  rule). With `--picks`, the delivered cells named in the run's `picks.json`; a pick without a delivered attempt is an
  error line and is not accepted.
- Q: What exactly are retries, discards and fallbacks? → A: Retries: every earlier attempt of an accepted cell, whatever
  its state (a reply before a rerun included). Discards: every attempt of a cell that is not accepted. Fallbacks: any
  attempt whose actual route differs from its assigned route (possible only in records written before MG-3681's
  refusal); they are counted where they fall and also listed apart. None of the three is ever dropped.
- Q: What does an attempt cost when its cost is not known? → A: The run's spend rule: reported cost with a settled
  receipt, else the run plan's cell worst case, else "unknown"; unknown never counts as zero and marks every total it
  enters "at least". The worst case is the figure that the person set for one song of this run (`--cell-worst-usd-eq`). Nothing limits
  what one attempt really costs to it, so "at most" is only as good as that figure.
- Q: Should the run's discards be shared out over the accepted songs one by one? → A: No; each accepted song shows its
  own cost (all its attempts), and the run shows total / accepted count, so no allocation rule is needed.
- Q: How is a mock run shown? → A: Every cost 0 and the report says mock; a run folder mixing mock and real attempts is
  already refused by the runner (factory.mixed), and the report reads such a folder as an error
  (`factory.accepted_cost_mixed`), never as a real figure.

### Session 2026-12-31 (research's sentences from the ledger note)

- Q: How does a total show that an attempt counts at the worst case? → A: "At most", in the song line, the discards, the
  fallbacks and the run line, with the number of such attempts (JSON `at_most`, `attempts_at_worst`). A run has one worst
  case or none, so "at most" and "at least" never stand together.
- Q: Does a reply that was kept from disk after a stop count as delivered? → A: Yes, when its receipt matches, at the worst
  case. Any other interrupted send is uncertain and not accepted.
- Q: What unit do the amounts have? → A: "USD-eq (API price estimate, not a bill)".
- Q: What are the accepted songs called? → A: "delivered songs" without picks, "picked songs" with `--picks`. Joined replies
  that no person accepted are counted and named. A song picked twice counts once.
- Q: What does the report say while a runner is alive? → A: "run still going, figures so far".
- Q (agent's default, reversible): Is an attempt counted whose folder is gone? → A: Yes, at the worst case, as the run's own spend
  counts it (MG-4833), so that the total of this report and the cap's figure are the same.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cost of each accepted song includes its retries (Priority: P1)

After a factory run, the operator asks what each accepted song cost. Each line counts every attempt of that song, not
only the one that replied.

**Why this priority**: AC-1's named failure is counting only the accepted attempt's cost.

**Independent Test**: a planted run folder with known costs is read and every figure equals the hand-computed value.

**Acceptance Scenarios**:

1. **Given** cell 1 with attempt 1 refused at 0.10, attempt 2 failed at 0.20 and attempt 3 replied at 0.30 (all settled),
   **When** the report is read, **Then** cell 1's song cost is 0.60, its accepted attempt cost is 0.30 and it shows 2
   retries.
2. **Given** a cell whose only attempt replied at 0.25, **Then** its song cost and accepted attempt cost are both 0.25.
3. **Given** a planted report that counts only the accepted attempt, **Then** the check reports it wrong (0.30 against
   0.60).

### User Story 2 - Run cost per accepted song includes discards and fallbacks (Priority: P1)

The operator also needs the run's cost per accepted song, counting the money spent on songs that were never accepted.

**Why this priority**: AC-1 says discards and fallbacks are included per accepted song.

**Independent Test**: the same planted folder gives the hand-computed run figures.

**Acceptance Scenarios**:

1. **Given** the run of US1 plus cell 2 with one refused attempt at 0.15 and one held reply at 0.40 (not accepted), and
   cell 3 whose one replied attempt at 0.25 ran on another route than assigned, **When** the report is read, **Then**
   accepted songs are 2 (cells 1 and 3), the total is 1.40, discards cost 0.55, fallbacks are 1 attempt at 0.25, and the
   run cost per accepted song is 0.70.
2. **Given** the picks option and a `picks.json` naming cell 1 only, **Then** accepted songs are 1, discards include
   cell 3, and the run cost per accepted song is 1.40.
3. **Given** a run with no accepted song, **Then** the run cost per accepted song is "none" (never a division by zero)
   and the total is still shown.

### User Story 3 - Unknown costs and mocks are never shown as real or zero (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an unsettled attempt and a cell worst case of 1.00 in the run plan, **Then** that attempt counts 1.00 and
   its song line and every total
   it enters say "at most" and how many attempts count so.
2. **Given** an unsettled attempt and no cell worst case, **Then** its cost is "unknown", and its song total and the run
   totals are marked "at least".
3. **Given** a mock run, **Then** every cost is 0, and the report says mock and never reads as a real cost.
4. **Given** any run folder, **Then** the folder's files are byte-identical after the report and nothing was sent.

### Edge Cases

- Song kinds: covers songs made by the factory runner (run folders with `cells/NNN/attempt-K`). Not covered: role songs
  in the studio or workspace (its budget ledger has no song key), hand-made factory song records (`mg.factory.song/1`,
  `/2`, which hold no cost) and the full-song paid-run driver's request rows; those keep their present reports.
- An attempt still sending (no end) counts at the worst case like the run's spend, or unknown without one. While a runner is
  alive, the report says "run still going, figures so far".
- A stored reply that a later start kept (matching receipt) counts as delivered at the worst case; any other interrupted send is
  uncertain and its song is not accepted.
- An attempt that the run's log names and whose folder is gone counts at the worst case (or unknown).
- An attempt record that cannot be read counts at the worst case (or unknown), and its song is not accepted.
- A pick whose cell has no delivered attempt: one error line (`factory.accepted_cost_pick_undelivered`), the cell is
  not accepted. A missing or unreadable `picks.json` with `--picks` is refused (`factory.picks_missing`,
  `factory.picks_schema`).
- A rerun after a replied attempt: the earlier reply is a retry of that song, not a separate song.
- A run folder mixing mock and real attempts: refused with `factory.accepted_cost_mixed`, no figures printed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST read every attempt record of every planned cell of a run folder and never write, send,
  resend or contact a provider.
- **FR-002**: Each attempt's cost MUST follow the run's spend rule: reported cost with a settled receipt, else the cell
  worst case from the run plan, else unknown; unknown MUST never count as zero and MUST mark each total it enters "at
  least"; a worst case MUST mark each total it enters "at most", with the number of such attempts.
- **FR-003**: Accepted songs MUST be the cells whose latest attempt replied, or with the picks option the delivered cells
  named in `picks.json`.
- **FR-004**: For each accepted song the report MUST give the number of attempts, the retries, the song cost (sum of all
  its attempts) and the accepted attempt's cost alone.
- **FR-005**: For the run the report MUST give accepted count, attempt count, total cost, discards' cost (all attempts of
  cells not accepted), fallback attempts (actual route different from assigned; mock attempts never count) with their cost, and run cost per
  accepted song = total / accepted, or "none" when none is accepted.
- **FR-006**: The figures MUST be exact sums of the recorded values (no rounding before the last step; printed to 6
  decimals). Every report MUST name the unit "USD-eq (API price estimate, not a bill)".
- **FR-007**: A mock run MUST report 0 for every cost and say mock; a mock figure MUST never be presented as real; a
  folder mixing mock and real attempts MUST be refused with `factory.accepted_cost_mixed`.
- **FR-008**: The report MUST be offered as `factory accepted-cost --run DIR [--picks] [--json]`, the JSON form
  `mg.factory.accepted_cost/1`; usage errors exit with the factory usage code. The
  text says "delivered songs", or "picked songs" with the picks option, and names the joined songs that no person accepted.
- **FR-009**: Every check MUST run on planted run folders only, with zero outbound connections and no credential reads.

### Key Entities

- **Attempt cost**: cell, attempt, state, route match, mock, cost and its basis (reported, worst case, unknown).
- **Accepted song row**: cell, title, attempts, retries, song cost, accepted attempt cost, the attempts at the worst case and of unknown cost,
  joined and not accepted.
- **Run summary**: accepted, attempts, total, discards, fallbacks, cost per accepted song, lower-bound mark, mock flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted run of US1-US2 every figure equals the hand-computed value (cell 1 song 0.60 and accepted
  attempt 0.30; cell 3 song 0.25; total 1.40; discards 0.55; fallbacks 0.25; per accepted song 0.70, or 1.40 with picks).
- **SC-002**: The planted report counting only the accepted attempt is caught (0 false passes).
- **SC-003**: 100% of unknown costs appear as unknown or "at least", 0 as zero.
- **SC-004**: The run folder is byte-identical after every report, and 0 outbound connections are made.

## Assumptions

- Operator-run part: reading the figure on real runs after they happen is the owner's or the operator's; agents use
  planted folders only. Nothing here starts or plans a live send.
- The factory already reserves before each send (the run cap and cell worst case), never resends an uncertain attempt
  and never switches route or key silently (MG-3681 refuses a route other than the arm's); this report changes none of
  that and only reads.
- MG-1338 (operator: present) shows cost per accepted song; it reads this report rather than computing its own.
  MG-1378 reports tokens per song (`factory song-usage`); this id reports money.
- If the ledger's AC text is corrected later, a change becomes a new MG id.
