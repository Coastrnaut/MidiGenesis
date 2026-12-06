# Feature Specification: E11 X7b selection comparison and missingness audit

**Feature Branch**: `feat/mg-696-819-headless-flows`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-782 (R6-052), theme T12 (Selection and metric honesty); kind experiment; cost offline. Runs the
preregistered entry E11 (docs/lab/round6/experiments-r6.md#e11, entry sha256
`ca4a2b6a352d64786d34e374a5a828f469bc14db79b690309072245927b86fb1`) unchanged. Informs paper reasons C14-R1, C14-R2,
C14-R4; moves no claim reason (evidence weight census).

## Divergence note

Pre-built before MG-769; pass needs the frozen-build run after MG-769, in bulk through MG-786. Specify..implement ran
and the named test passes on development fixtures (a simulated studio CLI and a planted root holding the real E11 entry,
run with the slot's Release binaries; dry runs, never of record). The ranking command `studio lab rank` arrives with
MG-720 (R6-011), which MG-769 waits for; until then the development dry run ends `not_estimable` with every pool and
ranker in its coverage table. The registered run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-11/result.md remain the only open task.

## Why

The paper (C14) describes how MidiGenesis selects among candidates (Pareto front, composite score, Chebyshev scalarising,
weight sweep) and says objectives can be missing. E11 counts, on frozen candidate pools, how often the four rankers'
top picks differ in adherence and how often objectives are missing, so the selection text rests on a census rather than
on examples.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-05

- Q: Pool size? → A: Fixed in E11: 48 pools of 32 candidates; every pool ranked by all four rankers.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline
  check.
- Q: Which pools are the 48? → A: (lead decision, reversible) the 24 R6-004 main songs, two pools each; a pool is the
  song's plan realised with 32 engine seeds of the 20261203 family (pool a seeds 1..32, pool b seeds 33..64 after the
  family base), as E11's weight census states ("the pools are engine seeds of one plan").

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Census of the four rankers on frozen pools (Priority: P1)

The agent runs E11 through the preregistered runner. For each of the 48 pools the studio CLI ranks the 32 candidates
with each ranker (pareto, composite, chebyshev, sweep); the analysis records each ranker's top pick, its adherence pass
value (R6-007), the pools where the top picks differ in pass value, the missing objectives per pool, Kendall tau of the
objectives per pool, the objective-conflict diagnostic and the share of the composite's top 3 that are non-dominated
beside the random-ranking expectation.

**Why this priority**: this is the experiment's question.

**Independent Test**: `research.r6_e11`.

**Acceptance Scenarios**:

1. **Given** rankings for all 48 pools and 4 rankers, **When** the analysis runs, **Then** the outcome is `support`
   (complete census) and the result reports per ranker the top-pick pass rate, the discordant-pool count, missingness
   per pool and Kendall tau per pool as counts, proportions and point values; no test, no interval, no p.
2. **Given** a pool or ranker whose output is missing, **When** the analysis runs, **Then** the census is reported as
   incomplete: outcome `not_estimable` with a coverage table naming every pool x ranker cell and its status.
3. **Given** a studio build without `studio lab rank`, **When** E11 runs, **Then** the outcome is `not_estimable` with
   the reason and all 192 cells in the coverage table; nothing is contacted.
4. **Given** research's stated paper figures (optional `paper_figures.py` beside the analysis) that the census
   contradicts, **When** the analysis runs, **Then** the outcome is `contrary` with the differences listed.

### Edge Cases

- A studio call that crashes (exit code recorded) or times out is a pre-declared technical failure: excluded, counted
  and listed in the attempt log; its cell is not observed and the census is incomplete.
- A pool where every candidate has the same pass value (expected: one plan) gives 0 discordance by construction; it is
  counted, not dropped.
- A ranker that returns ties at the top: the first candidate in the ranker's order is its pick (recorded).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E11 MUST run through the R6-002 runner with the frozen entry hash; the product is reached only through
  `midigenesis_ws studio` / `midigenesis_studio_core studio` commands with JSON output.
- **FR-002**: The census MUST cover 48 pools x 4 rankers (192 cells); each pool holds 32 candidates.
- **FR-003**: Primary: per ranker, the adherence pass rate of its top pick; and the count of pools where the rankers'
  top picks differ in pass value.
- **FR-004**: Secondaries: missingness rate per pool, Kendall tau of objectives per pool, the objective-conflict
  diagnostic per pool, and the composite's top-3 non-dominated share beside the random-ranking expectation (RT-C13-1),
  reported as counts.
- **FR-005**: Outcome classes: `support` for a complete census; `not_estimable` for an incomplete census (with coverage);
  `contrary` when provided paper figures differ from the census. `null` is not used (E11: "Not applicable for a
  census"). No inferential test, no interval, no p.
- **FR-006**: Only pre-declared technical failures are excluded; each exclusion is counted and listed.
- **FR-007**: The result holds no prompt or reply text; offline only, 0 USD.

### Key Entities

- **Pool**: song id, pool label (a|b), 32 candidates (seed, objectives, pass value).
- **Ranking cell**: pool x ranker -> ordered candidates, top pick, missing objectives, status.
- **E11 result**: outcome, primary block, secondaries, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: 192 of 192 pool x ranker cells defined and either observed or listed in the coverage table.
- **SC-002**: 100% of planted gaps (missing pool, missing ranker output, crash) end `not_estimable` with the cell named.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e11` passes.

## Assumptions

- `studio lab rank --pool DIR --ranker pareto|composite|chebyshev|sweep` (MG-720) returns `{ranking[], missing_objectives[]}`
  and the pool directory format is the one MG-720 defines; the analysis discovers the command from the studio catalog
  and verifies its adapter on the frozen build (known issue until then).
- Pass values come from `studio adherence` (R6-007) on each candidate's plan and score.
- Seeds: the 20261203 family listed in the fixture manifest.
