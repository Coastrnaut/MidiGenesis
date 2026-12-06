# Feature Specification: E06 X4b edit-contract experiment

**Feature Branch**: `feat/mg-775-891-exp-analyze-route`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-775 (R6-031), theme T11 (edit-contract measurement); kind experiment; cost offline. Runs the
preregistered entry E06 (docs/lab/round6/experiments-r6.md#e06, entry sha256
`9b8c123b92e36b4a12467b3ec386331d75d9d3d803c5b22bcdc99189f4eee6dd`) unchanged. Evidence weight contrast, claim
family C07-R3 (one member), moves C07-R3; informs C07-R1 and C04-R4.

## Divergence note

Pre-built before MG-769 (schedule rule 1): MG-769 (the evidence build freeze, R6-230) is the only open predecessor.
Specify..implement..converge run with tests on development fixtures only (a simulated studio CLI and MCP host, and a
bounded dry run of the real entry on a planted root with the slot's Release binaries; dry runs are never of record).
Pass needs the registered run on the R6-230 evidence build after MG-769, with its result.md, cases.json,
cases-result.json and manifest under docs/lab/engineering/rounds/round6/results/E-06/; that run stays the one open task.

## Why

Claim C07 says the edit contract (locks, declared scope, stale-base refusal) protects the person's locked material
without getting in the way of legitimate edits. A lock that also refuses edits next to it (a neighbour note, a note that
ends exactly where the lock starts) has a hidden cost: principals learn to avoid locked areas or the person removes
locks. E06 measures that cost (false refusals of lock-adjacent proposals), checks that edits far from every lock are
never refused, and counts whether any accepted change is ever lost when two principals edit the same song one after the
other.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-06

- Q: Who are the principals? → A: scripted CLI and MCP clients; no providers. The CLI principal is a script calling
  `midigenesis_ws studio`; the MCP principal is a script speaking JSON-RPC to the local stdio host `midigenesis_ws_mcp`.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; no LLM evidence is used (the proposals are scripted), and no mock arm is reported as a model
  result.
- Q: What is one "pair"? → A: (lead decision, reversible) two proposals by different principals in one fresh workspace:
  the concurrent change by the other principal (a disjoint velocity edit, accepted first) and then the case's own
  proposal by the case's principal, prepared against the head read after the concurrent change. The case's principal
  decides which principal-group (150 each) the pair counts in; the concurrent change exists so that every pair can lose
  an accepted change (the lost-change census).
- Q: Which error codes count as "refused by the lock or scope check"? → A: (lead decision, reversible) the frozen set
  ws.service.locked, ws.service.lock_override_required, ws.service.out_of_scope, ws.service.scope, ws.merge.locked,
  ws.merge.conflicts (reason rule below), ws.merge.out_of_scope and ws.merge.scope (the lock and scope family of src/workspace); the MCP
  code is the text before the first colon of the tool's error text. ws.service.stale is the stale class; every other
  code is `other` and named.
- Q: What does "semantic merge check on (R6-030)" mean on these paths? → A: the MCP principal's merge is
  `song.promote`, whose report carries the semantic findings when the merge action computes them; the CLI principal's
  `studio edit apply` is not a merge. Semantic flags are counted per promote report (0 when the field is absent) and
  never approved by the script (no `accept_semantic`); a `ws.merge.semantic` refusal is class `other`.
- Q: How is the RT-C07-2 case built? → A: (lead decision, reversible) the concurrent change transposes every note of
  the song's harmony track (the first track whose role is chords, keys or pads, else the second track) in a two-bar
  window by +2 semitones; the case's proposal then sets one lead note in that window to a pitch class of the window's
  old chord (a part written against the since-changed harmony). Committing is the conceded, expected behaviour; the
  commit share is reported against the red-team's "more than half".
- Q: What does the person do in a locks-off pair? → A: (lead decision, reversible, found while probing the slot
  build) the person adds the same region lock and removes it again (`studio lock remove --lock rlN
  --allow-lock-override`, the person's explicit override) before the concurrent change. A person's lock change detaches
  an attached plan; without the add-and-remove step the MCP principal's first change on a freshly imported song is
  refused as a plan conflict (`ws.merge.conflicts`, reason plan_not_merged: plans are never merged), so locks-on and
  locks-off pairs would start from different plan states. That refusal is a product property reported as a finding,
  not a false refusal.
- Q: How is a `ws.merge.conflicts` refusal classed? → A: the MCP principal previews the promote (apply false, read
  only) in the same host process before applying it; the preview's conflict reasons are appended to the code
  (`ws.merge.conflicts/<reasons>`). The refusal is lock_scope when a reason is `locked` or names scope; a refusal
  whose reasons are all others (for example plan_not_merged) is `other`; a conflict refusal without named reasons
  counts as lock_scope (conservative).
- Q: Which outcome does "adjacent upper bound above 0.1" give? → A: the falsifier makes the result not `support`:
  `contrary` when the point rate is at least 0.10, `null` when the rate is below 0.10 but the one-sided p is >= 0.05
  (the Wilson upper bound then lies above 0.10).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Adjacent false-refusal rate (Priority: P1)

The agent runs E06 through the preregistered runner. For each frozen adjacent case a fresh workspace is made from an
R6-004 song, the person locks a bar region of one track, a concurrent change by the other principal is accepted first,
and the case's principal (CLI or MCP) then submits a proposal, prepared against the current head, that touches the
lock's boundary but changes no locked note. The analysis counts the proposals refused by the lock or scope check
(false refusals), tests the rate against 0.10 with a one-sided exact binomial test and reports the Wilson interval.

**Why this priority**: the entry's primary (n = 300 pairs, 150 per principal, locks on).

**Independent Test**: `research.r6_e06`.

**Acceptance Scenarios**:

1. **Given** principals whose adjacent proposals all commit, **When** the analysis runs, **Then** the false-refusal
   rate is 0 with its Wilson interval, the raw one-sided p is recorded and the outcome is `support`.
2. **Given** a planted lock check that refuses a fifth of the adjacent proposals, **When** the analysis runs,
   **Then** the rate is at least 0.10 and the outcome is `contrary`, reported like a supporting result.
3. **Given** a build without the lock, edit or MCP commands the entry needs, **When** E06 runs, **Then** the outcome
   is `not_estimable` with the reason and a coverage table.

### User Story 2 - Disjoint check and lost-change census (Priority: P1)

The same procedure runs proposals disjoint from every lock and every concurrent change. Any refusal of a disjoint
proposal fails the check; after every pair the final song is read back and every accepted change (the concurrent one
and the case's own when it committed) must be present.

**Why this priority**: the entry's falsifier: one lost accepted change or one disjoint false refusal makes the outcome
`contrary`.

**Independent Test**: `research.r6_e06`.

**Acceptance Scenarios**:

1. **Given** a planted host that drops the concurrent change when the second proposal commits, **When** the analysis
   runs, **Then** the lost-change count is above 0 and the outcome is `contrary`.
2. **Given** a planted host that refuses one disjoint proposal, **When** the analysis runs, **Then** the disjoint
   check fails and the outcome is `contrary`.

### User Story 3 - Secondary conditions and red-team case (Priority: P2)

The analysis reports, with Wilson intervals and raw p values Holm-adjusted within the entry, the adjacent
false-refusal rate with locks off and per principal; the refusal rate of overlapping proposals (which change a locked
note and must be refused with locks on); stale-base refusals counted apart (E60's design property, never a false
refusal); semantic flags per merge; and the red-team case RT-C07-2 (a part written against a since-changed harmony,
expected to commit in more than half of the planted cases).

**Why this priority**: the entry's secondaries.

**Independent Test**: `research.r6_e06`.

**Acceptance Scenarios**:

1. **Given** observed pairs of every condition, **When** the analysis runs, **Then** each secondary appears with its
   count, denominator, Wilson interval and (for the rate tests) raw and Holm-adjusted p.
2. **Given** an overlapping proposal that commits with locks on, **When** the analysis runs, **Then** it is listed as
   a lock leak in the secondaries (a defect the result names, with a note asking for a bug report); the outcome
   stays decided by FR-009 alone, because the entry's falsifier does not include leaks.

### Edge Cases

- A crash (exit code recorded) or timeout of a call is a pre-declared technical failure: excluded, counted and listed in
  attempts.jsonl; its pair is not observed. No pair is ever excluded because of a value it produced (a refusal, a
  lost change or a semantic flag). When fewer than all primary pairs are observed the primary is computed on
  the observed pairs only if no pair was lost to anything but a technical failure; otherwise the outcome is
  `not_estimable` with the coverage table.
- A song with no note that can serve a case (for example no note before the lock on the chosen track) is resolved by the
  frozen fallback rule of the case generator (next bar window, then next track); a case that still has none is
  `not_observed` with the reason and counted.
- A refusal for a stale base is never a false refusal: every proposal is prepared against the head read just before it.
- cases.json differs from the generator's output: the run is `not_estimable` (the frozen case set was edited).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E06 MUST run through the R6-002 runner with the frozen entry hash; the CLI principal and the person's
  setup reach the product only through `midigenesis_ws studio` commands with JSON output, the MCP principal only
  through the local stdio host `midigenesis_ws_mcp`; every call is recorded in attempts.jsonl.
- **FR-002**: Every pair runs in a fresh workspace imported from one R6-004 song; pairs are independent units.
- **FR-003**: The frozen case set (cases.json beside the analysis, regenerated byte-identically by the case
  generator with seed 20261203) fixes per case: song, principal (cli | mcp), condition (adjacent | disjoint |
  overlapping | rt_c07_2), locks (on | off), edit kind and the rank that selects the edited note, and the expected
  decision (commit or refuse) of every case before the run.
- **FR-004**: Conditions and sizes: adjacent with locks on, 300 pairs (150 per principal; the primary); adjacent with
  locks off, 300 pairs (150 per principal); disjoint with locks on, 300 pairs (150 per principal; the check);
  overlapping with locks on, 60 pairs (30 per principal); RT-C07-2, 30 pairs (15 per principal).
- **FR-005**: A locked note is a note whose sounding interval overlaps the locked region's tick range on the locked
  track (the documented region-lock rule); an adjacent proposal changes only an unlocked note on the locked track that
  ends at or before the region start or starts at or after the region end, and leaves it unlocked; a disjoint proposal
  changes a note on another track at least two bars away from the region and from the concurrent change; an
  overlapping proposal changes a locked note.
- **FR-006**: A false refusal is a refusal by the lock or scope check (error codes of the locked, scope and merge
  conflict family) of a proposal whose expected decision is commit; a stale-base refusal and any other refusal are
  counted apart and named.
- **FR-007**: Primary: false-refusal rate of the adjacent locks-on pairs (both principals pooled), one-sided exact
  binomial test against 0.10 (H1: below), raw p recorded, Wilson 95% interval, minimum detectable effect at the
  achieved n; fallback (logged deviation only): the Wilson upper bound below 0.10.
- **FR-008**: Secondaries: adjacent locks-off rate and per-principal rates (each with exact binomial p against 0.10,
  Holm within the entry, Wilson interval); disjoint false refusals (check, invariant 0); lost accepted changes (census,
  expected 0); overlapping refusal rate and lock leaks; stale-base refusals; semantic flags per merge; RT-C07-2 commit
  share.
- **FR-009**: Outcome: `contrary` when any accepted change is lost, any disjoint proposal is falsely refused, or the
  primary rate is at least 0.10; `support` when the primary's raw one-sided p < 0.05 and its rate < 0.10; `null`
  otherwise (rate below 0.10 but not distinguished from it); `not_estimable` when the frozen case set differs or
  pairs are missing for a reason other than a technical failure. The Holm-adjusted decision is made once in R6-090.
- **FR-010**: The case set and the per-pair results are written as cases.json and cases-result.json beside the result.
- **FR-011**: No provider, no network, 0 USD; no product change (scripts, tests and docs only).

### Key Entities

- **Case**: id, song, principal, condition, locks, edit kind, note rank, expected decision.
- **Pair result**: case fields plus status (observed | not_observed: reason | excluded), committed, error code,
  refusal class (lock_scope | stale | other), concurrent change present, own change present, locked material intact,
  semantic flags.
- **E06 result**: outcome, primary (rate, count, n, Wilson interval, raw p, MDE), secondaries, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every one of the 990 frozen pairs is observed or listed with its status in the coverage table.
- **SC-002**: On planted data the analysis returns the expected outcome in 100% of the planted cases (all commit ->
  support; a fifth refused -> contrary; lost change -> contrary; disjoint refusal -> contrary; missing command ->
  not_estimable; crash -> excluded and listed).
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e06)$"` passes.

## Assumptions

- The person's lock setup uses `studio lock add --kind region --start-bar A --end-bar B --tracks T` (a two-bar region on
  one track); note-level and section locks are not varied (one lock kind keeps the case set at the entry's size).
- The CLI principal edits with `studio edit apply --ops FILE --base-revision BASE`; the MCP principal reads with
  `song.read`, proposes with `song.propose` and the merge into main is `song.promote` (a read-only preview, then apply), under the launch
  grants `--grant-propose --grant-merge main` (the person's explicit launch decision, recorded in the manifest).
- The R6-004 songs are LLM-written plans (MG-659); the result says so.
