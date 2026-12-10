# Feature Specification: Helpers and recording step family D Python tests converted (MG-1083c4)

**Feature Branch**: `round8/mg-1083bcd-famd` (spec folder `specs/1083c4-mg-1083c4-helpers-recording-family-d-tests-converted`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083c4, piece c4 of MG-1083c (Round 8 F35-B, family D), split by file group under cycle-time rule 7
(lead pre-approved 2026-12-10, reversible; recorded in `tests/governance/r8/family_d_slices.tsv`). Scope: the
`tests/governance/r8/family_d.tsv` rows naming MG-1083c4: `tests/r6/r7/test_recording_step.py` (225 lines, CTest
research.r7_recording_step), `tests/r6/r7/test_helpers.py` (209 lines, research.r7_helpers), `tests/r6/r7/planted_e93.py`
(25 lines, the planted E93 analysis), `tests/r6/r7/residual_template.py` (39 lines, the MG-975 residual kit template
named by governance.r7_residual_python), `tests/r6/runner/plant.py` and `tests/r6/runner/oracle_runner.py` (kept while
imported). Method of MG-1083c1..c3: one-to-one assertion map, the old Python test and the new compiled test run side by
side on the same planted inputs and mutants, all agreeing, before any Python is removed. Acceptance R8F35-AC02.

The subject of both tests is `scripts/experiments/run_experiment.py`, the live runner of the frozen runs (census pending
MG-1084). It is never edited. Its in-process functions (the recorded-input reader, the run context's recorded-input
read, the call-log comparison and the shared statistics helpers) can only be called from Python, so the parts of the
tests that call them in-process stay Python until that module retires; everything reached through a subprocess or the
files a run writes moves to a compiled program.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What is a mutant, given that the subject is the live runner that must never be edited? → A: a local shared clone
  of this branch's commit in the scratch folder (it carries the baseline revision in its history) with one planted
  change in its own copy of scripts/experiments/run_experiment.py, committed in the clone (the comparison checks out the
  clone's committed revision); the old and the new test both run
  with that clone as their repository root and must give the same verdict. The slot's own runner file is never touched.
- Q: Where does the residual in-process part live? → A: in the same path, tests/r6/r7/test_recording_step.py, reduced
  to the five refusals and the two call-log cases; it takes the planted run folder and run id from the compiled program
  and prints its own counts line, which the compiled program checks and folds into the unchanged pass line.
- Q: Which output lines are kept? → A: the pass line `r7_recording_step: OK (<r> refusals, <c> call-log cases, baseline
  3b357b5b3 <verdict>)` stays byte for byte; failures print `FAIL <id>: <message>` and `r7_recording_step: FAILED (<k>
  of <n> checks)` (the test has no fail regex, so only the pass line is matched).
- Q: How are the baseline-comparison assertions proven when a runner mutant cannot change the pinned baseline? → A: the
  runner mutants reach the new side of the comparison (a changed call line or recorded listing); paired expected-value
  mutants (the same planted change of one hand-written expected value, such as the call order or the accepted verdict,
  in the old and the new source) prove the rest; ids reached by neither are named in the map.
- Q: Does the compiled program keep the old argument contract? → A: it keeps the old options (--midigenesis
  --studio-core --evidence) and adds --python, --git and --repo (the source tree, a scratch clone for mutants), which
  the registration passes; the test name, label, timeout and environment are unchanged.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who merges and gates the slice, QA and research reviewers, who must see that no
assertion of the recording-step and helpers tests was lost, and the census check, which must stay green.

### User Story 1 - Recording step checked by a compiled program (Priority: P1)

A reviewer runs research.r7_recording_step and gets the same verdicts as before: a planted root whose E93 analysis is
the planted census analysis is dry-run with the slot binaries (seed 7, fixed clock); the compiled program checks that
recorded files, studio calls and listing lines agree in number (at least 4), that each recorded file hashes to its
listing line and its attempt line's envelope hash, that the manifest's recorded block names the index, its hash and the
count and adds no new identity hash field, that argv holds no absolute path, that the calls ran in the order info, info,
stats paired, stats proportion, that the analysis read every recorded file back with outcome support, that no technical
failure was logged and that two statistics input files exist. The E35 development dry run of this commit against the
pinned pre-MG-909 baseline through the evidence tool's equivalence run gives an identical verdict (or the one known
chore C37 addition) and equal studio call lines. The five recorded-input refusals and the two call-log cases are still
checked on that same run folder.

**Why this priority**: this test is the guard that every studio call of a run is recorded (equivalence row O10).

**Independent Test**: the test passes on the real tree; with a runner copy that writes a changed listing, hash or call
order, both the old and the new test fail.

**Acceptance Scenarios**:

1. **Given** the planted dry run, **When** the program checks its folder, **Then** every listing, hash, manifest and
   order check passes and the pass line is unchanged.
2. **Given** a runner copy with one planted change in its recording code, **When** the old and the new test run,
   **Then** both fail.
3. **Given** the E35 dev dry run of this commit and of the baseline, **When** the evidence tool compares them, **Then**
   the verdict is identical (or only the chore C37 addition) and the call lines are equal.

---

### User Story 2 - Helpers test keeps running until its subject retires (Priority: P2)

A reviewer sees research.r7_helpers unchanged and passing, with the census saying it retires together with
run_experiment.py (MG-1084), because every assertion calls that module's functions in-process against the old e02 and
e43 copies on the statistics oracle.

**Independent Test**: research.r7_helpers passes; the census lists the file as pending MG-1084 with that reason.

**Acceptance Scenarios**:

1. **Given** the converted tree, **When** the census check runs, **Then** test_helpers.py is pending MG-1084 and has no
   family D row.

---

### User Story 3 - Census and family D map stay accurate (Priority: P1)

The lead opens the census, the family D map and the slice plan and sees each c4 file with its disposition: the removed
parts gone, the in-process residuals and fixtures pending the MG id that retires their subject, the shared planting
helpers kept while imported, and slice MG-1083c4 replaced by a completion comment.

**Independent Test**: governance.r8_python_census, governance.r6_no_python_tooling and the honesty-reasons check pass.

**Acceptance Scenarios**:

1. **Given** the converted tree, **When** the census check runs, **Then** it reports OK and no slice row names MG-1083c4.

### Edge Cases

- The planted root's E93 analysis is replaced by the planted census analysis and the frozen file rewritten before the
  dry run (setup only, never an expected value), as before.
- The refusal and call-log parts need the run id and listing of the same planted run; the compiled program passes the
  run folder to the residual Python part instead of running a second dry run.
- If the planted dry run fails, the later checks of the planted run are skipped and reported as failures, but the
  baseline comparison still runs, as before.
- The baseline comparison reads the baseline revision from the repository's history (git), never a registered input;
  its 1500 s step timeout and the test's 1800 s timeout stay.
- Old studio call lines are compared without their attempt number (E35 analysis rows shift it), as before.
- Runner mutants are copies of the source tree with one planted change; the live runner file is never edited.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: research.r7_recording_step MUST keep its name, label, timeout, environment and pass line and MUST run a
  compiled test program; research.r7_helpers MUST stay unchanged.
- **FR-002**: Every assertion of test_recording_step.py MUST map one to one to an assertion id of the new program or of
  the residual Python part, recorded in an assertion map in this spec's evidence/ folder.
- **FR-003**: Expected values MUST be hand-written in the test source (counts, call order, outcome words, refusal
  reasons, baseline revision) or be the run's own files; never computed by the runner.
- **FR-004**: Before the old test is reduced, old and new MUST run side by side on the real tree and on runner mutants
  with equal verdicts; each reachable assertion id MUST be caught by at least one mutant, ids that only guard fixed
  inputs are named in the map; logs kept in evidence/.
- **FR-005**: The parts that call run_experiment.py in-process (the five recorded-input refusals and the two call-log
  cases) MUST stay as a short residual Python part at the same path (tests/r6/r7/test_recording_step.py), run by the
  compiled program as a subprocess on the planted run folder, classed pending MG-1084 in the census.
- **FR-006**: The planted root MUST come from the existing shared compiled planting port, with no second copy.
- **FR-007**: The census, family D map, slice plan, MG-965 reconciliation and honesty reasons MUST match the tree:
  test_helpers.py and the residual pending MG-1084, planted_e93.py and residual_template.py pending MG-1085 (fixture and
  kit data of the entry retirements), plant.py and oracle_runner.py kept while imported, slice MG-1083c4 replaced by a
  completion comment.
- **FR-008**: No registration or deviation file, frozen record, evidence_registry/frozen.json, gated spec, pinned doc or
  live scripts/experiments Python is changed; no holdout path is read, listed or hashed; no provider is called.
- **FR-009**: Runner mutants MUST be planted only in a scratch clone of this branch's commit, never in the slot's
  working tree; the pass line MUST stay byte for byte.

### Key Entities

- **Assertion map**: old line, old check, new assertion id, side (compiled or residual), expected-value source.
- **Runner mutant**: a copy of the source tree's scripts/experiments with one planted change in run_experiment.py, and
  the tests expected to fail on it.
- **Residual part**: the in-process Python checks kept until their subject module retires.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: research.r7_recording_step and research.r7_helpers pass on the converted tree.
- **SC-002**: 100% of the old recording-step assertions appear in the assertion map with a new id; 0 dropped without a
  recorded reason.
- **SC-003**: On every mutant and on the baseline, old and new give the same verdict (100% agreement).
- **SC-004**: The census check reports OK; family D and the slice plan have 0 rows naming MG-1083c4.

## Assumptions

- run_experiment.py retires in MG-1084 and the fixture analyses in MG-1085; their in-process tests retire with them.
- plant.py is still imported by pipeline_plant.py (slice c5) and by historical eNN parity tests; oracle_runner.py by
  test_null_wording.py and the eNN parity tests; both stay and their rows move off slice c4.
- The compiled planting port (the planted pipeline root of the converted runner tests) can plant the runner fixtures
  with E93.
