# Feature Specification: E57 descriptive re-measurement, LLM plan vs parser-only route

**Feature Branch**: `feat/mg-783-812-experiment-prebuild2`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-812 (R6-221); kind experiment; cost offline. Runs the preregistered entry E57
(docs/lab/round6/experiments-r6.md#e57, frozen entry sha256
`c75912caa8b034fe5da8d568b44cd2d93767028ceb5bef944867209751f74a0d` in scripts/experiments/frozen.json) unchanged: the
accepted recorded plans of each LLM arm re-realised with their cell seeds next to the parser-only stand-ins P-text
and P-hint and the current-build engines A0-A3 on the same 30 tuning prompts and seeds, all scored against the R6-220
attribute sidecar with the notes-only realised key; a shuffled-brief control and a random valid-plan baseline;
reported descriptively beside the X8 counts. Evidence weight reanalysis: no claim family, no inferential p, moves no
claim reason (C01-R1, C01-R2, C02-R4, C13-R1 informed only).

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated studio CLI over a synthetic
30-prompt recorded corpus in the MG-286 cell schema read through the R6-220 loader, and a planted root holding the
real E57 entry run with the slot's Release binaries on one prompt and a reduced random baseline; dry runs, never of
record). The registered run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-57/result.md remain the only open task. MG-721 (statistics helpers) is in
another slot; this feature uses only the Wilson interval already on main. It reuses the MG-811 sidecar helpers
(`brief_targets`, `key_met`) in the R6-220 loader module.

## Clarifications

### Session 2026-12-06

Answered by the feature agent as reversible lead decisions (autonomous run; recommended option taken each time).

- Q: Which attributes make up a plan's matched and deranged "share" in the shuffled-brief control? → A: The tempo, metre and key that the target prompt states (hint or text); share = met / stated for that prompt, so a matched and a deranged share may have different denominators.
- Q: What denominator do the primary rates and the discordant counts b and c use? → A: The 30 prompts at seed 2026 (ITT); a prompt whose LLM cell is missing or not accepted counts as not satisfied; per protocol uses the prompts with an accepted plan.
- Q: Which seeds does the random valid-plan baseline use? → A: 2026 and 7 (the seeds of the Claude cells), 30 kept plans each; each plan is realised with that seed.
- Q: Does P-hint always receive the genre hint, or only when it names a preset? → A: Always (`--genre-hint`); the product decides whether the hint names a preset, as X8's proxy did, and the result records the preset it used.
- Q: How is the X8 statement "P-hint has the same key outcomes as P-text" turned into a decisive check on the evidence build? → A: As equality of the parsed key (`constraint_set.key`) of P-text and P-hint on every prompt and seed they run; realised-key differences between the two are reported, never decisive (their realisations differ in tempo and preset).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Realised-key satisfaction, LLM plan vs P-hint (Priority: P1)

The research lead runs E57 through the preregistered runner. Each accepted recorded plan is realised again with its
cell seed; the parser-only stand-ins P-text and P-hint and the engines A0-A3 realise each tuning prompt at the same
seeds on the evidence build. Every realisation is scored against the prompt's stated attributes, the key always from
the notes-only realised key. The lead reads the prompt-level realised-key satisfaction of claude-direct-mgl and of
P-hint at seed 2026 (intention to treat), each with a Wilson 95% interval, the discordant counts b (the LLM plan met
the key, P-hint did not) and c (the reverse), and the X8 counts beside them.

**Why this priority**: the primary metric of the entry.

**Independent Test**: `research.r6_e57`.

**Acceptance Scenarios**:

1. **Given** a recorded corpus and stand-ins whose realised keys are known, **When** the analysis runs, **Then** the
   primary reports claude-direct-mgl and P-hint satisfaction at seed 2026 over 30 prompts with Wilson intervals, b and
   c match the planted discordances, and the X8 rows sit beside them with their stated values.
2. **Given** a cell without an accepted plan, **When** the analysis runs, **Then** it counts as not satisfied (ITT)
   and is absent from the per-protocol table.
3. **Given** P-hint parses the same key as P-text on every prompt (the X8 statement that the hint never changes the
   key), **When** the analysis runs, **Then** the outcome is `support`; **Given** a prompt where P-hint's parsed key
   differs from P-text's, **Then** the outcome is `contrary` naming the prompt.
4. **Given** the recorded sources are absent, **When** E57 runs, **Then** no studio command runs and the outcome is
   `not_estimable`.

### User Story 2 - Secondary arms, controls and miss classes (Priority: P2)

The research lead reads the per-protocol version, claude-tools vs P-hint, local-llm and local-llm-tools vs P-hint
(paired only with stand-ins at the Qwen cells' seeds), each LLM arm vs P-text and vs A0-A3, the seed 7 tables, the
shuffled-brief control (each plan's matched minus deranged attribute share), the random valid-plan baseline
(chance-level satisfaction per attribute), the key misses of the stand-ins classified, tempo and metre of the LLM arms
reported as by-construction checks, and genre for the stand-ins only.

**Independent Test**: `research.r6_e57`.

**Acceptance Scenarios**:

1. **Given** the stand-in runs, **When** the analysis runs, **Then** every LLM arm has a comparison row against P-text,
   P-hint and each of A0-A3 at each seed it has cells for (satisfaction counts, Wilson intervals, b and c), Claude and
   local rows never pooled or compared with each other.
2. **Given** the fixed derangement of the 30 prompts (seed 20261203, no prompt mapped to itself), **When** the analysis
   runs, **Then** each accepted LLM plan has a matched and a deranged attribute share and their difference; the mean
   difference and the counts of plans with a positive, zero and negative difference are reported per arm.
3. **Given** 30 sampled valid plans per seed (kept only when `studio reproduce` compiles them), **When** the analysis
   runs, **Then** each attribute has a chance-level satisfaction rate over every plan and every prompt stating it.
4. **Given** a stand-in key miss, **When** the analysis runs, **Then** it is classified as hyphenated accidental (the
   prompt's tonic has a sharp or flat), bare tonic (the prompt states no mode), mode (tonic met, mode not) or other.

### Edge Cases

- A crash or timeout of a studio call is a pre-declared technical failure: the unit is excluded and listed, the census
  is incomplete and the outcome is `not_estimable` (tables still written).
- An accepted plan the evidence build refuses to realise (non-crash refusal) counts as not satisfied in ITT and per
  protocol, listed.
- A plan file whose sha256 differs from its cell is excluded, listed, never realised.
- A sampled random plan that does not compile is dropped and resampled (at most 10 attempts per kept plan); fewer than
  30 kept plans are reported with their number.
- A realised key that cannot be parsed counts as not satisfied and is listed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E57 MUST run through the R6-002 runner with the frozen entry hash, reach the product only through studio
  CLI commands with JSON output (`studio snapshot`, `studio reproduce`, `studio adherence`, `studio lab arm`), release
  configuration, and read the recorded cells only through the R6-220 corpus loader.
- **FR-002**: Units: prompts P001..P030; LLM arms claude-direct-mgl, claude-tools (Claude) and local-llm,
  local-llm-tools (Qwen) at their recorded seeds; an accepted plan is a cell graded bindable by the loader. Stand-ins
  P-text (prompt text only), P-hint (text plus the tempo hint and the genre hint) and A0-A3 (text plus both hints, as
  MG-286 ran them) via `studio lab arm --arm X --prompt T --seed S [--tempo-hint H --genre-hint G] --out F.mid`, at
  every (prompt, seed) that has an LLM cell.
- **FR-003**: Scoring: each realisation (`studio snapshot --input PLAN --seed S --out F.mid` for a plan, the lab arm SMF
  for a stand-in) is read by `studio adherence --plan P --score F.mid` (P the plan itself, or a fixed neutral plan for
  stand-ins and the brief left out): realised key (`realised_key`, notes only), realised tempo and metre
  (`score_vs_plan` actual values). They are judged against any prompt's sidecar attributes with the R6-007 tolerances:
  tempo within 0.5 BPM, metre exact, key by the MG-811 key rule (tonic, and mode family where the prompt states a
  mode; a church mode by its scale's pitch-class set). The plan's declared key never decides the key. Tempo and metre
  of an LLM plan are what it declares, so they are reported as by-construction checks.
- **FR-004**: Primary: prompt-level realised-key satisfaction of claude-direct-mgl and of P-hint at seed 2026,
  intention to treat (a cell without an accepted plan, a refused realisation or a missing cell is not satisfied),
  each with a Wilson 95% interval, and the discordant counts b (LLM met, P-hint not) and c (P-hint met, LLM not) with
  Wilson intervals of b/n and c/n, beside the X8 counts; descriptive, no test, no p.
- **FR-005**: Secondaries: the per-protocol version (prompts with an accepted plan only); claude-tools vs P-hint;
  local-llm and local-llm-tools vs P-hint at the Qwen cells' seeds (ITT and per protocol); each LLM arm vs P-text and
  vs A0-A3; seed 7 as a second description; shuffled-brief: per accepted LLM plan, matched minus deranged share of
  stated attributes met (derangement: a single-cycle permutation of the 30 prompts drawn with seed 20261203); random
  valid-plan baseline: per seed of the Claude cells (2026, 7), 30 plans sampled from the R6-166 grammar export
  (docs/mgl/grammar/mgl-1.grammar.json) by a standard-library sampler, kept when `studio reproduce` compiles them,
  each judged against every prompt: chance-level satisfaction per attribute; stand-in key misses classified (the four classes of
  US2-4); genre for the stand-ins (parsed genre equal to the stated genre), not estimable for LLM arms.
- **FR-006**: X8 rows stated before the run (seed 2026): P-text met the stated key in 20 of 30 prompts; P-hint in 20 of
  30; claude-direct-mgl vs P-text key discordants b = 10, c = 2; P-hint's key outcomes equal P-text's (the hint never
  changes the key). The stand-in and discordant counts are reported beside the observed values with the build
  difference that can explain a change (the evidence build's prompt grammar, never PromptKeyGrammar::Round1, which
  the result names; X8 judged the declared key, E57 the notes-only realised key); they never decide the outcome.
- **FR-007**: Outcome: `contrary` when P-hint's parsed key (`constraint_set.key`) differs from P-text's on any prompt
  and seed (the X8 statement the evidence build can falsify; each named); `support` otherwise; `not_estimable` when
  the recorded sources are absent, a unit is excluded for a crash or timeout, or no accepted plan exists at seed 2026;
  `null` is not used. `not_run` (wrong build, entry hash mismatch) is a blocker, never a result. The outcome never
  moves a claim reason.
- **FR-008**: Evidence under docs/lab/engineering/rounds/round6/results/E-57/: result.md, realisations.json (one row per
  LLM cell and stand-in run: arm, provider or stand-in, prompt, seed, status, realised key/tempo/metre, verdicts),
  comparisons.json (every arm-vs-stand-in row, ITT and per protocol), controls.json (shuffled-brief and random
  baseline) and x8.json; excluded units in attempts.jsonl through the runner.
- **FR-009**: Exit codes follow the R6-061 table only; the verdict is in result.outcome. Offline only: zero provider
  calls, zero outbound connections, 0 USD; recorded model ids and dates are data labels; evidence holds no credential
  or home-directory path.

### Key Entities

- **Realisation row**: id, arm, kind (llm | stand_in | random), provider (claude | local | none), prompt, seed, status
  (accepted | failed | refused | excluded | not_accepted | ran), realised {key, tempo, metre}, parsed {key, genre} for
  stand-ins, verdicts {tempo, key, metre, genre}.
- **Comparison row**: arm, against, provider, seed, n, arm_met, against_met, Wilson intervals, b, c, ITT and per
  protocol.
- **Control rows**: shuffled-brief per arm {plans, mean_difference, positive, zero, negative}; random baseline per seed
  {kept, attempts, per attribute {met, judged, rate}}.
- **X8 row**: statement, x8, observed, decisive, cause note.

## Success Criteria *(mandatory)*

- **SC-001**: Every LLM cell and every stand-in run appears in realisations.json with a status; no failed cell dropped.
- **SC-002**: Planted discordances are counted exactly (b and c); a planted P-hint key change ends `contrary` naming the
  prompt.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e57` passes.

## Assumptions

- The entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader lives at
  scripts/experiments/corpus.py (folder renamed 2026-12-05). Method note.
- The entry names `studio reproduce` (R6-009) for re-realisation; it writes no file, so the scored realisation comes
  from `studio snapshot` (equal SMF sha256); `studio reproduce` is used as the compile check of the random plans.
  Method note.
- The entry says "scored by R6-007 adherence against the sidecar"; the realised fields come from `studio adherence`
  and are judged against the sidecar with the R6-007 tolerances outside the call, so one realisation can be judged
  against its own brief, the deranged brief and every prompt (random baseline). Method note.
- The R6-166 grammar export lists productions and example sentences, not a generator; the sampler draws statement
  values (tempo, key, metre, sections) from the export's tonic/mode and terminal forms and adds example statements of
  the other productions. Method note.
- A0-A3 receive both hints, as MG-286 ran them (bench::generateArm through `studio lab arm`).
- No product change: mg_core stays Qt-free.
