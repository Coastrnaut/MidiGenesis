# Feature Specification: MG-3641 · Batch candidate scorer with all acceptance guards in one call

**Feature Branch**: `feat/mg-3641-batch-scorer`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Ledger MG-3641 (owner 2026-12-17, lead session: "Yes, start all four"; speed-to-90 features from Music,
research and PM feedback on build 4cf5b6f99). Music's agents spend most of their time scoring: each candidate costs two
program starts (the chart reader and the paired scorer) plus the decision-154 guard checks of the acceptance script, run
one candidate at a time.

## Clarifications

### Session 2026-12-17

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: Which program hosts the batch scorer, the studio chart command family or the paired scorer `midigenesis suggest`?
  → A: `midigenesis suggest --score-batch`. The single-candidate scorer reports its own executable's sha256 (`reader`)
  and single acceptance pins `reader_sha256` to that program, so only the same program can give byte-identical
  per-candidate results (AC-2). The chart analysis it adds is the same Qt-free core call `studio chart analyze` makes.
  Lead decision against the ledger scope line "studio chart CLI and MCP": no new studio chart command and no MCP tool
  (MCP tools never take file paths, and the batch is a path-based local workflow), so MG-3634 parity has nothing to
  mirror. Reversible: a later id can add a studio wrapper.
- Q: Do the decision-154 guards move into C++ in this feature? → A: No. They keep their single implementation in the
  review helpers that single acceptance uses, so guard results are identical by construction; the batch runs them
  in-process for every candidate. A port is a later id with its own equivalence proof.
- Q: What parent does the batch assume for a candidate? → A: O. The silent guard's parent and chain are O, which equals
  single acceptance with parent = original = O; chain, span and parent-gain checks stay in single acceptance only.
- Q: What does `scorer_starts` count when receipts make the silent or length guard start the studio probe reader? →
  A: Only paired-scorer starts (always 1 when any candidate is scored, 0 when guard-first refuses them all); studio
  probe starts are counted apart in `probe_starts`, and the default batch (no `--receipts`) starts none.
- Q: Does the lead's added scope (owner decision 175: Music's 200-alternative Morph50 head-to-heads are bound by
  scoring) belong to this feature? → A: Yes, as User Story 5 (FR-012..FR-014): morph.py scores its settings through the
  batch scorer on request, lifts its time cap for local CLI runs only, and writes its scored settings for experiment.py.
  The batch path is a screen: the full review's motion, patch, timing and protection checks do not run in it, so it
  never recommends; the full review stays the default and its output only gains new fields.
- Q: Which field may differ between a batch scorer object and the single one? → A: Only `elapsed_seconds` (wall clock);
  it is left out of the batch object, and every other byte is compared.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Score many candidates against one original in one call (Priority: P1)

A Music agent has N candidate chart/MIDI pairs derived from one original (O). It names O and the N candidates in one
batch file and receives, per candidate, the v1 terms and scores (chart and MIDI), the CHART v2 block, the E1 term delta
(the normalised CHART term `melody.interval_entropy`, candidate minus O) and every decision-154 guard verdict (RG7, HD1,
pcset30, bass_line, legato, held_ratio, silent and length), from one scorer program start.

**Why this priority**: This is the time sink the feature removes; everything else builds on it.

**Independent Test**: Run the batch over three dev fixture candidates and check that each candidate's record carries all
the named parts and that the scorer program was started once.

**Acceptance Scenarios**:

1. **Given** O and N valid candidates, **When** the batch runs, **Then** the report has N candidate records in input
   order, each with `scores`, `v1_terms`, `chart_v2`, `e1` and `guards` (eight named guards), and `scorer_starts` is 1.
2. **Given** a candidate whose recorded sha256 does not match its file, **When** the batch runs, **Then** that candidate's
   record has status `error` with the stale-hash reason and every other candidate is still scored.
3. **Given** a batch file that is not the batch schema, lacks O, has no candidates, has more than 4096 candidates, or
   repeats a candidate id, **When** the batch runs, **Then** it is refused as a whole with a usage error and nothing is
   scored.

---

### User Story 2 - Batch results equal the single-candidate results (Priority: P1)

The reviewer must be able to trust a batch number as much as a single run. For every candidate, the scorer part equals
the single-candidate scorer output, the chart-analysis part equals the single-candidate chart analysis with O, and each
guard part equals the matching part of the single-candidate acceptance verdict, byte for byte in canonical JSON.

**Why this priority**: A faster score that disagrees with the official one is worse than no batch.

**Independent Test**: On dev fixture candidates, compare each batch record part with the single command's output.

**Acceptance Scenarios**:

1. **Given** a dev fixture candidate, **When** it is scored in a batch and alone, **Then** the scorer object is equal
   byte for byte apart from the elapsed-time field (wall clock, the one field that differs between any two runs).
2. **Given** the same candidate, **When** its chart is analysed alone with O and the same lead lane, **Then** the batch's
   analysis object (v1 metrics and `chart_v2`) is equal byte for byte.
3. **Given** the same candidate as the final pair of a single acceptance contract whose parent and original are O,
   **When** both run, **Then** the register, harmony_drift, legato, lengths and silent sections are equal byte for byte.

---

### User Story 3 - Guard-first screening (Priority: P2)

When asked, the batch runs the guards before scoring, records for each candidate the first refusing blocking guard, and
scores only the candidates no blocking guard refused.

**Why this priority**: Guards are cheap and refuse many candidates; scoring them is wasted time.

**Independent Test**: A planted candidate that moves a lane far outside O's register is refused by RG7 in guard-first
mode, its `refused_by` is `RG7`, and it carries no scores.

**Acceptance Scenarios**:

1. **Given** guard-first mode and a candidate refused by a blocking guard, **When** the batch runs, **Then** its status is
   `refused`, `refused_by` names the first refusing guard in the fixed order, and `scores` is null.
2. **Given** guard-first mode and a candidate refused only by a report-only guard, **When** the batch runs, **Then** it is
   scored and `refused_by` is null.
3. **Given** the default mode, **When** the batch runs, **Then** every valid candidate is scored and the guards still run,
   and `refused_by` still names the first refusing blocking guard.

---

### User Story 4 - Timing on 50 candidates (Priority: P2)

The engineer records how long 50 dev candidates take in one batch and in total, so Music can plan around it.

**Independent Test**: Run 50 dev candidates; the test log shows the count, the wall time and one scorer start.

**Acceptance Scenarios**:

1. **Given** 50 dev candidates, **When** the batch runs, **Then** all 50 are reported, `scorer_starts` is 1 and the
   elapsed seconds are printed in the test log.

### User Story 5 - Morph50 scored in one scorer start (Priority: P2)

A Music agent runs Morph50 on a long title. With the batch option, morph applies each of its settings and scores all
of them (with O) in one scorer start, lists the settings that gain on both CHART and MIDI, and writes the scored
settings as explicit change lists that experiment.py takes as a morph batch. Local runs may use up to 900 seconds; the
MCP path keeps its 90-second cap.

**Why this priority**: Owner decision 175: Morph50 head-to-heads are bound by scoring time.

**Independent Test**: Morph50 on the dev fixture with the batch option scores 50 settings from one scorer start; the
exports and scores equal the full review's for the same settings; the emitted file is accepted by experiment.py.

**Acceptance Scenarios**:

1. **Given** the batch option, **When** morph runs, **Then** `scoring` is `batch`, `scorer_starts` is 1, every setting
   has CHART, MIDI, delta, E1 and the CHART v2 composite, `shortlist` lists the dual gains, and `recommendation` is null.
2. **Given** the same settings without the batch option, **When** morph runs, **Then** each setting's MIDI sha256,
   CHART and MIDI scores equal the batch path's, and the report differs from before only by new fields.
3. **Given** `--emit-charts DIR`, **When** morph finishes, **Then** every scored alternative has `NN.mgchart` and
   `NN.mid` in DIR with their sha256 in its row, and a contract naming one of them is read by accept.py.
4. **Given** `--emit-edits FILE`, **When** morph finishes, **Then** FILE holds at most 50 `{"morph":{"changes":[...]}}`
   items (the scored settings in setting order) and experiment.py accepts it as a `morph_batches` entry.
5. **Given** a local CLI run, **When** `--seconds` is at most 900, **Then** it runs; above 900 it is refused; over MCP
   more than 90 is refused.

### Edge Cases

- A candidate equal to O: E1 delta is 0, every guard passes, and it is scored normally (a tie is not judged here).
- The E1 term is unknown in the candidate or in O: `e1.delta` is `"unknown"` with the side named, never 0.
- No key map supplied: the silent guard is `not_measured`, as in single acceptance.
- A guard whose report-only switch is given: its verdict is `report_only` with its codes; it never refuses.
- A length or silent cell that needs an audibility receipt: the guard verdict is `pending`, which is not a refusal.
- A candidate that fails the chart check or the paired MIDI verification: status `error` with the scorer's reason.
- Any input path (batch file, O or candidate source or MIDI, report) under the sealed holdout folder: refused as a
  whole before anything is read (the review helpers' and the scorer's holdout refusal).
- The report file would overwrite an input: refused before anything is scored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The paired scorer `midigenesis suggest` MUST accept `--score-batch FILE --out REPORT` (plus optional
  `--json` and `--midi-dir DIR`, FR-012): FILE is `mg.suggest.score_batch.input/1` naming `dialect`, `weights`, `lead`, the `original` pair and 1 to
  4096 `candidates`, each `{id, source, midi}` with `source` and `midi` either a path or `{path, sha256}` (paths
  relative to FILE). No other `suggest` option is accepted with it (refused with exit 5, as `suggest --batch`
  refuses a foreign option; an option unknown to `suggest` stays a usage error, exit 2).
- **FR-002**: The report `mg.suggest.score_batch/1` MUST carry, for O and for each candidate in input order: `id`,
  `status` (`scored` or `error`), `reason`, `suggest` (the single-candidate `suggest --json` object for that pair with
  the same dialect, weights, lead and sha256 values, without `elapsed_seconds`), `analysis` (the chart analysis of the
  candidate chart with O as `original` and the lead as `lead_lane`, including `chart_v2`) and, for candidates, `e1`.
- **FR-003**: `e1` MUST be `{term: "melody.interval_entropy", candidate, original, delta}` with the CHART-side values
  from the `suggest` objects' known chart terms; `delta` is candidate minus O, or `"unknown"` when either side is
  unknown. It is reported only; no verdict reads it in this feature (the E1 blocking rule is MG-3640).
- **FR-004**: One failing candidate MUST NOT stop the batch: its row is `error` with the reason; an invalid batch file,
  an O that cannot be scored, or an `--out` that would overwrite an input refuses the whole run (exit 5, as every
  `suggest` refusal) and writes no report.
- **FR-005**: The acceptance script MUST offer a batch mode, `accept.py --batch BATCH.json --bin-dir DIR`, with the
  same report-only switches and `--keymap`, `--receipts`, `--setup`, `--studio` options as single acceptance, and
  `--guard-first`. It verifies every pinned sha256, starts the paired scorer exactly once for all scored candidates (0
  times when guard-first refuses every candidate) and writes `mg.accept.batch/1` with `scorer_starts` and
  `probe_starts` (studio probe reader starts caused by `--receipts`; 0 without it). Exit 0 when the batch ran, whatever
  each candidate's result; 2 for a usage error; 3 when the whole batch stopped (stale or missing O, invalid batch file,
  scorer failure), with verdict `error` and its causes.
- **FR-006**: Each candidate record in `mg.accept.batch/1` MUST hold `guards` with exactly the eight entries RG7, HD1,
  pcset30, bass_line, legato, held_ratio, length and silent, each `{verdict, codes}` with verdict `pass`, `fail`,
  `report_only`, `pending` or `not_measured`, and the full sections `register`, `harmony_drift`, `legato`, `lengths`
  and `silent` exactly as single acceptance writes them for final = candidate, parent = O, original = O. Verdicts:
  RG7 is `fail` when its section is blocking, `report_only` when it has codes but is not blocking, else `pass`; HD1,
  pcset30, bass_line (harmony_drift rules) and legato, held_ratio (legato rules) likewise from their rule's `blocking`
  and `codes`; length is `pending` when it needs a receipt (decision 141), `report_only` when it has codes but does not
  refuse, else `pass`; silent is `not_measured` without a key map, `pending` when it needs a receipt or probe (decision
  140), `report_only` when it has codes but does not refuse, else `pass`. Only `fail` refuses.
- **FR-007**: `refused_by` MUST name the first guard with verdict `fail` in the fixed order RG7, HD1, pcset30,
  bass_line, legato, held_ratio, length, silent, or be null. With `--guard-first` the guards run first and a refused
  candidate is not scored (status `refused`, scorer parts null); without it every valid candidate is scored.
- **FR-008**: Each batch record MUST carry `scores` (`{chart, midi}` from `suggest`), `v1_terms` (`{chart, midi}`, the
  known terms), `chart_v2` (from `analysis`) and `e1` copied from the scorer report without recomputation.
- **FR-009**: The batch MUST NOT change any single-candidate command's verdict, causes or exit code; single outputs gain only
  the additive report-only fields FR-020 and FR-022 name (category, witness, RG7 cand_min/cand_max). It MUST NOT write
  any file but its own report; hashing and canonical JSON in the script go through the existing review helpers
  (mg_evidence review-serve).
- **FR-010**: The scoring stays in the Qt-free scorer program; guards keep their single implementation in the review
  helpers; the batch is offline (no provider, no network).
- **FR-011**: A test MUST time 50 dev candidates in one batch and print the count, `scorer_starts` and wall seconds.
- **FR-012**: `morph.py --batch-score` MUST apply each setting with the existing chart editor and score O and all
  settings in one `suggest --score-batch` start (candidates without MIDI are compiled there with O's credit into
  `--midi-dir`); it reports per setting CHART, MIDI, delta against O, MIDI and source sha256, E1 and the CHART v2
  composite, plus `scoring`, `scorer_starts` and `shortlist` (dual gains, best first), and never recommends. It is
  refused with a policy, input policy, headroom-only, history, replay or resume run.
- **FR-013**: The morph time cap MUST be 900 seconds for local CLI runs and stay 90 seconds on the MCP/stdio path.
- **FR-014**: `morph.py --emit-edits FILE` MUST write the scored settings (at most 50, setting order) as
  `{"morph":{"changes":[...]}}` items and report `emitted_edits` {path, count, indices, sha256}; it is refused with a
  policy or input policy (whose settings are not plain change lists). Every existing morph output field is unchanged.
- **FR-015**: `morph.py --emit-charts DIR` MUST write each scored alternative's chart as `DIR/NN.mgchart` and its
  credited export as `DIR/NN.mid` (NN the setting index, two digits), add `emitted_chart` {path, sha256, midi_path,
  midi_sha256} to that decision row and `emitted_charts` {folder, count, indices} to the report, on the batch and the
  full path alike, so a winner can be named directly in an accept.py contract.
- **FR-016**: morph.py's `--seconds` MUST default to 90 on the local CLI (cap rules of FR-013 unchanged; the MCP
  default stays 30) and every morph report MUST carry `budget_seconds`.
- **FR-017**: A morph policy's `match` MUST accept `indices` (1 to 4096 distinct 1-based note indices of the lane and
  section, refused as `chart.morph.policy` otherwise), so a `transpose` (or any policy action) applies only to the
  chosen notes; the pitch-range match is unchanged.
- **FR-018** (decision 146): Every scored candidate of `accept.py --batch` MUST carry `strict` {verdict, causes,
  rules_stamp, e1_flags, e1_registration} computed by accept.py's own verdict code on the contract {final: the
  candidate (its id as the step id, optional `spans` on the parent), parent: O, original: O, no chain} with the same
  switches, so it equals single acceptance of that contract exactly: every decision-154 guard, E1 (with the short-lead
  flag and registration of MG-3640) and RG7 (lane 27 exempt). The analyze --all starts this needs are reported as
  `analyze_starts` (O once, shared). A guard-first refusal or an error leaves `strict` null. The switches
  `--revoked`, `--grandfathered`, `--e1-report-only` and `--hookmap` pass through.
- **FR-020** (decision 181): Every pinned batch row and every single verdict MUST carry `category`: "171-add-remove"
  when any lane's note count differs from the parent (O in a batch; accept.py's decision-171 lane count comparison),
  else "171-none". The category never changes a verdict.
- **FR-021** (MG-3647 on the batch path): `morph.py --batch-score` MUST return the same `coverage` {summary, receipt}
  as the full path, with one record per setting built from chart-morph's own event changes (no extra start); a setting
  that failed to apply is a `refused` record with its reason.
- **FR-022** (joint witness, eng-r6-c3 #20-#39 as amended by eng-r7-p2): every verdict, and so every batch row's
  `strict`, MUST carry `witness` {id, candidate, parent (with parent_is_O), original, reader_sha256, rules_stamp,
  rule_hashes, margins, guard_status, binding_guards, binding_kind, normalised_slack, binding_tolerance,
  first_unresolved_guard, category, category_basis}. Each margin is {observed, limit, comparator, boundary, slack,
  unit, at_bound, passes, status}; exclusive slack keeps full precision and at_bound is never reported beside passes
  there; the E1 comparator follows the rule (with E1_RULE tolerance: the unrounded delta against -max_drop minus the
  tolerance); cause texts print full-precision shares and ratios: boundary inclusive (E1, RG7 low/high/median, HD1, held_ratio, length), exclusive
  (pcset30, gain, goal), count (bass_line, legato, silent: no slack, never binding) or exact (terms); slack > 0 is inside
  the pass region and zero slack is marked `at_bound`; `passes` is the guard's own result. guard_status has five
  states (proven, failed, pending, heuristic, missing). The witness id is the fingerprint of the pins and every
  comparator and limit. RG7 rows gain cand_min and cand_max (report only). The witness never changes a verdict.
- **FR-023**: the decision-181 category MUST come from `review_evidence.category_181_record` (MG-3644's single
  definition, gross added and removed notes by event pairing, so a mixed add/remove step is never "171-none"), with
  `category_added` and `category_removed` beside it;
  E1 grandfathering follows decision 184 (the eight credited steps only) through the shared verdict code; the batch
  header `rules_stamp` is the rows' strict stamp when they agree.
- **FR-019**: `morph.py --deep` (local CLI only) MUST allow up to 200 settings and default the budget to 300 s,
  matching experiment.py's deep budget (4 x 50; the strength grid is finer, so the settings differ from a normal run's), `requested`
  reports 200 and `--emit-edits` writes up to 200 items. It is refused with `--edits` and on the MCP path.

### Key Entities

- **Batch input** (`mg.suggest.score_batch.input/1`): dialect, weights, lead, O pair, candidate pairs with ids.
- **Scorer batch report** (`mg.suggest.score_batch/1`): reader identity, O row, candidate rows, counts.
- **Acceptance batch report** (`mg.accept.batch/1`): rules stamp, switches, `scorer_starts`, mode, per-candidate
  records with scores, v1 terms, chart_v2, e1, guards, guard sections and `refused_by`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For N candidates the scorer program starts once (`scorer_starts` = 1 for N = 3 and N = 50).
- **SC-002**: On dev fixture candidates, every batch part equals the single-candidate output byte for byte (apart from
  `elapsed_seconds`) in 100% of compared parts.
- **SC-003**: A planted register-breaking candidate is refused by RG7 in guard-first mode and is not scored.
- **SC-004**: The test log records the wall time for 50 dev candidates with their strict verdicts (decision 146); the batch
  takes less time than 50 single accept.py runs, projected from 3 single runs timed in the same test (50 times their
  mean). The single scorer time is printed beside it.
- **SC-005**: Existing acceptance and scorer tests still pass unchanged.
- **SC-006**: Morph50 on the dev fixture with `--batch-score` scores 50 of 50 settings from one scorer start, with the
  same MIDI sha256 and scores (within 1e-12) as the full review, and the emitted file expands to 50 experiment choices.

## Assumptions

- All candidates in one batch share O, dialect, weights and lead (one batch per title).
- In batch mode the candidate's parent is taken to be O: the chain walk, source-span and parent-gain checks of single
  acceptance are not part of the batch; the batch screens and scores, and single acceptance stays the record of a
  crossing.
- Dev fixtures are the repository's chart fixtures and variants made from them in the test's temporary folder; no
  private Music data is read or committed.
