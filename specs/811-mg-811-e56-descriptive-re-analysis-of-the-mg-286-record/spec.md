# Feature Specification: E56 descriptive re-analysis of the MG-286 recorded arms

**Feature Branch**: `feat/mg-783-812-experiment-prebuild2`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-811 (R6-198); kind experiment; cost offline. Runs the preregistered entry E56
(docs/lab/round6/experiments-r6.md#e56, frozen entry sha256
`b15a0d986f2479b4681a268d8272d3c0137b8934ad95110760df81fd4fd54680` in scripts/experiments/frozen.json) unchanged on
the recorded MG-286 cells read through the R6-220 corpus loader, with no provider call: every accepted plan
re-realised with its cell seed, scored by `studio adherence` against the prompt's stated attributes from the R6-220
attribute sidecar, the A4 refinement re-derived offline with `studio lab`, and the recorded arms described paired by
prompt within provider next to the X8 counts. Evidence weight reanalysis: no claim family, no inferential p, moves no
claim reason (C05-R1, C01-R2, C02-R4, C11-R1 are informed only).

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated studio CLI over a synthetic
30-prompt recorded corpus in the MG-286 cell schema, read through the R6-220 loader, and a planted root holding the
real E56 entry run with the slot's Release binaries on a two-cell synthetic corpus; dry runs, never of record). The
registered run on the R6-230 evidence build over the recorded cells and its result
docs/lab/engineering/rounds/round6/results/E-56/result.md remain the only open task. MG-721 (statistics helpers) is in
another slot; this feature uses only the helpers already on main (Hodges-Lehmann, percentile bootstrap).

## Clarifications

### Session 2026-12-06

Answered by the feature agent as reversible lead decisions (autonomous run; recommended option taken each time).

- Q: Do attributes the sidecar marks as stated through a hint (the tempo of every tuning prompt) count in a cell's adherence? → A: Yes: the recorded arms received the hints, so hint and text attributes are both stated; only null attributes and genre are left out.
- Q: How does a prompt with cells at two seeds enter the prompt-level rate? → A: As the mean of its cells' pass values (0 or 1) in that arm; a prompt with no cell in an arm is absent from that arm's rate and from its pairings.
- Q: Is an accepted plan that the evidence build refuses to realise a per-protocol failure or left out? → A: A failure in both ITT and per protocol (score 0, listed): it was accepted by the recorded run and only a crash or timeout excludes.
- Q: Does a crash or timeout on one cell make the whole result `not_estimable` even though the tables can still be written? → A: Yes: the census is then incomplete, so no X8 agreement is claimed; tables and the excluded list are still written.
- Q: Which declared attributes does the X8 statement "tempo, key and metre met per protocol by 100%" cover for a prompt that states no metre? → A: Only the attributes the prompt states (metre in 2 of 30 prompts): the per-protocol declared-attribute rate is the share of accepted Claude plans whose `plan_vs_brief` passes every stated field.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recorded Claude arms re-described on the evidence build (Priority: P1)

The research lead runs E56 through the preregistered runner. Every accepted recorded plan of the Claude arms
(claude-direct-mgl, claude-tools) is checked against its cell's plan hash, realised again with its cell seed and scored
against the stated attributes of its prompt. The lead reads, per arm, the prompt-level stated-attribute adherence pass
rate (intention to treat: a cell without an accepted plan scores 0) and the paired difference claude-tools minus
claude-direct-mgl with its Hodges-Lehmann shift and percentile bootstrap 95% interval, the per-protocol version beside
it, and whether the re-described counts agree with the X8 counts stated before the run.

**Why this priority**: the primary metric of the entry and its agreement with X8.

**Independent Test**: `research.r6_e56`.

**Acceptance Scenarios**:

1. **Given** a recorded corpus whose Claude cells match the X8 counts (claude-direct-mgl 28 accepted and 2 failed
   cells at seed 2026, claude-tools 30 accepted) and whose plans declare the stated tempo, key and metre, **When** the
   analysis runs, **Then** each arm has its ITT and per-protocol pass rates, the paired difference has a
   Hodges-Lehmann shift and a 95% interval over the 30 prompts, the X8 comparison lists no disagreement and the
   outcome is `support`.
2. **Given** a failed cell, **When** the analysis runs, **Then** it is never excluded: it scores 0 in the ITT rate and
   is absent from the per-protocol rate.
3. **Given** a plan file whose sha256 differs from its cell, **When** the analysis runs, **Then** that cell is excluded,
   listed with its reason and never realised.
4. **Given** re-described counts that contradict X8 (an accepted count or a per-protocol declared-attribute rate that
   differs), **When** the analysis runs, **Then** the outcome is `contrary` and each disagreement is named with the
   X8 value and the observed one.
5. **Given** the recorded sources are absent from the checkout, **When** E56 runs, **Then** no studio command runs and
   the outcome is `not_estimable` naming the absent sources.

### User Story 2 - A4, the local arms and the integrity census (Priority: P2)

The research lead reads the accepted-plan rate per arm, the A4 description (A4 shares its plan with the
claude-direct-mgl cell of the same prompt and seed, so plan-level A4 adherence equals direct by construction; the
score-level fields of the refined score re-derived with the MG-281 refinement offline), the local-llm-tools vs
local-llm pairing (ITT and per-protocol), and the integrity census of plan hashes; Claude and local tables sit side by
side and are never pooled or compared.

**Independent Test**: `research.r6_e56`.

**Acceptance Scenarios**:

1. **Given** A4 cells that share their plan with a direct cell, **When** the analysis runs, **Then** each is refined
   offline from that plan with the cell seed and the A4 row reports the initial and refined score-level values, their
   paired shift over prompts with a 95% interval, and states that plan-level A4 adherence equals direct by
   construction.
2. **Given** an A4 cell with no shared direct plan, **When** the analysis runs, **Then** it is listed as not
   refinable, never synthesised.
3. **Given** the local cells, **When** the analysis runs, **Then** local-llm-tools minus local-llm has ITT and
   per-protocol rates and a paired shift with interval, in a table apart from the Claude table.
4. **Given** the census, **When** the analysis runs, **Then** every LLM cell of every arm is counted as plan hash
   matching, plan hash differing, or without a plan (failed or missing).

### Edge Cases

- A crash or timeout of a studio call on a cell is a pre-declared technical failure: the cell is excluded and listed;
  the census is then incomplete and the outcome is `not_estimable` (tables are still written).
- An accepted plan that the evidence build refuses to realise (non-crash refusal) is not excluded: it scores 0 on
  every attribute (ITT and per-protocol) and is listed.
- A prompt with no cell in one arm of a pairing leaves that pairing; the number of prompts used is stated.
- A prompt with no accepted cell in one arm of a pairing leaves the per-protocol pairing only.
- An attribute the sidecar holds as absent (null) is not part of that prompt's adherence; genre is never scored (MGL
  has no genre field).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E56 MUST run through the R6-002 runner with the frozen entry hash, reach the product only through studio
  CLI commands with JSON output (`studio snapshot`, `studio adherence`, `studio lab critique-loop`), release
  configuration, and read the recorded cells only through the R6-220 corpus loader.
- **FR-002**: Units: the MG-286 cells of the arms claude-direct-mgl, claude-tools, A4, local-llm and local-llm-tools
  on prompts P001..P030 at their recorded seeds (Claude 2026 and 7; Qwen 2026, 7 and 99). An accepted plan is a cell
  graded bindable by the loader (status ok, a plan file whose sha256 equals its cell's mgl_sha256); the cells'
  `accepted` field is never used.
- **FR-003**: Each accepted plan is realised with its cell seed (`studio snapshot --input PLAN --seed S --out F.mid`)
  and scored with `studio adherence --plan PLAN --brief B --score F.mid`, where B is the prompt's stated attributes
  from the R6-220 sidecar written as a brief_targets file (tempo, metre where stated, key when a mode is stated: a
  bare tonic would read as major, so it is judged by the key rule only).
  A cell passes when every stated attribute is met: tempo and metre as `plan_vs_brief` judges them (the plan declares
  them; by construction for the realisation), key from the notes-only realised key (`realised_key`): tonic equal and,
  where the prompt states a mode, mode family equal (major or minor; a church mode compared by its scale's pitch-class
  set). The plan's declared key never decides the key.
- **FR-004**: Primary: prompt-level adherence pass rate per arm, unit = prompt (mean over the seeds present),
  intention to treat (a cell without an accepted plan, a refused realisation or a failed cell scores 0); the paired
  difference claude-tools minus claude-direct-mgl per prompt with the Hodges-Lehmann shift and a percentile bootstrap
  95% interval (10,000 resamples, seed 20261203, prompts resampled), as a description of these units; no test, no p.
  The per-protocol version (accepted plans only; a prompt with no accepted plan in an arm leaves that pair) beside it.
- **FR-005**: Secondaries: accepted-plan rate per arm; A4 vs claude-direct-mgl on score-level fields (each A4 cell
  sharing its plan with a direct cell refined with `studio lab critique-loop --mode a1 --song PLAN --compile-seed S
  --seed S`: initial and final scores, improvement, accepted proposals; per-prompt paired shift final minus initial
  with Hodges-Lehmann and bootstrap interval; plan-level A4 adherence equals direct by construction, stated);
  local-llm-tools vs local-llm (ITT and per-protocol, paired shift with interval); per-attribute pass counts per arm;
  integrity census (plan hash matching, differing, no plan) per arm; Claude and local tables never pooled or compared.
- **FR-006**: X8 agreement, stated before the run: at seed 2026 claude-direct-mgl has 28 accepted and 2 failed cells
  and claude-tools 30 accepted; tempo, key and metre declared by the plan meet the stated attributes in 100% of the
  accepted plans of both Claude arms (per protocol, every field the prompt states passing: tempo and metre as
  `plan_vs_brief` judges them, the plan's declared key (`declared_key`) by the FR-003 key rule). Each is compared with
  the observed value.
- **FR-007**: Outcome: `support` when every X8 count of FR-006 agrees; `contrary` when any disagrees (each named with
  the X8 and observed values); `not_estimable` when the recorded sources are absent, a cell is excluded for a crash or
  timeout, or no accepted plan is observed; `null` is not used (no predicate on an interval). `not_run` (wrong build,
  entry hash mismatch) is a blocker, never a result. The outcome never moves a claim reason.
- **FR-008**: Evidence under docs/lab/engineering/rounds/round6/results/E-56/: result.md, cells.json (one row per
  cell: id, arm, provider, label, prompt, seed, status, per-attribute verdicts, pass), arms.json (rates, pairings,
  A4, census) and x8.json (stated vs observed); excluded plans in attempts.jsonl through the runner.
- **FR-009**: Exit codes follow the R6-061 table only; the verdict is in result.outcome. Offline only: zero provider
  calls and zero outbound connections, 0 USD; recorded model ids and dates are data labels; evidence holds no
  credential or home-directory path.

### Key Entities

- **Cell row**: id, arm, provider, label (recorded model and date), prompt, seed, status (accepted, failed, refused,
  excluded), attribute verdicts {tempo, key, metre: met | not_met | not_stated}, pass.
- **Arm table**: arm, provider, cells, accepted, ITT rate, per-protocol rate, per-attribute counts.
- **Pairing**: arms, prompts used, ITT and per-protocol mean difference, Hodges-Lehmann shift, interval.
- **X8 row**: statement, X8 value, observed value, agrees.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of the LLM and A4 cells appear in the census with a status; no failed cell is dropped.
- **SC-002**: A planted plan-hash mismatch is excluded and listed; a planted count that differs from X8 ends
  `contrary` naming it.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e56` passes.

## Assumptions

- The entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader lives at
  scripts/experiments/corpus.py (folder renamed 2026-12-05). Method note.
- The entry names `studio reproduce` (R6-009) for re-realisation; it prints the SMF hash but writes no file, so the
  realisation that adherence scores comes from `studio snapshot` with the same plan and seed (its SMF sha256 equals
  the reproduce hash). Method note.
- No `studio lab` mode is called A4; the MG-281 refinement that A4 recorded is `studio lab critique-loop --mode a1`
  (default budget 24 proposals; the recorded A4 budget is not in the cells). Method note.
- Genre is never scored (MGL has no genre field); hint-stated attributes count (see Clarifications).
- No product change: mg_core stays Qt-free.
