# Feature Specification: Migrate E15 and E26 to the CLI with equivalence proofs (MG-948)

**Feature Branch**: `feat/mg-947-948-migration-wave7` (Round 7 group M7; spec folder `948-mg-948-migrate-e15-e26-to-cli`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-948: migrate E15 canary egress and E26 end-to-end rerun reproducibility to the CLI with
their equivalence proofs (round7-plan.md M7 MG-948; equivalence-checklist.md rows E15, E26, section 1 conditions 1-10;
shared M1 design D1-D9 in specs/930-mg-930-migrate-e02-to-cli/research.md; MG-947 layout)."

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision (no question asked).

- Q: Which revision is the oracle for the old side? → A: main before the M7 rewrites (99dda71f1, the branch base),
  the same oracle export as MG-947 (CTest fixture `r7_oracle_wave7`).
- Q: How does the E15 analysis see the endpoint poll, which is a runner observation and not studio stdout? → A: the
  step list copies the runner's poll record of each unit (`ctx.last_poll`) into the steps file next to the call number;
  the analysis treats it as the runner's observation (not a studio key, so outside condition 10).
- Q: How does the E15 analysis count canaries in a unit's output folder? → A: it reads the unit output folder inside
  the run folder (canary/out/<unit>) as the old script did; those files are run files the comparison covers.
- Q: Where does the E26 orchestration (arm runs, clean-room worktree and build, control copies) live? → A: in the step
  list through the existing evidence pipeline functions (`evidence.step`, `cleanroom_build`, `checkout_state`,
  `bundle`), not in the analysis command; the step list names each arm bundle and both control bundles with their
  sha256 and the analysis compares them with the C++ clean-room comparison (MG-910).
- Q: How are the E26 judge cases compared old vs new without the six-hour arms? → A: on planted run folders bundled by
  the pipeline: the old `judge` (with the old control check on two planted control copies) against the new analysis
  command on the same bundles; the arm orchestration code is carried over unchanged and the dry run is compared through
  the runner.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - E15 canary egress as a step list (Priority: P1)

The research lead runs E15 through the repository runner. Today scripts/experiments/e15/analysis.py (296 lines) reads
the studio catalog, splits it into arms (each catalogued command on canary copies of the R6-004 songs, the offline song
flow and the mock flow on canary briefs), writes the canary files, runs every unit with the runner's endpoint poller
on, and tallies endpoints, canary egress, the transcript content census, network counters, payload categories, the
poll record and an import-table diagnostic. After the migration the script is a step list: the E15 analysis command
answers the unit plan (unit ids, canaries, file texts, arguments) from the recorded catalog, the step list writes the
files and makes the polled calls with the same argv, and the analysis command computes every record and the outcome
exactly as before from the recorded replies, the poll records and the unit output folders.

**Why this priority**: E15 is the offline-default check of the paper (no endpoint, no canary egress).

**Independent Test**: on the old test's simulated studio (class S/P: two songs, two briefs, planted endpoints, a
bound-only socket, a leaked canary, echoes, missing categories, an unreadable poller, missing commands) old and new give
identical results, run files, exclusions, checks and call log; on a planted root with one development song and brief
old and new run the real binaries and compare mechanically, poll-timing fields excluded as volatile.

**Acceptance Scenarios**:

1. **Given** the simulated studio, **When** old and new run, **Then** result, canary files, exclusions, checks and call
   log are identical (support).
2. **Given** a planted endpoint, bound-only socket or canary in an undeclared category, **When** E15 runs, **Then** both
   give contrary naming the same units.
3. **Given** a catalog without the flow or provider command, missing payload categories or an unreadable poller,
   **When** E15 runs, **Then** both give the same not_estimable record.

### User Story 2 - E26 rerun reproducibility judge in the CLI (Priority: P1)

E26 runs three complete pipeline arms (A, A_repeat, B clean room), plants a positive control into two copies of arm A
and judges the pairs with the clean-room comparison. The arm runs, the clean-room worktree and build and the control
copies are orchestration and stay in the step list (through the existing evidence pipeline functions); the comparison
of the pairs and the control bundles, census.json and the outcome move to the E26 analysis command, which reads the
bundles the step list names with their sha256.

**Why this priority**: E26 is the reproducibility claim's census (the list of differing content files per entry).

**Independent Test**: on planted run folders bundled by the pipeline (class D/P: three identical arms, a changed
content file, a lineage record, a file only in A_repeat, differing not_run lists, an impure and a missed control, a
control file in an arm bundle, a failed arm, a changed main checkout, a damaged bundle) old judge and new analysis give
the same result and census.json; the dry run gives the same "arms not run" record.

**Acceptance Scenarios**:

1. **Given** three identical planted arms and a clean control, **When** old and new judge, **Then** the result and
   census.json are byte-identical (support, identity rate 1.0).
2. **Given** each planted difference, **When** E26 judges, **Then** both give the same contrary or not_estimable record
   with the same reason.
3. **Given** a dry run, **When** E26 runs, **Then** both give not_estimable "arms not run" and make no studio call.

### User Story 3 - Evidence the research lead checks at merge (Priority: P2)

Per entry: the equivalence report, the failure-path cases, the constants census, the required-versus-optional key
census, the pinned-behaviour tests, the proposed path-map rows and `freeze --check`.

**Why this priority**: a group with any different field or an input outside the allowed classes is returned.

**Independent Test**: read equivalence/e15.md and e26.md and run the named CTests.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** `research.r7_equiv_e15`, `research.r7_equiv_e26`, `research.r6_e15`,
   `research.r6_e15_entry_1..4` and `research.r6_e26` run, **Then** they pass and `freeze --check` prints OK.
2. **Given** a planted difference in the new result, **When** the failing-verdict guard runs, **Then** it fails.

### Edge Cases

- A recorded file unlisted, from another run, missing or changed, or no listing: MG-909 refusal with a
  technical-failure record (E15 excludes the unit; E26 has no studio call, so the refusals apply only to E15).
- E15: a unit whose call times out or crashes is excluded as before (`timeout`, `crash exit N`); a poll record with an
  error is `poller_unavailable`; a mock reply without `payload_categories` or `declared_categories` is
  `unobservable:<key>`.
- E26: a bundle named in the steps file whose sha256 changed is a technical-failure record (`kept_file.hash_mismatch`)
  and the arm counts as having no bundle; a damaged bundle never gives support.
- Where an old entry raised, the new path ends not_run too (the runner records the analysis error).
- Never registered mode on registered inputs; never the holdout, its backup or the sealed briefs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e15 and e26 analysis.py MUST each become a plain step list of 50-120 lines keeping
  `analyze(ctx)`, with no tally, comparison or judging code; a source check fails on a planted analysis function.
- **FR-002**: E15 MUST keep the catalog call and every unit call with the same argv, order, count and polling
  (`poll=True`), and write the same canary song copies, brief files and mock schedule; the polling method note goes to
  the run log as before.
- **FR-003**: The E15 analysis command MUST compute the arms, canaries and file texts from the recorded catalog, the
  root's fixture songs and briefs and the run's seed, and every record as the old script: unit rows (endpoints,
  samples, interval, bound sweeps, canary occurrences in the envelope and the unit output folder, counters, categories,
  egress), coverage, by-arm counts, poll secondaries, DNS note, import-table diagnostic, network counters, payload
  categories, transcript content census, exclusions and the outcome with the old reason texts.
- **FR-004**: The runner's endpoint poll record of each unit (error, endpoints, samples, achieved interval, bound
  sweeps) MUST reach the analysis unchanged through the steps file; the poller itself stays in the runner.
- **FR-005**: E26 MUST keep the three arms, the clean-room steps and the control copies with the same commands and
  timeouts; the E26 analysis command MUST compute the control verdict, the pair comparisons (content files, identity
  rate, mismatches with entry, stage, offset and lineage writers, environment fields), not_run lists, stage seconds,
  census.json and the outcome (not_estimable on a failed arm, a control file in an arm bundle, a changed main checkout,
  an invalid bundle or a missed or impure control; contrary on a content mismatch or differing content roots; support
  otherwise) with the old reason texts; the dry run gives the old "arms not run" record.
- **FR-006**: Every studio call MUST go through the runner's recording step (MG-909); each analysis command reads only
  listed recorded files with matching sha256, refusing with `recorded.no_manifest`, `recorded.unlisted`,
  `recorded.other_run`, `recorded.missing` or `recorded.hash_mismatch` and a technical-failure record; files the step
  list names (E26 bundles) are read only when their sha256 matches.
- **FR-007**: Each entry's registered constants MUST have one source reported by `describe` (E15: FIXTURES, FLOW_ID,
  COUNTER_KEYS, METHOD, LIMIT, DEVIATIONS, NETWORK_DLLS, DIAGNOSTIC; E26: CONTROL, ARMS, PAIRS, CENSUS_SCHEMA,
  ARM_TIMEOUT, DEVIATIONS); none is overridable; a planted override is refused.
- **FR-008**: tests/r6/e15/test_e15.py and tests/r6/e26/test_e26.py MUST load the pre-migration analysis from the
  oracle export with a diff that changes only the load path; new tests cover each pinned behaviour (E15: the C16
  poller start retries before the measured process, unchanged in the runner; E26: the differing content files per
  entry).
- **FR-009**: The comparison MUST be mechanical (`mg_evidence equiv compare` and the call-log check) on the rows'
  class D only, with planted cases built on D fixtures (class P): the old tests' simulated studio over development
  songs and briefs, planted run folders bundled by the pipeline, and real dry runs on planted roots with development
  fixtures; no registered input. Poll-timing fields of real runs (per-unit samples, sampled and unsampled counts,
  achieved interval and its maximum, bound sweeps and their total) are declared volatile and listed in e15.md.
- **FR-010**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e15.md and e26.md (inputs,
  classes, per-field verdicts, failure paths, constants census, key census, declared differences, path-map rows).
- **FR-011**: Every key read from studio output MUST be classed from the emitter (condition 10) with one planted
  missing-key case per entry where the entry reads studio output (E15), and appear in a real capture (condition 9).
- **FR-012**: Each equivalence CTest MUST print OK only when every check passes and have a failing-verdict guard.
- **FR-013**: Entry text, registration files and pre-run rows stay byte-unchanged and `freeze --check` passes; no
  provider, network or paid call; `mg_evidence` links the core only.

### Key Entities

- **Unit row** (E15): unit, status, exit, endpoints, samples, interval, bound sweeps, canary outputs, counters,
  categories, egress.
- **Arm record** (E26): name, steps with exit codes, failed step, bundle with sha256, main checkout unchanged.
- **Pair census** (E26): verdict, content roots, content files, identical, identity rate, mismatches, environment.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both scripts are 50-120 lines with zero tally, comparison or judging functions.
- **SC-002**: 100% of compared fields on the allowed inputs are identical (E15 real runs: every field except the
  declared poll-timing fields); 0 fields different.
- **SC-003**: Per entry the technical-failure, not_estimable and not_run cases match old and new; E15 gives 5 of 5
  recorded-input refusal records and 1 of 1 missing-key record.
- **SC-004**: 100% of registered constants appear in `describe` with the old value; a planted override is refused.
- **SC-005**: The named tests pass, each failing-verdict guard fails on its planted difference, `freeze --check` OK.

## Assumptions

- MG-907, MG-909, MG-910 (`mg_evidence bundle` and the clean-room comparison in C++) and the M1/M4/M7 entry helpers
  are on main; the runner's endpoint poller (mg_evidence_poll) is unchanged.
- E15 chore C22 (request-sending mock command, mg.mock_script spec) is not on main at the branch base; E15 migrates the
  analysis as it is on main and C22 applies on top later.
- E26 runs of record wait for MG-769; here only planted bundles and the dry run are used.
- docs/lab/round6/experiments-path-map.md is research-owned; rows are proposed in the equivalence reports.
