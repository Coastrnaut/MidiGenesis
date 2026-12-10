# Feature Specification: Run entry family D Python tests converted (MG-1083c2)

**Feature Branch**: `round8/mg-1083bcd-famd` (spec folder `specs/1083c2-mg-1083c2-run-entry-family-d-tests-converted`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083c2, piece c2 of MG-1083c (Round 8 F35-B, family D), split by file group under cycle-time rule 7
(lead pre-approved 2026-12-10, reversible; recorded in `tests/governance/r8/family_d_slices.tsv`). Scope: the
`tests/governance/r8/family_d.tsv` rows naming MG-1083c2: `tests/r6/r7/run_entry_check.py` (368 lines, CTest
evidence.r7_run_entry), `tests/r6/r7/run_rendering_check.py` (229 lines, evidence.r7_run_rendering),
`tests/r6/r7/test_runner_context.py` (109 lines, research.r7_runner_context) and `tests/r6/r7/run_routes_analysis.py`
(96 lines, the planted analysis the run-entry test places in E93's slot). Method of MG-1083b and MG-1083c1: one-to-one
assertion map, the old Python tests and the new compiled tests run side by side on the same planted inputs and mutants,
all agreeing, before the Python harness files are removed. Acceptance R8F35-AC02.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What is a mutant for the side-by-side proof, given that the subject is a built binary? → A: a copy of the
  evidence.r7_oracle_runner export with one planted change in its scripts/experiments/run_experiment.py (an outcome
  word, an exit code, a written byte of result.md or manifest.json, a context attribute name, a wording rule, a reason
  text); both the old and the new test run against each copy (MG_R7_ORACLE_RUNNER pointed at it) and must give the same
  verdict per test.
- Q: How is the volatile setup line normalized before comparing attempts.jsonl? → A: as before: the setup line's
  envelope_sha256 and the MCP song.read line's answer_sha256 become "volatile" and the line is re-serialized with sorted
  keys; the same transform is applied to both runners' files, so any deterministic sorted-key serialization keeps the
  comparison's strength.
- Q: How does the compiled test run the old wording check (row O5)? → A: one Python subprocess over all committed
  result.md files (git ls-files, out/ skipped) that imports the repository's run_experiment.py and prints the findings
  as JSON; the evidence tool's `result wording` runs per file as before.
- Q: Is the old argument contract kept (`--mg-evidence`, `--dev-bin`, `--standin`)? → A: yes, plus `--case`,
  `--repo`, `--python` and `--git` for the program; MG_R7_ORACLE_RUNNER is still read from the environment.
- Q: Does the shared planted-root port change the existing runner harness's behaviour? → A: no: the class moves
  unchanged into a shared test header; governance.r6_runner and the r6_runner_harness cases must still pass.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who merges and gates the slice, QA and research reviewers, who must see that no
assertion of the run-entry equivalence tests was lost when the Python harnesses were removed, and the census check,
which must stay green.

### User Story 1 - Run-entry equivalence runs without its Python harness (Priority: P1)

A reviewer runs evidence.r7_run_entry and gets the same verdicts as before from a compiled test program: the evidence
tool's `run` verb and the pre-MG-963 experiment runner (the oracle of the evidence.r7_oracle_runner export) give the
same exit code, the same outcome line and byte-equal run folders (declared volatile setup ids and the new-only
run_environment block aside) for every Context route, the planted fixture entries E90..E97, the preflight and result
faults, the analysis exception, the registered-run refusals and the prereg form; the new-only cases (analysis step
death, a studio answer without `ok`, the inputs_read listing and its refusal, the call-log step) give their declared
exits; and planted differences are detected by both the byte comparison and `equiv compare`.

**Why this priority**: this test is the main guard that the evidence tool runs experiments as the old runner did.

**Independent Test**: the test passes on the real tree; with an oracle copy whose runner writes a changed byte, outcome
or exit code, both the old and the new test fail.

**Acceptance Scenarios**:

1. **Given** a planted root with the routes analysis in E93's slot, **When** both runners run E93 as a dev dry run with a
   fixed clock, **Then** exits and outcome lines are equal, the run folders are byte-equal, attempts.jsonl names every
   route kind and refusal, the songs index lists the taken-name copy with CRLF line ends, and the call-log step agrees
   with the old call-log difference on every planted case.
2. **Given** planted fixture entries and faults, **When** both runners run them, **Then** exits match the expected codes
   (0, 5 or 7 per entry), folders are equal, the oracle refuses the cluster fault and names the analysis error.
3. **Given** a broken frozen.json, **When** both run, **Then** the oracle stops with a traceback (exit 1) and the new
   runner exits 5 naming the file (declared difference).
4. **Given** the prereg experiment form, **When** it is not frozen, intact, has a changed fixture or a changed run file,
   **Then** both runners give equal results with exits 7, 0, 7 and 7.

---

### User Story 2 - Run rendering equivalence runs without its Python harness (Priority: P1)

A reviewer runs evidence.r7_run_rendering and gets the same verdicts: every result-document rendering branch, the
wording guard, the raw table record, the evidence-dir copy (its runner-run.json `command` field and that file's manifest.json hash are declared differences, blanked in both trees before the comparison; no home, dev-bin or
absolute path in any written file, also when the home folder is pointed at the dev-bin's parent), the new-only
non-finite (exit 5) and unwritable evidence dir (exit 3) cases, and the wording guard of `result wording` against the
old wording check over every committed result.md.

**Independent Test**: the real tree passes; an oracle copy with a changed rendering or wording rule makes both fail.

**Acceptance Scenarios**:

1. **Given** each planted result document, **When** both runners render it, **Then** the run folders are byte-equal
   and the wording case lists at least five guard lines in deviations.md.
2. **Given** the committed result.md files, **When** both wording checks read them, **Then** their findings (line,
   rule, text) are equal per file.

---

### User Story 3 - Runner context equivalence runs without its Python harness (Priority: P1)

A reviewer runs research.r7_runner_context and gets the same verdicts: the analysis step's context exposes the same
public attributes and values as the old Context (declared extras aside), keeps the ValueError and RuntimeError routes,
and an escaping RuntimeError ends both runs not_run `analysis_error: RuntimeError`, exit 7; a planted extra attribute
is reported.

**Independent Test**: real tree passes; an oracle copy with a renamed context attribute makes both fail.

**Acceptance Scenarios**:

1. **Given** the attribute stand-in, **When** both runners run it, **Then** the attribute notes are equal and contain
   root, entry, out_dir, songs_dir, bin_dirs, seq and notes.
2. **Given** the crash stand-in, **When** both run, **Then** both exit 7 with the named reason.

---

### User Story 4 - Census and family D map stay accurate (Priority: P1)

The lead opens the census and the family D map and sees no row for the removed harness files, run_routes_analysis.py
kept as a planted analysis fixture, and no slice MG-1083c2, with a completion comment in the slice plan.

**Independent Test**: governance.r8_python_census and governance.r6_no_python_tooling and their self-tests pass.

**Acceptance Scenarios**:

1. **Given** the converted tree, **When** the census check runs, **Then** it reports OK with no slice row naming
   MG-1083c2.

### Edge Cases

- The oracle needs the evidence.r7_oracle_runner export (MG_R7_ORACLE_RUNNER); missing, the test fails naming it.
- Both runners must see the same absolute paths: the planted root's out/ (or the prereg results folder) is moved aside
  after the old run, as before.
- The planted analyses (the routes analysis and the stand-in texts) stay Python: the runner's analysis step executes
  Python analyses, so they are inputs of the subject, not test harness.
- A planted root inside another checkout never lists that checkout's git state (the git-status diagnostic reads only a
  root that is its own repository).
- Self-checks stay: a planted changed byte is reported by the tree comparison and by `equiv compare`; a planted extra
  attribute is reported.
- evidence.r7_run_entry stays RUN_SERIAL; the run-entry and rendering tests keep 1800 s timeouts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The three tests MUST keep their names, labels, timeouts, RUN_SERIAL, environment, fixture requirement,
  pass and fail lines and MUST run a compiled test program instead of a Python test file.
- **FR-002**: Every assertion of the three Python harnesses MUST map one to one to an assertion id of the new cases,
  recorded in an assertion map per old file in this spec's evidence/ folder.
- **FR-003**: Expected values MUST be hand-written in the test source (exit codes, outcome words, reasons, attribute
  names, route kinds) or be the oracle's own outputs; never computed by the evidence tool.
- **FR-004**: Before the harness files are deleted, old and new tests MUST run side by side on the real tree and on
  mutants (oracle copies with a planted change) with equal verdicts on every case; each reachable assertion id MUST be
  caught by at least one mutant, ids that only guard fixed inputs are named in the map; logs kept in evidence/.
- **FR-005**: The oracle MUST stay the export's run_experiment.py run as a subprocess; the subject MUST stay the
  evidence tool's `run`, `equiv compare` and `result wording` verbs.
- **FR-006**: The planted root MUST be built by one shared compiled port of plant.py used by every converted harness
  (no second copy); the existing runner harness MUST keep passing after it moves to the shared port.
- **FR-007**: The census MUST drop the removed files' rows; the family D map MUST drop them and keep
  run_routes_analysis.py as a fixture; the slice plan MUST drop MG-1083c2 with a completion comment; the MG-965
  reconciliation consumers MUST equal the tree.
- **FR-008**: No registration or deviation file, frozen record, evidence_registry/frozen.json, gated spec, pinned doc or
  live scripts/experiments Python is changed; no holdout path is read, listed or hashed.

### Key Entities

- **Assertion map**: old line, old check, new assertion id, subject (old and new), expected-value source.
- **Mutant**: a copy of the oracle export with one planted change, and the cases expected to fail on it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 tests pass on the converted tree; 0 Python harness files remain for them.
- **SC-002**: 100% of the old assertions appear in the assertion maps with a new id; 0 dropped without a recorded reason.
- **SC-003**: On every mutant and on the baseline, old and new give the same verdict per test (100% agreement); every
  reachable assertion id is caught by at least one mutant.
- **SC-004**: The census check reports OK; family D and the slice plan have 0 rows naming MG-1083c2.

## Assumptions

- The repository's run_experiment.py forwards runs to the evidence tool and hosts the new side's analysis step
  (MG-963), so the oracle export is the only independent side.
- run_experiment.py, freeze.py and plant.py stay (live or other callers); the compiled test runs freeze.py as a
  subprocess to plant the root and runs the old wording check of the repository's run_experiment.py as a subprocess.
