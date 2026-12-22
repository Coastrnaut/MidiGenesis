# Feature Specification: MG-2309 Between-plan and between-seed distance in the seed variation report

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2309-mg-2309-extends-mg-085-originality-screening`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2309 (extends MG-085 Originality screening; source R8-036, unit CX014-0207: compare between-plan and between-seed distances per preset). AC-1: compare between plan between seed distance @ variation-report [extension]. Test backlog.r8_036.ac01 [fail: planted: MG-085 behaviour reverted to its passed state, so this ask fails]."

## Reading of the ledger text (smallest testable reading)

The ledger text is terse. The source unit (CX014-0207) asks to "compare between-plan and between-seed distances per
preset": when a person makes several songs, do the songs differ because the plans differ, or only because the seeds
differ? On main, the one report about seed variation is `studio analyze seeds --spec PLAN --n N` (MG-667): it realises
one plan with seeds 1..N and reports the spread of every registered metric. Nothing on main reports how far apart the
songs themselves are, within one plan or between plans. A plan (an MGL file such as a genre plan) is the preset here.

This feature adds to that report, on request, a song-distance comparison: the distance between songs of the same plan
made with different seeds (between-seed) and between songs of different plans (between-plan), using MG-085's family of
transposition-tolerant melodic fingerprints. The rest of the source unit (auditioning chord changes with the motif held;
register, masking and kick diagnoses) is not part of AC-1 and is left out.

## What is already on main

- `studio analyze seeds` (MG-667, `src/cli/studio/studio_analyze_seeds.cpp`; test `cli.r6_studio_analyze_seeds`) realises
  one plan with seeds 1..N and reports per-metric seed variance. It reports no song-to-song distance and takes one plan.
- The transposition- and tempo-invariant fingerprint and its distance (MG-270 near-duplicates, beside the MG-085
  screen) exist in the core and are used for batch near-duplicate detection, not for seed or plan comparison.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: How does a person ask for the comparison? → A: `studio analyze seeds --spec PLAN --n N --compare PLAN2[,PLAN3...]`, up to 7 other MGL plans; without `--compare` nothing changes. No new command and no MCP change (the command has no MCP tool today).
- Q: Which melodic lines are fingerprinted? → A: The near-duplicate default: per pitched track the highest note per onset, units of 4 steps; drums are left out.
- Q: Which songs form a between-plan pair? → A: Every song of one plan with every song of the other (all seed combinations), so 2 plans and 3 seeds give 9 pairs; a between-seed pair is two different seeds of the same plan.
- Q: Does the report judge the result? → A: No. It gives numbers and one fixed sentence: it compares melodic material only and says nothing about quality or originality against other music.
- Q: Are the single pair distances in the report? → A: Yes, every pair (plan, seed, plan, seed, distance or unknown), so each mean can be checked; to keep that list short, plans times seeds is at most 64 when comparing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See whether plans or seeds make the songs differ (Priority: P1)

A person names one plan and one or more other plans and a seed count. The report keeps today's seed variance of the
first plan and adds a distance comparison: for each plan, the distances between its own songs (between-seed); for each
pair of plans, the distances between their songs (between-plan); each group with its count of pairs, mean, smallest and
largest distance; and the difference between the between-plan mean and the between-seed mean.

**Why this priority**: AC-1, the whole feature.

**Independent Test**: with planted songs whose distances are known (seed variants of one plan differ in one note; the
two plans' songs share no melodic material), the between-seed mean is small, the between-plan mean is 1, and the
difference is positive; the counts of pairs are exact.

**Acceptance Scenarios**:

1. **Given** two plans and 3 seeds, **When** the comparison is requested, **Then** there are 3 between-seed pairs per plan and 9 between-plan pairs, each group with count, mean, smallest and largest.
2. **Given** the planted songs, **Then** the between-seed mean is below the between-plan mean and the difference is reported with its sign.
3. **Given** no comparison request, **Then** the report is byte-identical to today's.
4. **Given** a pair whose fingerprint cannot be made (too few notes), **Then** that pair is counted as unknown and left out of the mean, never counted as 0.

### Edge Cases

- One seed: there are no between-seed pairs; the between-seed group says count 0 and mean unknown, and the difference is unknown.
- The same plan named twice (or a compared plan equal to the first plan): refused, so a plan is never compared with itself as between-plan.
- More than 7 other plans, or a compared file that is not a plan: refused before any song is made, with a usage error.
- Too many songs in all (plans times seeds over the stated limit): refused before any song is made.
- A plan that cannot be read: refused with the existing input error, nothing reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On request, the seed variation report MUST add a distance comparison over every plan named (the first plan and up to 7 others), each realised with the same seeds 1..N.
- **FR-002**: The comparison MUST list every pair with its distance or unknown, and give a between-seed group per plan and pooled (pairs of songs of the same plan) and a between-plan group per pair of plans and pooled (one song of each plan), each with count of pairs, count of unknown pairs, mean, smallest and largest distance.
- **FR-003**: The distance MUST be the transposition-tolerant melodic fingerprint distance already used for near-duplicates (1 minus the shared share of fingerprint units), between 0 (same material) and 1 (none shared); the report names it and its version.
- **FR-004**: The comparison MUST report the difference, the pooled between-plan mean minus the pooled between-seed mean (positive when plans differ more than seeds), unknown when either is unknown, and a fixed sentence that it compares melodic material only and judges neither quality nor originality against other music.
- **FR-005**: Without the request the report, its schema and its exit codes MUST be byte-identical to today's; the seed variance of the first plan is unchanged with the request.
- **FR-006**: The comparison MUST be offline and deterministic, read only the plan files and write nothing; no provider is called.

### Key Entities

- **Distance group**: kind (between_seed or between_plan), plans, pairs, unknown pairs, mean, smallest, largest.
- **Comparison**: distance name and version, seeds, plans (file name and sha256 each), groups, difference.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted songs, the pair counts are exact (3 per plan between-seed, 9 between-plan for 2 plans and 3 seeds), every mean equals the mean of its pairs to 1e-12, and the difference is positive (backlog.r8_036.ac01).
- **SC-002**: Five planted faults are each rejected (backlog.r8_036.ac01_planted): the report without the comparison (the passed state the ledger names), a same-plan pair counted as between-plan, an unknown pair counted as 0, a pooled mean that is not the mean of its pairs, and the difference with its sign flipped.
- **SC-003**: Without the request, the existing seed report test `cli.r6_studio_analyze_seeds` passes unchanged against its golden.
- **SC-004**: On two real genre plans with 3 seeds, the command reports 3, 3 and 9 pairs, means equal to the mean of the listed pairs to 1e-9, the rest of the result equal to the run without the request, and every refusal of the edge cases with its exit code (backlog.r8_036.ac01_cli).

## Assumptions

- The plan stands for the "preset" of the source unit; a person compares presets by naming their plans.
- The fingerprint distance is not a registered metric and is not a CHART input; no metric meaning changes and no registry row is added.
- The limit on songs in all is 64 (plans times seeds) when comparing; larger runs are refused rather than slowed.
- Stored projects and songs are not read or changed.

## Notes

- One feature, under about 3 h; no split. A GUI view of the comparison would be a studio window slot split if wanted later.
