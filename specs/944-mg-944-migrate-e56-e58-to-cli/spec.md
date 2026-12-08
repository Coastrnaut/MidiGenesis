# Feature Specification: Migrate E56 recorded-arm re-analysis and E58 recorded-plan drift to the CLI with their equivalence proofs

**Feature Branch**: `feat/mg-942-944-migration-wave5` (group M5, MG-942..MG-944)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-944 (Round 7 group M5): Migrate E56 recorded-arm re-analysis and E58 recorded-plan drift to the CLI with their equivalence proofs. scripts/experiments/e56/analysis.py (232 lines) and scripts/experiments/e58/analysis.py (177 lines) become short step scripts over the shared mg_evidence entry command (M1 D1-D9, MG-942 R1 --root/--stage, R8). Recorded data through studio corpus census/read (MG-913) instead of corpus.py; key verdicts with the MG-923 attribute rule; E56: realise and score each accepted plan, prompt-level ITT/per-protocol pass rates, within-provider pairings with Hodges-Lehmann and percentile bootstrap (no test, no p), A4 re-derived with lab critique-loop --mode a1, X8 counts decide the outcome; E58: realised SMF hash vs recorded midi_sha256 with cause classes, grammar keyword use, repair funnel, five engine seeds' variance split; descriptive only. Equivalence on I (intermediates only) and planted synthetic corpora; reports equivalence/e56.md and e58.md; conditions 1-10, O10, 5.5, B1, B2; verdict CTests print OK only on ok or use FAIL_REGULAR_EXPRESSION with a planted failing verdict; zero provider calls; never out/r6-holdout."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-944 (group M5); acceptance source:
docs/lab/paper/v2/equivalence-checklist.md section 1 conditions 1-10, section 5 row O10 and section 5.5, and the E56
(I, descriptive only) and E58 (I, funnel counts) rows; research plan-v3 review B1 and B2. Shared design: M1's D1-D9 and
MG-942's R1, R8 and R12, followed as written; MG-943's `inputs_read` envelope where a studio-written file is read.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read E56 and E58 as short lists of steps (Priority: P1)

A researcher opens scripts/experiments/e56/analysis.py or e58/analysis.py and reads: read the recorded corpus with the
studio, get the list of cells to realise, realise and score each with the studio (E56 also refines A4 cells; E58 also
scores five engine seeds per plan), then hand the recorded results to the entry's analysis command. No loader, key rule,
pass-rate, variance or regex code stays in Python.

**Why this priority**: the owner's amendment ("the python experiments are too complex to follow").

**Independent Test**: line count (50-120), source scan, dev dry run on a planted corpus root producing the old run
files.

**Acceptance Scenarios**:

1. **Given** each migrated script, **When** read, **Then** it is 50-120 lines and every step is one studio call, one
   recording, one input-file write the next call needs, or one call of the entry's analysis command.
2. **Given** a dry run on a planted corpus root, **When** the runner runs each entry, **Then** the run folder holds the
   old files (E56: cells.json, arms.json, x8.json, result.json; E58: drift-causes.json, constructs.json, funnel.json,
   variance.json, result.json) plus the recorded listing, steps.json and the plan-stage file (a code-identity addition).

---

### User Story 2 - Prove old and new compute the same thing (Priority: P1)

Research checks at merge that each migrated entry computes what the frozen Python computed, from
docs/lab/engineering/rounds/round7/equivalence/e56.md and e58.md.

**Why this priority**: an unproven move is a logged deviation; M-4 gives "holds".

**Independent Test**: `mg_evidence equiv run` per entry against the pre-migration revision.

**Acceptance Scenarios**:

1. **Given** the planted synthetic corpora of the old tests (E56: 30 prompts in the MG-286 cell schema with X8-shaped
   Claude arms, A4 cells sharing direct plans, a local cell with a plan hash mismatch; E58: three prompts with a failed
   cell and a mismatched plan; plans are dev plans), **When** old and new run in a dry run, **Then** every run file and
   the recorded calls compare identical (code-identity fields excepted and listed).
2. **Given** the real recorded MG-286 corpus (class I), **When** old and new run in a dry run, **Then** only
   intermediates are compared (recorded studio calls, realised SMF hashes, per-cell statuses and verdict rows); no pass
   rate, pairing, interval, X8 agreement, variance share or outcome computed on them is compared, written or reported.
3. **Given** one planted technical failure, one not_estimable case and one not_run case per entry, **When** old and new
   run, **Then** the records are the same with the same unit class (condition 5).

---

### User Story 3 - Constants, pinned behaviours and refusals (Priority: P2)

**Why this priority**: B1, B2 and conditions 9-10.

**Independent Test**: describe, overrides, planted missing-key and failing-verdict cases.

**Acceptance Scenarios**:

1. **Given** describe, **When** called, **Then** E56 lists FIELDS, PAIRINGS, X8_SEED 2026, X8_ACCEPTED
   {claude-direct-mgl: [28, 2], claude-tools: [30, 0]} and the three deviations; E58 lists GRAMMAR, N_SEEDS 5, CAUSES
   {a: [CADENCE], b: [ENERGY, DENSITY]}, NOT_TESTABLE and the three deviations, with the old values.
2. **Given** E56 (pinned: descriptive only), **When** the analysis runs, **Then** the result carries no test and no p;
   Claude and local tables are never pooled.
3. **Given** E58 (pinned: funnel counts), **When** the analysis runs, **Then** the per-arm funnel counts every cell,
   failed ones included (cells, requests, repairs, status counts, accepted, repairs_per_cell).
4. **Given** a planted studio output missing a required key, **Then** exit 5 naming key and file; optional keys keep old
   defaults.
5. **Given** each verdict CTest and its planted failing verdict, **Then** the test fails on it.

---

### Edge Cases

- Recorded sources absent from the checkout: not_estimable "recorded sources absent from this checkout (N); no cell is
  synthesised", coverage listing each missing path (both entries).
- A cell whose plan sha256 differs (`mgl_sha256_mismatch`): excluded with "plan file sha256 differs from its cell".
- E56 snapshot or adherence timeout, exit 1, or nonzero exit without an envelope: excluded "crash or timeout"; other
  nonzero exits or an unwritten file: refused (pp 0.0); any crash makes the outcome not_estimable "incomplete census".
- E56 no accepted plan: not_estimable "no accepted plan observed"; any X8 count differing: contrary naming each.
- E56 A4 cell without a shared accepted claude-direct-mgl plan, or critique-loop failing: not_refinable with the reason.
- E58 a plan not realised: not_estimable "incomplete census: N plan(s) not realised"; mismatches with no cause (a) or (b):
  contrary naming up to ten plans; causes (c) and (d) not testable, first difference not_estimable.
- E58 fewer than two plans with values for a metric: that variance split not_estimable.
- Any statistic raising: the runner record not_run "analysis_error: <type>" (R8).
- Recorded files unlisted, from another run, missing or with a different hash: refused with the MG-909 records.

## Clarifications

### Session 2026-12-07

- Q: The plan names `studio lab attributes` for verdicts; does E56 add that call? → A: No new studio call per cell. As
  M1 did for E02, the key verdict uses the MG-923 attribute rule in process (the same rule `lab attributes` and
  corpus.key_met apply, MG-923 FR-003), so the recorded call plan stays snapshot + adherence per cell; tempo and metre
  stay the adherence plan_vs_brief verdicts.
- Q: corpus.py is replaced by which calls? → A: `studio corpus census --root R` (missing local sources) and `studio
  corpus read --root R --kind cell` (MG-913), declared as calls that replace Python computation (D3), recorded first.
- Q: How are E56's tmp briefs and the realised SMF hash kept identical, given the old script hashes files in a temp
  folder it deletes? → A: The step list keeps the temp folder and the old file naming (`NNNNN.mid` by count, brief files
  written right before each realisation), writing each brief from the text the plan stage returns, so argv and
  numbering are unchanged; the realised SMF sha256 and "file written" come from the snapshot result (`sha256`,
  `written`, src/cli/studio_core.cpp:327-331), which equal the hash and existence of the written bytes.
- Q: Which constants may a test override? → A: None for E56; for E58 none either (the engine seeds come from the runner's
  seeds, bounded in the old test through the runner, and N_SEEDS stays 5). The override mode still exists and is refused
  in registered mode.
- Q: What inputs are compared? → A: P (the old tests' planted synthetic corpora over dev plans) for every field; I (the
  real MG-286 recorded corpus) for intermediates only, as the rows allow; never the holdout, its backup or the sealed
  briefs.
- Q: How are Python's `round(x, 6)` and `round(x, 9)` reproduced? → A: With the stats port's Python-compatible rounding
  (pyRound6, and the same correctly rounded decimal rule for 9 places), never printf-style rounding; the equivalence
  test includes values on a rounding boundary.
- Q: What tolerance applies where only floating-point order differs? → A: The reproduction-rules.md Track B tolerance
  per field via `mg_evidence equiv`; outcomes, counts, statuses, X8 agreement and every record exactly equal.
- Q: Where do E58's engine seeds come from? → A: steps.json `context.seeds` (the runner's seeds, D2), first N_SEEDS 5;
  the step list loops over the same list and the analysis reads it from steps.json, so both agree.
- Q: How are the per-cell runner exclusions reproduced? → A: The analysis applies the old rules to each recorded call's
  exit and envelope (timeout, exit 1, nonzero without an envelope: excluded with "timeout" or "crash exit N"; other
  nonzero: refused) and returns the exclusions in the envelope in call order, plus the plan-hash-mismatch exclusions
  first, as the old scripts did.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e56/analysis.py and e58/analysis.py MUST each become a plain step list of 50-120 lines
  keeping analyze(ctx), with no loader, key rule, pass rate, pairing, variance, regex or hashing code.
- **FR-002**: E56's analysis MUST move into `mg_evidence entry analyze --entry E56` (stages `plan` and `full`),
  reproducing the cell rows (status, verdicts, declared, itt, pp, realised_key), A4 rows and not_refinable, arms
  (cells, accepted, accepted_rate, itt, per_protocol, attributes), pairings (mean difference rounded to 6 places,
  Hodges-Lehmann estimate, interval, method, resamples, seed, zeros), census, X8 rows and agreement, cells.json,
  arms.json, x8.json and the outcome rules and texts.
- **FR-003**: E58's analysis MUST move into `mg_evidence entry analyze --entry E58` (stages `plan` and `full`),
  reproducing drift rows with causes from plan keywords (`\b[A-Z_]+\b` outside quoted strings), keyword use per arm and
  never_used, the funnel over every cell, the variance split per provider and metric (population variances, shares
  rounded to 6 places, total to 9), drift-causes.json, constructs.json, funnel.json, variance.json and the outcome.
- **FR-004**: Recorded data MUST come from the recorded `studio corpus census` and `corpus read --kind cell` results;
  plan files, the attribute sidecar and the grammar are read via `--root`; studio calls MUST be recorded with the old
  argv, order and count per unit plus the two declared corpus calls (stage calls are analysis calls, not studio calls).
- **FR-005**: Zero provider calls: every studio call is offline (snapshot, adherence, metrics, lab critique-loop).
- **FR-006**: E56's Hodges-Lehmann and percentile bootstrap MUST come from the C++ stats port in process (D4), validated
  on the MG-721 fixtures first (condition 7); E58 uses no R6-127 method; no other statistic is written in the entries.
- **FR-007**: The analysis MUST read only listed recorded files of the same run whose sha256 matches, refusing the others
  with the MG-909 records in the MG-909 order (section 5.5).
- **FR-008**: Every key read from studio output MUST be classed required or optional from its emitter with a src
  file:line citation; missing required key: exit 5 naming key and file, a technical-failure record, fix-and-rerun in a
  run of record; optional keys keep the old default exactly (condition 10).
- **FR-009**: Every key read MUST appear in a real capture on a D or I input (intermediates only), with a key-presence
  test (condition 9).
- **FR-010**: Where the old analysis raised, the record MUST be the old runner's (not_run, "analysis_error: <type>"),
  same unit class (condition 5), shown by one planted raising case per entry (a P input that makes a statistic raise, or
  the MG-942 R8 test-mode throw hook) giving the same record old and new.
- **FR-011**: Each entry MUST report its constants through `describe`; overrides only in test mode and refused in
  registered mode, rejected by the result check (B1).
- **FR-012**: tests/r6/e56/test_e56.py and tests/r6/e58/test_e58.py MUST point at the `--old-rev` export with a
  load-path-only diff (B2).
- **FR-013**: Equivalence MUST be mechanical, on P for all fields and I for intermediates only; never registered entries
  on registered inputs, never out/r6-holdout, its backup or the sealed briefs; any find or grep under out/ or the
  repository root prunes out/r6-holdout first; no statistic or outcome on I inputs is written into any report. The run
  folders of I comparisons live only under the gitignored out/ scratch area, are never committed, and only their
  intermediate files are read by the comparator (result.json, arms.json, x8.json and variance.json of an I run are
  never opened by the comparison or the report writer). D captures serve condition 9 only and are not an equivalence
  input class here.
- **FR-014**: The feature MUST deliver equivalence/e56.md and e58.md (inputs and classes, per-field verdicts, constants
  census, silent-default census, failure-path records, path-map proposals); an unproven field is a deviation and the
  group is returned before merge (condition 8).
- **FR-015**: CTest MUST register new-code tests for each pinned behaviour of both rows; every CTest running an
  mg_evidence verdict prints OK only on an ok outcome or uses FAIL_REGULAR_EXPRESSION, with a planted failing-verdict
  case; tests finish within the old timeouts (E56 900 s, E58 600 s).
- **FR-016**: Frozen text MUST stay byte-unchanged with `freeze --check` OK; mg_core Qt-free; no attribution lines and
  no user home paths in committed files (the temp folder appears only as file names, as before).

### Key Entities

- **Cell record**: id, arm, provider, label, prompt, seed, plan_file, plan_sha256_ok, grade, status, reason, requests,
  repairs, midi_sha256, shares_plan_with (from `corpus read`).
- **E56 cell row / A4 row / arm / pairing / X8 row**: as FR-002.
- **E58 drift row / construct table / funnel / variance split**: as FR-003.
- **Plan-stage file**: the cells to realise in order with plan paths, seeds and (E56) brief text per prompt.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both scripts are 50-120 lines with zero loader, statistics, regex or hashing code.
- **SC-002**: 100% of compared fields on P identical (or within the Track B tolerance where only floating-point order
  differs) and 100% of compared intermediates on I identical; 0 different.
- **SC-003**: 3 of 3 failure-path cases per entry give the same records, same unit class.
- **SC-004**: 100% of constants in describe with old values; 2 of 2 planted override cases refuse.
- **SC-005**: Each pinned behaviour has its own passing test; each verdict test fails on its planted failing verdict.
- **SC-006**: 100% of keys read appear in a real capture and are classed with a citation; each planted missing required
  key exits 5 naming key and file.

## Assumptions

- M1's framework, MG-942's R1/R8 and MG-943's `inputs_read` reach the branch first; MG-913 (corpus commands) and MG-923
  (attribute rule) are on main, else implementation waits with a divergence note.
- G7a/G7b stats validated on MG-721 fixtures; G1, G6, G4 on main.
- The real MG-286 recorded corpus is present in the checkout for the I comparison; when absent, only P is run and the
  report says so.
- Specification work is doc-only; the implementing build slot runs builds and ctest.
