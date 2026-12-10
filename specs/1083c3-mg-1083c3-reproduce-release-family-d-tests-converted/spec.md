# Feature Specification: Reproduce and release family D Python tests converted (MG-1083c3)

**Feature Branch**: `round8/mg-1083bcd-famd` (spec folder `specs/1083c3-mg-1083c3-reproduce-release-family-d-tests-converted`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083c3, piece c3 of MG-1083c (Round 8 F35-B, family D), split by file group under cycle-time rule 7
(lead pre-approved 2026-12-10, reversible; recorded in `tests/governance/r8/family_d_slices.tsv`). Scope: the
`tests/governance/r8/family_d.tsv` rows naming MG-1083c3: `tests/r6/r7/reproduce_check.py` (375 lines, CTests
evidence.r7_reproduce and evidence.r7_reproduce_tracks), `tests/r6/r7/release_check.py` (212 lines,
evidence.r7_release) and the two helpers only they import, `tests/r6/pipeline/reproduce/test_reproduce.py` (241 lines)
and `tests/r6/release/test_release.py` (295 lines). The helpers' own CTests were already converted (MG-970, MG-971);
they stay only because the r7 checks import them. Method of MG-1083c1 and MG-1083c2: one-to-one assertion map, the old
Python tests and the new compiled tests run side by side on the same planted inputs and mutants, all agreeing, before
the Python files are removed. Acceptance R8F35-AC02.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What is a mutant for the side-by-side proof, given that the subject is a built binary? → A: a copy of the
  evidence.r7_oracle_runner export with one planted change in its scripts/experiments/evidence.py (an exit code, a
  report or manifest key, a reproduce outcome word, a release step name, a check outcome, a run-all result byte); both
  the old and the new test run against each copy (MG_R7_ORACLE_RUNNER pointed at it) and must give the same verdict per
  test.
- Q: The tracks test has no oracle counterpart for its labels; how are its label checks proven? → A: oracle mutants
  reach it through the committed root (the setup runs through the oracle), and paired expected-value mutants (the same
  planted change of one hand-written expected label, cause or exit in the old and the new source) must make both fail
  the same check; ids reached by neither are named in the map.
- Q: Do the setup steps (clean run, claims holm and table, tables render) keep running through the oracle? → A: yes, as
  in the old tests; only the compared `reproduce` and `release` calls run both tools.
- Q: How are reports compared after normalization? → A: the same transforms as before (output folder name blanked,
  timing list removed, the declared run_environment and excluded_keys removed, citation step fields blanked), then a
  structural comparison of the parsed documents; a document that does not parse is compared as bytes (CRLF folded).
- Q: Is the argument contract kept? → A: the three tests keep their names and pass lines; the program takes `--case
  reproduce|tracks|release` with the shared `--mg-evidence --midigenesis --studio-core --python --source` options of the
  converted pipeline tests.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who merges and gates the slice, QA and research reviewers, who must see that no
assertion of the reproduce and release equivalence tests was lost when the Python files were removed, and the census
check, which must stay green.

### User Story 1 - Reproduce equivalence runs without its Python harness (Priority: P1)

A reviewer runs evidence.r7_reproduce and gets the same verdicts as before from a compiled test program: on a planted
pipeline root (entries E81 and E82, the slot binaries recorded as a planted evidence build, one clean run committed as
results of record, a planted inventory and table spec, the rendered claim table and tables) the evidence tool's
`reproduce` verb and the pre-MG-964 evidence.py (the oracle) give the same exit code, the same error line, the same
stdout and the same reproduce-report.json (output folder name blanked, the load-dependent timing list and the declared
run_environment difference left out) for: reproduced, timing and volatile edits, a planted committed value, a planted
table line, a missing build folder, no --build-dir, a wrong build and no record. The run-of-record guard refuses three
output folders with exit 2 and writes nothing; committed files keep their hashes; a planted run_environment difference is
excluded (exit 0) and listed with both values; one planted failing verdict is reported.

**Why this priority**: this test is the guard that reproduction of the results of record works as the old tool did.

**Independent Test**: the test passes on the real tree; with an oracle copy whose reproduce writes a changed report byte
or exit code, both the old and the new test fail.

**Acceptance Scenarios**:

1. **Given** the committed planted root, **When** both tools reproduce it with the planted build, **Then** both exit 0,
   reports are equal after normalization, outcome is reproduced over 2 entries.
2. **Given** a planted committed value or table line, **When** both reproduce, **Then** both exit 5 with equal reports.
3. **Given** a missing build folder, no --build-dir, a wrong build record or no record, **When** both run, **Then** the
   exits are 3, 2, 5 and 3 and equal between the tools.
4. **Given** an output folder inside the results of record, the evidence release or a run folder, **When** the evidence
   tool reproduces into it, **Then** it exits 2 naming the run of record and writes nothing.

---

### User Story 2 - Reproduce tracks run without their Python harness (Priority: P1)

A reviewer runs evidence.r7_reproduce_tracks and gets the same verdicts: on the same planted root, `reproduce --track
A|B|C [--causes FILE]` labels the six planted cases as the reproduction rules say (within tolerance under B:
reproduced_within_tolerance with float_order, exit 0; the same change under A and C, outside the tolerance, a changed
category: failed unexplained; a changed manifest input hash: failed input_drift; a library_unspecified cause file entry:
not_reproduced, exit 5), the report and stdout are byte-equal with and without --track, the track document names its
schema, track and report hash, the usage and cause-file refusals give their exits, and one planted failing verdict is
caught.

**Independent Test**: the real tree passes; a planted change of the track labels (by a mutant of the tool's inputs) makes
both fail.

**Acceptance Scenarios**:

1. **Given** no difference, **When** tracks A, B and C run, **Then** every entry is reproduced and the report equals the
   plain run's.
2. **Given** each planted case, **When** the named tracks run, **Then** E81 gets the expected label and cause and E82
   stays reproduced.

---

### User Story 3 - Release equivalence runs without its Python harness (Priority: P1)

A reviewer runs evidence.r7_release and gets the same verdicts: on a planted root (E81, E82, E86 not_run, a planted
manuscript) both tools assemble from the same run folder with byte-equal manifest (citation step fields blanked),
README and outputs; assembly from the dev binaries agrees on outcome, entry rows, step names and exits; an assembly
whose work-folder stamps are all taken uses a fresh stamp (exit 0, manifest view equal to the oracle's) and leaves the planted folders alone; the five planted
assemble failures and the eight check cases give the same exit and document; the planted root's refs are unchanged; one
planted failing verdict is reported.

**Independent Test**: the real tree passes; an oracle copy with a changed release rule makes both fail.

**Acceptance Scenarios**:

1. **Given** the committed planted run, **When** both assemble, **Then** both exit 0 and every listed file is byte-equal.
2. **Given** each planted check case on a copy of the release, **When** both check, **Then** exits and documents are
   equal and only the intact copy is verified.

---

### User Story 4 - Census and family D map stay accurate (Priority: P1)

The lead opens the census and the family D map and sees no row for the four removed Python files and no slice
MG-1083c3, with a completion comment in the slice plan.

**Independent Test**: governance.r8_python_census and governance.r6_no_python_tooling and their self-tests pass.

**Acceptance Scenarios**:

1. **Given** the converted tree, **When** the census check runs, **Then** it reports OK with no slice row naming
   MG-1083c3.

### Edge Cases

- The oracle is the pre-MG-964 evidence.py, found as before (the evidence.r7_oracle_runner export when
  MG_R7_ORACLE_RUNNER is set, else the cached archive of the old revision); if it cannot be found the test fails naming it.
- The oracle leaves bytecode caches in the planted scripts folder; they are removed before every evidence-tool pass, as
  before (the registered re-run refuses ignored files under scripts/).
- Timing values depend on wall-clock seconds and machine load; they are listed, never compared, and the planted timing
  values are checked separately.
- The release work folder is named by the UTC second; the taken-stamp case plants 600 seconds of non-empty folders.
- Planted JSON edits (committed results, manifests, release manifests, claim tables) are written once per case and
  read by both tools, so their byte form is not compared; the comparison covers the tools' outputs only.
- Self-checks stay: a planted changed byte (report, manifest) and a relabelled track document are reported.
- The tests keep their 900 s timeouts, the offscreen environment and the "FAIL " fail regex.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The three tests MUST keep their names, labels, timeouts, environment, pass and fail regexes and pass lines
  and MUST run a compiled test program instead of a Python test file.
- **FR-002**: Every assertion of reproduce_check.py and release_check.py, and every assertion of the helper functions
  they call from test_reproduce.py and test_release.py, MUST map one to one to an assertion id of the new cases,
  recorded in an assertion map per old file in this spec's evidence/ folder.
- **FR-003**: Expected values MUST be hand-written in the test source (exit codes, outcome words, labels, causes, step
  names, planted values) or be the oracle's own outputs; never computed by the evidence tool.
- **FR-004**: Before the Python files are deleted, old and new tests MUST run side by side on the real tree and on
  mutants (oracle copies with a planted change) with equal verdicts on every test; each reachable assertion id MUST be
  caught by at least one mutant, ids that only guard fixed inputs are named in the map; logs kept in evidence/.
- **FR-005**: The oracle MUST stay the pre-MG-964 evidence.py run as a subprocess; the subject MUST stay the evidence
  tool's `reproduce` and `release` verbs run as subprocesses.
- **FR-006**: The planted pipeline root MUST come from the existing shared compiled port (the one the converted
  reproduce and release tests use), with no second copy.
- **FR-007**: The census MUST drop the four removed files' rows; the family D map MUST drop them; the slice plan MUST
  drop MG-1083c3 with a completion comment; the MG-965 reconciliation consumers MUST equal the tree; the honesty reasons
  MUST no longer name removed files.
- **FR-008**: No registration or deviation file, frozen record, evidence_registry/frozen.json, gated spec, pinned doc or
  live scripts/experiments Python is changed; no holdout path is read, listed or hashed.

### Key Entities

- **Assertion map**: old line, old check, new assertion id, subject (old and new), expected-value source.
- **Mutant**: a copy of the oracle export with one planted change in evidence.py, and the tests expected to fail on it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 tests pass on the converted tree; 0 of the 4 Python files remain.
- **SC-002**: 100% of the old assertions appear in the assertion maps with a new id; 0 dropped without a recorded reason.
- **SC-003**: On every mutant and on the baseline, old and new give the same verdict per test (100% agreement); every
  reachable assertion id is caught by at least one mutant.
- **SC-004**: The census check reports OK; family D and the slice plan have 0 rows naming MG-1083c3.

## Assumptions

- The repository's evidence.py forwards to the evidence tool (MG-964), so the old revision's evidence.py is the only
  independent side; tests/r6/runner/oracle_evidence.py (slice MG-1083c5) stays and supplies its launcher path.
- pipeline_plant.py and plant.py stay (other importers in slices c4 and c5); the compiled tests use the existing
  compiled planted pipeline root.
- The old tests' setup steps (the clean run, claims, tables) ran through the oracle; the new tests keep that.
