# Feature Specification: MG-286 Comparative benchmark

**Feature Branch**: `worktree-agent-ace1233ba474d8409` (spec directory `286-mg-286-comparative-benchmark`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-286 Comparative benchmark: Compare procedural baseline, advanced algorithms, local LLM, Claude direct MGL, Claude tools and critique/evolution under matched budgets. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Held-out prompts, paired scores, costs, time and actual real-model results or blockers. Use existing MidiGenesis code and preserve historical gates."

**Run context**: autonomous run without owner consent, credentials or budget for any model provider. The offline
arms are run and reported; every real-model arm is reported as blocked. The sealed holdout prompts are not read in
this run: the benchmark runs on the 30 tuning prompts, and the held-out evaluation is a separate owner-run mode that
verifies the preregistered hash before reading the file. Results are differences in registered conformance metrics,
not statements about musical quality, and no other product is compared.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. Genuine blockers: model-provider consent,
credentials and budget (real-model arms); the owner-run final evaluation on the holdout.

- Q: Which existing engines implement each arm? → A: A0 = round-1 path: prompt compiler, algorithmic planner, song request, `composeSong`. A2 = the same plan converted to MGL (legacy-plan migration 0 -> 1) and compiled by the MGL compiler with the registered generators (round-2 path), no critique. A1 = A2 followed by offline critique-guided refinement. A3 = direct preset request (genre preset, tempo and key from the compiled prompt, no plan sections) followed by the same critique-guided refinement. This operationalises the v1 arm descriptions; it is stated in the report.
- Q: What fitness and budget does critique iteration use? → A: offline critique (MG-281) from the default critic metrics; fitness = mean normalised value of the conformance metrics among them (melody.leap_recovery, interval.gap_fill, harmony.chord_tone_ratio, rhythm.accent_alignment), unknown values skipped; 24 proposals per cell for both A1 and A3, same seed. O5 (interval.gap_fill) is part of the fitness, so A1/A3 gains on O5 are partly by construction; the report says so. No primary outcome (O1, O3) is in the fitness.
- Q: How are the prompt hints used? → A: the prompt text goes through the prompt compiler; the hint tempo is used when the text gives none and the hint genre when it maps to a preset id and the text gives none. Hints never override the text.
- Q: Which statistical settings apply on the tuning set? → A: the preregistered ones (Wilcoxon, Holm over the 12-cell family with O6 and A4 cells not run, rank-biserial, 10 000 bootstrap resamples, seed 20261130), labelled exploratory development results because the confirmatory analysis is on the holdout.
- Q: How is the committed report kept honest? → A: `docs/benchmarks/round2-comparative-tuning.json` holds the deterministic part; a CTest recomputes every comparison from the report's own cells and regenerates a sample of cells exactly; another CTest runs a reduced benchmark twice and requires identical output. Wall times are in a separate, non-checked section.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare the offline arms on paired prompts (Priority: P1)

The owner runs one command and gets, for every tuning prompt and seed, the pieces of each offline arm of the
preregistration (A0 round-1 procedural baseline, A1 round-2 system with critique iteration, A2 = A1 without critique,
A3 = A1 without MGL planning), the preregistered metric outcomes O1..O5 of each piece, the paired differences for
each preregistered comparison, the Wilcoxon signed-rank test, Holm correction, rank-biserial effect size with a
bootstrap interval, the evaluation count, the wall time and the cost of each arm.

**Why this priority**: paired scores, costs and time are the acceptance criterion; the offline arms are the only
arms that can run now.

**Independent Test**: a reduced run (3 prompts x 1 seed, small budget) is byte-identical when repeated (timing
excluded), every arm has a value or an explicit "unknown" for every outcome, and critique arms have equal budgets.

**Acceptance Scenarios**:

1. **Given** the tuning prompt set and seeds, **When** the benchmark runs, **Then** every (arm, prompt, seed) has
   O1..O5 values (or unknown, counted), a MIDI hash, evaluations used and milliseconds, and the cost is 0 with 0
   network calls.
2. **Given** two critique arms (A1, A3), **When** the benchmark runs, **Then** both use exactly the same proposal
   budget and the report says so; arms without critique report 1 evaluation.
3. **Given** a metric that is unknown for one side of a pair, **When** the comparison is computed, **Then** that pair
   is excluded and counted (preregistration rule).

---

### User Story 2 - Real-model arms are reported as blocked, never faked (Priority: P1)

The report lists local LLM (Qwen through LM Studio), Claude direct MGL, Claude tool orchestration and arm A4, each
with status "blocked" and the reason (no owner consent, credentials or budget). No provider is called; mock
providers are protocol tests and never appear as results.

**Why this priority**: the acceptance criterion requires "actual real-model results or blockers".

**Independent Test**: the report contains the four blocked entries with zero results, and the comparison A4 vs A1
is "not run" and enters the Holm family with p = 1.

**Acceptance Scenarios**:

1. **Given** no owner-enabled provider, **When** the benchmark runs, **Then** each real-model arm has status
   "blocked", a reason, and no metric values.

---

### User Story 3 - Held-out evaluation only through the sealed procedure (Priority: P2)

For the final evaluation the owner runs the benchmark in final-evaluation mode on the holdout prompt file. The tool
first checks that the file's hash equals the commitment in the frozen preregistration and refuses otherwise. In
normal mode the tool refuses any prompt set that is not the tuning set.

**Why this priority**: the acceptance criterion names held-out prompts; the protocol forbids looking at them during
development.

**Independent Test**: on temporary prompt files written by the test, a wrong hash is refused, a holdout-labelled
set is refused without final-evaluation mode, and a matching hash is accepted; no test reads the real holdout file.

**Acceptance Scenarios**:

1. **Given** a prompt file whose hash differs from the expected commitment, **When** it is loaded, **Then** it is
   refused (`bench.hash_mismatch`) before its prompts are parsed.
2. **Given** normal mode and a set labelled holdout, **When** loaded, **Then** it is refused (`bench.sealed`).

### Edge Cases

- A prompt the planner cannot satisfy: the arm falls back as its pipeline defines and the report notes it; a
  generation failure is recorded per cell (`failed`), never dropped silently.
- All differences zero for a comparison: p = 1, r = 0, noted.
- Fitness of the critique loop overlaps an outcome metric: the report names the overlap (O5 interval.gap_fill).
- Timing differs between runs and machines: wall time is reported separately and excluded from the deterministic
  report hash.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The benchmark MUST run arms A0, A1, A2 and A3 as defined in the preregistration, with a documented,
  deterministic mapping of each arm to existing engines.
- **FR-002**: Critique arms MUST share the same proposal budget, fitness and seed; the report MUST state the budget,
  evaluations used and the fitness metrics.
- **FR-003**: Each cell MUST record O1..O5 (value or unknown), MIDI hash, evaluations, wall time, tokens 0, cost 0 and
  network calls 0.
- **FR-004**: Comparisons MUST use paired (prompt, seed) differences, Wilcoxon signed-rank, rank-biserial r with
  bootstrap interval and Holm over the 12-cell primary family (human O6 cells and A4 cells not run, p = 1).
- **FR-005**: Real-model arms (local LLM, Claude direct MGL, Claude tools, A4) MUST be reported as blocked with
  reasons and no values; no provider is called.
- **FR-006**: Prompt sets MUST be loaded only after their hash is checked where an expected hash is given; normal
  mode MUST refuse a holdout set; final-evaluation mode MUST require the holdout hash of a frozen preregistration.
- **FR-007**: The report MUST state that results are metric differences on the tuning set (development data), not
  the preregistered confirmatory holdout analysis and not quality claims.
- **FR-008**: The deterministic part of the report MUST be byte-identical across runs and between Debug and Release.
- **FR-009**: The committed tuning-set report MUST be reproducible by the tool and checked by a test.
- **FR-010**: Everything MUST be offline, Qt-free in the core, and never read the holdout file in tests.
- **FR-011**: The critique fitness MUST exclude the primary outcome metrics and the report MUST name any overlap
  between fitness and secondary outcomes.
- **FR-012**: Prompt hints MUST only fill values the prompt text leaves unset.

### Key Entities

- **Arm**: id, kind (offline / blocked), engine mapping, critique budget, status, reason.
- **Cell**: arm, prompt, seed, outcome values, MIDI hash, evaluations, milliseconds, status.
- **Comparison result**: comparison, outcome, pairs, excluded, W+, W-, p, Holm, r, interval, mean difference.
- **Benchmark report**: config, prompt set and hash, arms, cells, comparisons, family, blocked arms, limitations.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The full tuning run covers 4 offline arms x 30 prompts x 3 seeds = 360 cells with 0 silent drops.
- **SC-002**: Repeated runs produce identical deterministic reports (byte-identical).
- **SC-003**: Critique arms use identical budgets (difference 0) in 100% of cells.
- **SC-004**: 4 real-model arms are listed as blocked with 0 reported values.
- **SC-005**: 100% of sealed-procedure negative cases (wrong hash, holdout in normal mode) are refused.

## Assumptions

- "Advanced algorithms" maps to A2 (round-2 MGL planning and strategies without critique), "critique/evolution" to
  A1 (and its ablation A3), "procedural baseline" to A0.
- Seeds 2026, 7 and 99 (the round-1 benchmark seeds) are used for the tuning run.
- Wall time is measured on the development machine only and is indicative.
