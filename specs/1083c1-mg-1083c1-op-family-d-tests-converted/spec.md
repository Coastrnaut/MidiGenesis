# Feature Specification: Op family D Python test converted (MG-1083c1)

**Feature Branch**: `round8/mg-1083bcd-famd` (spec folder `specs/1083c1-mg-1083c1-op-family-d-tests-converted`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083c1, piece c1 of MG-1083c (Round 8 F35-B, family D), split by file group under cycle-time rule 7
(lead pre-approved 2026-12-10, reversible; recorded in `tests/governance/r8/family_d_slices.tsv`). Scope: the
`tests/governance/r8/family_d.tsv` row naming MG-1083c1, `tests/r6/r7/op_check.py` (543 lines; CTests
evidence.r7_op_plan, evidence.r7_op_transcript, evidence.r7_op_replay, evidence.r7_op_new_experiment). Method of
MG-1083b: one-to-one assertion map, the old Python test and the new compiled test run side by side on the same planted
inputs and mutants, all agreeing, before the Python file is removed. Acceptance R8F35-AC02.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What is a mutant for the side-by-side proof, given that the subject is a built binary? → A: a copy of the
  evidence.r7_oracle_runner export with one planted change in its studio operator sources (a refusal message, a verify
  outcome, a replay outcome or field, a lint rule name, a freeze refusal, a session file byte); both the old and the
  new test run against each copy (MG_R7_ORACLE_RUNNER pointed at it) and must give the same verdict per case.
- Q: Must the compiled planted runner root equal the one plant.py writes? → A: yes, byte for byte: the side-by-side
  log records one tree comparison of the two roots (file list and sha256 of every file).
- Q: How are rewritten transcript lines serialized? → A: as the old test did (sorted keys, no spaces, non-ASCII
  escaped as \uXXXX), so a re-linked chain hashes the same bytes; the hashes are sha256 of those bytes.
- Q: Are per-call timeouts and the work folders kept? → A: yes: 1200 s per tool call, the same `--work` folders in
  the build tree, the same folder moves between the tools.
- Q: Is the old argument contract kept (`--case`, `--evidence`, `--bin`, `--work`)? → A: yes, with the same refusals
  (`--bin` required except for new-experiment; missing MG_R7_ORACLE_RUNNER named).

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who merges and gates the slice, QA and research reviewers, who must see that no
assertion of the evidence-tool operator equivalence tests was lost when the Python test was removed, and the census
check, which must stay green.

### User Story 1 - Operator session equivalence runs without its Python harness (Priority: P1)

A reviewer runs evidence.r7_op_plan, evidence.r7_op_transcript and evidence.r7_op_replay and gets the same verdicts as
before from a compiled test program: the evidence tool's `op` verbs and the pre-MG-963 studio operator (the oracle of
the evidence.r7_oracle_runner export) give identical exit codes, standard output and standard error (CRLF read as LF;
standard error not compared on an internal error) for every recorded step, identical session files, identical
verdicts on tampered copies, identical replays and reports, and every planted divergence is detected.

**Why this priority**: these tests guard the operator sessions the experiment runs are recorded with.

**Independent Test**: on the real tree the three tests pass; with an oracle copy whose output is changed (a refusal
message, a verify outcome, a replay outcome) both the old and the new test fail.

**Acceptance Scenarios**:

1. **Given** the planted runner root and the reference song, **When** both tools record the development sessions
   `s` and `p` (studio requests, a placed input, refusals, secret-like arguments, the E93 plan and run), **Then** every
   step's outputs are equal and the plan.json files are byte-equal (plan case).
2. **Given** the same recordings, **When** the transcript case runs, **Then** the listed session files and blob names
   are equal, no recorded file except session.json holds a credential prefix or an absolute local path, session.json
   keys are within {bin, program, root, entry}, and five tampered copies per session get equal verdicts, the untouched
   copy verifies and the others are `chain_broken`.
3. **Given** the recorded sessions and three planted copies (a rewritten kept blob, a non-offline provider, a tampered
   transcript), **When** both tools replay, report and verify them, **Then** outputs and replayed files are equal, the
   untouched session replays, the planted copies give `replay_mismatch` on the named field or the
   `op.replay.unverified` refusal.

---

### User Story 2 - Experiment scaffold equivalence runs without its Python harness (Priority: P1)

A reviewer runs evidence.r7_op_new_experiment and gets the same verdicts: scaffold and freeze on a synthetic root give
equal outputs and files for both tools, planted freeze defects are refused alike, freezing is add-only, the valid
draft has a lock, and the reproducibility lint finds all five rules in exactly the three planted files, its findings
change when the listed fixture is removed and are equal for both tools.

**Independent Test**: real tree passes; an oracle copy with a changed lint rule name or freeze refusal makes both old
and new fail.

**Acceptance Scenarios**:

1. **Given** a synthetic root with one fixture, **When** both tools run the scaffold and freeze steps, **Then** all
   outputs and the experiment files are equal and the valid draft holds prereg.lock.json.
2. **Given** the planted lint drafts, **When** they are frozen with and without the listed fixture, **Then** the lint
   rules are exactly unseeded-random, wall-clock, unlisted-read, subprocess-or-socket and hash-order over run.py,
   helper.py and seeded.py, and the two freeze outputs differ from each other and agree between the tools.

---

### User Story 3 - Census and family D map stay accurate (Priority: P1)

The lead opens the census and the family D map and sees no row for op_check.py and no slice MG-1083c1, with a
completion comment in the slice plan.

**Independent Test**: governance.r8_python_census and its self-test pass.

**Acceptance Scenarios**:

1. **Given** the converted tree, **When** the census check runs, **Then** it reports OK with no family D row and no
   slice row naming MG-1083c1.

### Edge Cases

- The oracle needs the evidence.r7_oracle_runner export (fixture r7_oracle_runner, environment MG_R7_ORACLE_RUNNER);
  when the variable is missing the test fails with a message naming it, as before.
- Both tools must see the same absolute paths: the work folder is reset and moved aside after each tool, as before.
- plan, transcript and replay start the studio hosts (Qt targets) and are registered only when those exist;
  new-experiment needs the evidence tool and Python only.
- Each case's self-checks ("the comparison catches a planted difference") stay: a changed document, a changed exit
  code, a changed transcript byte, a changed replay report, a changed scaffold byte, a changed lint finding.
- The planted runner root is built by the compiled test as `tests/r6/runner/plant.py --write-root` builds it (no
  binaries, no git); plant.py itself stays (other callers).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The four tests MUST keep their names, labels, timeouts, environment, fixture requirement, pass and fail
  lines (`r7_op_<case>: OK`, `FAIL ` / `r7_op_<case>: FAILED`) and MUST run a compiled test program instead of a
  Python test file.
- **FR-002**: Every assertion of tests/r6/r7/op_check.py MUST map one to one to an assertion id of the new cases,
  recorded in an assertion map in this spec's evidence/ folder.
- **FR-003**: Expected values MUST be hand-written in the test source (outcome words, error codes, lint rule names,
  file names, allowed session.json keys) or be the oracle's own outputs; never computed by the evidence tool.
- **FR-004**: Before op_check.py is deleted, old and new tests MUST run side by side on the real tree and on mutants
  (oracle copies with a planted change) with equal pass/fail verdicts on every case; each new assertion id that a
  mutant can reach MUST be caught by at least one, and the ids that only guard fixed inputs are named in the map; the
  logs MUST be kept in evidence/.
- **FR-005**: The oracle MUST stay the pre-MG-963 studio operator of the export, run as a subprocess from a launcher
  copy with only its repository and import-path lines re-pointed; the subject MUST stay the evidence tool's `op` verbs.
- **FR-006**: The census MUST drop the op_check.py row; the family D map MUST drop its row; the slice plan MUST drop
  MG-1083c1 with a completion comment; the MG-965 reconciliation consumers MUST equal the tree.
- **FR-007**: No registration or deviation file, frozen record, evidence_registry/frozen.json, gated spec, pinned doc or
  live scripts/experiments Python is changed; no holdout path is read, listed or hashed.
- **FR-008**: The compiled planted runner root MUST equal the root `plant.py --write-root` writes (every file and its
  sha256), shown once in the side-by-side log.

### Key Entities

- **Assertion map**: old line, old check, new assertion id, subject (old and new), expected-value source.
- **Mutant**: a copy of the oracle export with one planted change, and the cases expected to fail on it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 tests pass on the converted tree; 0 Python test files remain for them.
- **SC-002**: 100% of the old assertions appear in the assertion map with a new id; 0 dropped without a recorded
  reason.
- **SC-003**: On every mutant and on the unmutated baseline, old and new give the same verdict per case (100%
  agreement); every reachable assertion id is caught by at least one mutant.
- **SC-004**: The census check reports OK; family D has 0 rows naming MG-1083c1.

## Assumptions

- The repository's studio.py forwards every op verb to the evidence tool (MG-963), so the oracle export is the only
  independent side; the export is built by the existing evidence.r7_oracle_runner setup test.
- run_experiment.py, freeze.py and plant.py stay (live or other callers); the compiled test runs freeze.py as a
  subprocess to plant the root, as plant.py does.
