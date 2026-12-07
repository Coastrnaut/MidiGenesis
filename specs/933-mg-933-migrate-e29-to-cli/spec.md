# Feature Specification: Migrate E29 loop vs best-of-N to the CLI with its equivalence proof

**Feature Branch**: `feat/mg-930-934-migration-wave1` (group M1, MG-930..MG-934)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-933: Migrate E29 loop vs best-of-N to the CLI with its equivalence proof. Inputs D
and S; methods wilcoxon exact, Hodges-Lehmann, percentile bootstrap, exact McNemar, Holm; pinned: seed-sensitivity
census before the arms, ties reported, anytime AUC trace. Traces from `studio auto log --trace` (MG-922); E29 loops
over arms and cells, so the loop stays in Python."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-933; acceptance source:
docs/lab/paper/v2/equivalence-checklist.md section 1 conditions 1-9, row O10, section 5.5, the E29 row and the T3 row
of tests/r6/e29/test_e29.py; research plan-v3 review B1 and B2; docs/lab/paper/v2/limitations-prerun.md L9 (ties and
effective n). Shared M1 design: specs/930-mg-930-migrate-e02-to-cli/research.md D1-D9 and
specs/931-mg-931-migrate-e06-to-cli/research.md E1-E2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read and run E29 as a short list of steps (Priority: P1)

A reviewer reads scripts/experiments/e29/analysis.py and sees: check the binaries; for each brief and seed import a
fresh workspace per arm and run the arms L, R, G, S through `studio auto run`, read each run back with `studio auto
log` (and its trace with `auto log --trace`) and `studio auto curve`, export the draft head to keep the song; build
the O arm from twelve single runs; run the 24-evaluation L trace; run the rerun census and the recorded-plan stratum;
then ask the E29 analysis command for the result. Trace summaries, best-so-far selection, anytime AUC, stop rules,
guards, failed-constraint cases and statistics are no longer in the script.

**Why this priority**: the owner asked for readable experiment Python; most of E29's 501 lines are analysis.

**Independent Test**: line count 50-120; source scan finds no trace, AUC, stop-rule, guard or statistics code; a dry
run writes the same files as the old script.

**Acceptance Scenarios**:

1. **Given** the migrated script, **Then** it is 50-120 lines of studio calls, recordings and analysis-command calls.
2. **Given** a dry run on a planted root of development plans, **When** E29 runs, **Then** the run folder holds the
   same traces.jsonl, anytime-curves.json, stop-rules.json, objective-seam-ids.json, repair-vs-resample.json, raw
   table, stored songs and result.json as the old script, plus the recorded listing.

---

### User Story 2 - Prove old and new compute the same thing (Priority: P1)

Research checks the per-run evaluations, the anytime AUC traces, the census k, the primary (one-sided exact Wilcoxon or
sign test under the fallback, Hodges-Lehmann with percentile bootstrap, MDE), the L-R, L-G, L-S secondaries, the exact
McNemar of repair vs resample, the stop-rule table with its non-inferiority bound, guards, faults, plan-level
by-construction counts and the recorded-plan stratum, old vs new, on development and synthetic inputs only.

**Why this priority**: unproven means deviation; a different field returns the group.

**Independent Test**: `mg_evidence equiv run --entry E29 --old-rev <oracle> --inputs dev|synthetic|planted
--dev-bin`; every field identical.

**Acceptance Scenarios**:

1. **Given** development plans on a planted root at the brief paths the entry reads, **When** old and new run with
   the same development brief list and seeds, **Then** every run file and result field is identical.
2. **Given** synthetic briefs from non-registered seeds, **Then** the same holds and no estimate is written to any
   report or message beyond the comparator's per-field verdict.
3. **Given** one planted technical failure (crash exit or timeout of a run), one not_estimable case (census k below
   5, or fewer briefs observed than the list) and one not_run case, **Then** old and new give the same records.

---

### User Story 3 - Keep the pinned behaviours and constants safe (Priority: P1)

The E29 pinned behaviours each have their own test against the new code, and every registered constant is reported by
describe.

**Why this priority**: research checks the pins at certificate B; L9 asks for the tie count and effective n.

**Independent Test**: one test per pin with a planted violation where the pin is a refusal; describe vs old constants.

**Acceptance Scenarios**:

1. **Given** fewer than 5 seed-sensitive briefs (census k < 5), **Then** the primary is not_estimable "not testable on
   this fixture set" with k reported, whatever the arm values are (census decides before the arm contrast).
2. **Given** brief differences with zeros and tied magnitudes, **Then** zeros are dropped and tied magnitudes get
   mid-ranks exactly as the old Wilcoxon did (p, estimate and interval equal the old values), and the tie count and the
   effective n can be read from the written run files (the raw table lists every brief difference) without changing
   result.json, which the migration must keep byte-identical (see Clarifications).
3. **Given** a run that stops early, **Then** its anytime AUC trace keeps the last best-so-far value up to the budget,
   the trace equals `auto log --trace` for that run, and the AUC is the mean of the 12 values.

---

### Edge Cases

- No release binaries: not_estimable with coverage `no_binaries`; nothing runs.
- The build has no `studio auto run`: not_estimable with coverage `no_command`, as today.
- A crash or timeout on a run, a log read failure or an export failure: the unit is excluded with the old reason
  ("timeout", "crash exit N", "auto log exit N", "export exit N") and the arm status is as today.
- A single run of O fails: O is that status for the cell (the trace stops at the failure as today).
- Ties between L and O in every brief: Wilcoxon reports no usable pairs as MG-899 does; the outcome follows the old
  rule (null) and the ties are reported.
- Recorded sources absent from the checkout: the recorded-plan stratum is not_estimable with the old reason; no cell is
  synthesised.
- Recorded files unlisted, from another run, missing, or with another sha256: refused with the MG-909 reason and a
  technical-failure record.

## Clarifications

### Session 2026-12-07

- Q: The plan says traces come from `studio auto log --trace`, but row O10 needs today's `auto log` call and file
  byte-identical, and the guards, seams and faults are read from the full log records that the trace omits. How are
  both met? -> A: The old `auto log` call stays with its argv; a second call `auto log --run N --trace
  --trace-budget B` follows it and is declared in the expected call plan; the analysis reads evaluations, seams and
  faults from the old log and the trace, AUC, first_full, stop rule D and plan_ok_at_first from the trace, and a test
  shows the trace equals the old Python trace for every run (reversible lead decision).
- Q: The census k is over the O realisations of every seed of a brief, which run in separate workspaces, while
  `auto log --census-runs` covers runs of one workspace. Where is k computed? -> A: In the E29 analysis command from
  the recorded trace note shares of every O run of the brief, with the same distinct-share rule as the MG-922 census
  (reversible lead decision).
- Q: How can old and new be compared on the full computation when E29 reads the 24 R6-004 briefs, which are
  registered inputs? -> A: On a planted root, development plans (tests/fixtures/mgl/genres and similar) and synthetic
  sidecars are placed at the brief paths the entry reads; the brief list (SONG_IDS) is overridden to those ids on both
  sides (old: module constant set by the oracle harness, as the old test does; new: test-overrides) and the runner
  seeds are development seeds; only the new result's `overrides` block may differ and it is listed in the report.
- Q: Which revision is the oracle? -> A: The last group-branch commit before the E29 script is rewritten (the
  merge-base with main at implementation time), named in the report; the old test loads its export.
- Q: The E29 row pins "ties reported", but the frozen analysis writes no tie count into result.json, and the
  migration must keep result.json byte-identical. What does the pin test? -> A: The new code keeps the old tie
  handling (zeros dropped, mid-ranks) with equal p, and the raw table keeps every brief difference so the tie count and
  effective n are countable for the paper (limitations L9); no field is added. The gap between the row's wording and
  the frozen output is reported to research in e29.md as a proposal, not changed here (reversible lead decision).
- Q: What is E29's not_run case? -> A: The runner's own not_run record (a dry run whose preflight stops the entry
  before analysis), the same old and new.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e29/analysis.py MUST become a plain step list of 50-120 lines keeping `analyze(ctx)`,
  with no evaluation-summary, best-so-far, AUC, stop-rule, rerun-comparison, guard, failed-constraint, raw-table or
  statistics code; a source check fails on a planted one.
- **FR-002**: Every studio call of today MUST keep its argv, order and count per unit (`workspace import`, `auto run`
  with arm, budget, seed and stop, `auto log`, `export --format mid`, `auto curve`; the O singles at seeds s..s+11; the
  L24 trace; the rerun census cells; the recorded-plan stratum runs); the added `auto log --trace` calls are declared;
  the call-log check reports an extra, missing, reordered or changed call.
- **FR-003**: The E29 analysis command MUST compute what the old `finish` and its helpers computed: per-run
  evaluation summaries, best-so-far traces, anytime AUC over evaluations 1-12, first full, traces.jsonl,
  anytime-curves.json, the stop-rule table over the 13 rules with D minus fixed-8 at the 90% percentile bootstrap and
  margin -0.05, the rerun census (cells, reproduced, rows), objective seam ids and guards per arm, faults, plan-level
  by-construction counts, the 48 failed-constraint cases with labels, restored rounds and exact one-sided McNemar, the
  census k, the C13 raw table, the primary (one-sided exact Wilcoxon or sign test under the fallback, Hodges-Lehmann
  with percentile bootstrap, MDE with bound 5.0 and the old note), the secondaries L-R, L-G, L-S and the McNemar with
  raw p only, the recorded-plan stratum groups, and the outcome rule (support, contrary, null; not_estimable for
  incomplete briefs or k < 5) with every old field and reason text.
- **FR-004**: Every analysis read MUST be of a listed recorded file of the same run with a matching sha256, refusing
  otherwise with the MG-909 reasons and a technical-failure record.
- **FR-005**: The E29 analysis command MUST report every registered constant through `describe` (SONGS, SIDECARS,
  SONG_IDS, BUDGET, TRACE_BUDGET, N_O, STOP_D, STOP_TRACE, ARMS, ARM_FLAG, PLAN_FIELDS, GUARD_IDS, CASES, CENSUS_MIN,
  RERUN_EVERY, NI_MARGIN, RULES and the DEVIATIONS notes); overrides only in the test mode that writes `overrides`
  into result.json and the run manifest, refused in registered mode and rejected by the registered result check, one
  planted case each.
- **FR-006**: Each pinned behaviour (User Story 3, scenarios 1-3) MUST have its own test against the new code with a
  planted violation where the pin is a refusal.
- **FR-007**: tests/r6/e29/test_e29.py MUST point at the oracle export of `mg_evidence equiv export --old-rev` with a
  load-path-only diff and keep its assertions unchanged.
- **FR-008**: Equivalence MUST be mechanical (`mg_evidence equiv run|compare`) on development plans (at most 3 briefs
  x 2 development seeds per dry run) and synthetic briefs from non-registered seeds (the E29 row's classes D and S),
  plus planted cases used only for the failure paths and refusals that section 1 requires; never
  registered mode, the R6-004 briefs as run inputs, the holdout, its backup or the sealed briefs; estimates on these
  inputs are not written to a report or message beyond the comparator's per-field verdict; numbers differ only within
  reproduction-rules.md Track B tolerances where floating-point order differs.
- **FR-009**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e29.md: inputs and classes,
  per-field verdicts, failure records, constants census, the `overrides` field note, code-identity fields and proposed
  path-map rows.
- **FR-010**: Every field the E29 analysis reads from studio output (log records, evaluation checks and seams, fault
  codes, run outcome and branch, curve points, trace fields) MUST appear in a fixture captured from the real studio on
  a development input (condition 9), checked by a key-presence test.
- **FR-011**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged; `freeze --check` passes.
- **FR-012**: CTest MUST register `research.r7_equiv_e29` and keep `research.r6_e29` passing.

### Key Entities

- **Run record**: one brief, seed, arm and tag: status, outcome, evaluations, faults, curve points, trace.
- **Evaluation summary**: revision, note share, note-level failed ids, failed ids, plan_ok, objective, guard flag, seam
  ids, seams.
- **Cell**: one brief and seed with its arms L, R, G, S, O, L24.
- **Failed-constraint case**: brief, seed, check, label, restored rounds for L and R.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The E29 script is 50-120 lines with zero trace-analysis or statistics functions.
- **SC-002**: 100% of compared fields on D, S and P inputs identical (the `overrides` block excepted and listed); 0
  different.
- **SC-003**: 3 of 3 failure-path cases and 5 of 5 refusals plus the extra and reordered call cases give their records.
- **SC-004**: 3 of 3 pinned behaviours have passing tests; 100% of constants in describe with the old value; 2 of 2
  override cases refused.
- **SC-005**: `ctest -R "^(research\.r7_equiv_e29|research\.r6_e29)$"` passes; `freeze --check` passes.

## Assumptions

- MG-909, MG-907, MG-922 (`auto log --trace` and its Qt-free trace core), MG-899, MG-900, MG-902 and the shared entry
  command (MG-930) are on main or in this group before implementation.
- The recorded-plan stratum's record selection stays in corpus.py (a shared module migrated by its own group); the
  step list passes the selected records to the runs, and the stratum's aggregation moves to the analysis command.
- Development and synthetic inputs are placed on a planted root at tests/fixtures/r6/main/songs and sidecars paths with
  development ids; the repository's R6-004 folder is never a run input.
- The old script stays in git history as the oracle; shared Python modules are untouched.
- E29 keeps no entry-specific `realise`; songs are kept through the runner as today.
