# Feature Specification: Clean room and run-all family D Python tests converted (MG-1083c5)

**Feature Branch**: `round8/mg-1083bcd-famd` (spec folder `specs/1083c5-mg-1083c5-cleanroom-run-all-family-d-tests-converted`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083c5, piece c5 of MG-1083c (Round 8 F35-B, family D), split by file group under cycle-time rule 7
(lead pre-approved 2026-12-10, reversible; recorded in `tests/governance/r8/family_d_slices.tsv`). Scope: the
`tests/governance/r8/family_d.tsv` rows naming MG-1083c5: `tests/r6/r7/cleanroom_check.py` (173 lines, CTest
evidence.r7_cleanroom), `tests/r6/r7/run_all_check.py` (217 lines, evidence.r7_run_all), the helpers only they reach,
`tests/r6/pipeline/cleanroom/cleanroom_common.py` (79 lines) and `tests/r6/pipeline/cleanroom/test_cleanroom_planted_diff.py`
(its own CTest already converted by MG-970), and the shared helpers `tests/r6/pipeline/orchestrator/pipeline_plant.py`
and `tests/r6/runner/oracle_evidence.py` (kept while imported). Method of MG-1083c1..c4: one-to-one assertion map, the
old Python tests and the new compiled tests run side by side on the same planted inputs and on mutants (copies of the
oracle export with one planted change in its evidence.py), all agreeing, before the Python files are removed.
Acceptance R8F35-AC02.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What is a mutant for the side-by-side proof? → A: a copy of the evidence.r7_oracle_runner export with one planted
  change in its scripts/experiments/evidence.py (a clean-room outcome word, a failed-step name, an exit code, a run-all
  status or summary key, a journal reason); the old and the new test both run against each copy (MG_R7_ORACLE_RUNNER
  pointed at it) and must give the same verdict per test, as in MG-1083c3.
- Q: Is there one program or two? → A: one program with two cases (`--case cleanroom|run_all`), as the c3 program; the
  two tests keep their own names, pass lines and properties.
- Q: Where do the bundle-pair, bundle-rewrite and planted-root steps come from? → A: from the existing compiled ports
  (the clean-room helpers of MG-970 and the planted pipeline root); a step that now lives inside one converted program
  (the bundle rewrite) is moved unchanged into the shared clean-room helper header so both programs use one copy.
- Q: How are the clean-room reports compared? → A: as before: both report files concatenated, the work-folder stamp
  blanked, and in commit mode the environment-differences part blanked (declared code identity); compared byte for
  byte, with the old error line compared when the exit is not zero (usage exits excepted).
- Q: Do helpers survive the slice? → A: cleanroom_common.py and test_cleanroom_planted_diff.py are removed with their
  last importer; pipeline_plant.py stays (selfcheck_common.py, historical parity) and oracle_evidence.py stays (the
  historical oracles), both moved to slice extended-after-audit with their remaining importers named.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who merges and gates the slice, QA and research reviewers, who must see that no
assertion of the clean-room and run-all equivalence tests was lost, and the census check, which must stay green.

### User Story 1 - Clean-room equivalence runs without its Python harness (Priority: P1)

A reviewer runs evidence.r7_cleanroom and gets the same verdicts as before from a compiled program: compare mode
on bundle pairs built from the synthetic fixture run folder (identical, one planted content byte, volatile fields only,
an edited bundle) and the usage and input failures give byte-equal report files and equal exits from the evidence tool
and the pre-MG-964 evidence.py (the oracle); commit mode on a planted git root with the dev binaries gives reports equal
apart from the declared volatile worktree stamp; the planted failures (a missing commit, a changed reference byte, a
broken committed registry, registered mode without a matching preset, a missing reference) give equal exits; one planted
failing verdict is reported.

**Why this priority**: the clean room is the reproducibility guard of the evidence release.

**Independent Test**: the test passes on the real tree; with an oracle copy whose clean room writes a changed report byte
or exit code, both the old and the new test fail.

**Acceptance Scenarios**:

1. **Given** each compare-mode pair, **When** both tools compare it, **Then** exits and report files are equal.
2. **Given** the planted git root, **When** both tools run the development clean room, **Then** the reports are equal
   after blanking the worktree stamp.
3. **Given** each planted failure, **When** both tools run, **Then** the exits are equal.

---

### User Story 2 - Run-all equivalence runs without its Python harness (Priority: P1)

A reviewer runs evidence.r7_run_all and gets the same verdicts: the dry-run plan of the repository's registry from both
tools is byte-equal (read only); a planted pipeline root (entries E81..E87 with their dependencies, a failing analysis,
a paid and a live-model entry) run in development mode by both tools one after the other gives equal exit, stdout
document, plan, summary, bundle content files and content roots; the journal cases (torn last record, damaged earlier
record, unlisted entry file) agree; the declared new-only case (a runner result without `outcome`: status failed
missing_key, exit 5) holds; one planted extra difference is reported.

**Independent Test**: the real tree passes; an oracle copy with a changed run-all rule makes both fail.

**Acceptance Scenarios**:

1. **Given** the planted root, **When** both tools run all entries, **Then** every compared output is equal.
2. **Given** each journal case, **When** both tools resume, **Then** exits and documents are equal.

---

### User Story 3 - Census and family D map stay accurate (Priority: P1)

The lead sees no row for the removed Python files, the kept shared helpers classed by their remaining importers, and
slice MG-1083c5 replaced by a completion comment, closing MG-1083c.

**Independent Test**: governance.r8_python_census, governance.r6_no_python_tooling and governance.r6_test_honesty pass.

**Acceptance Scenarios**:

1. **Given** the converted tree, **When** the census check runs, **Then** it reports OK and no slice row names an
   MG-1083c piece.

### Edge Cases

- The oracle is found as before (the evidence.r7_oracle_runner export when MG_R7_ORACLE_RUNNER is set, else the cached
  archive of the old revision); if it cannot be found the tests fail naming it.
- The two tools run one after the other on the same planted root; the first tool's outputs are moved aside or removed
  before the second, as before.
- Bytecode caches written by the oracle under the planted scripts folder are removed before the evidence tool runs.
- The clean-room work folder and worktree are named by a UTC stamp, declared volatile; in commit mode the report's
  environment-differences part is also blanked (it records the driver, a declared code identity), and in run-all the
  summary entries' manifest_sha256 is blanked (fresh studio ids per call; the bundle content covers the manifests).
  Nothing else is normalized.
- The dry-run plan of the repository's registry reads the tree only and writes nothing.
- The tests keep their timeouts (900 s clean room, 1800 s run all), the offscreen environment, the clean room's "FAIL "
  fail regex and both pass lines.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: evidence.r7_cleanroom and evidence.r7_run_all MUST keep their names, labels, timeouts, environment, pass
  and fail regexes and pass lines and MUST run a compiled test program.
- **FR-002**: Every assertion of cleanroom_check.py and run_all_check.py, and every assertion of the helper functions
  they call, MUST map one to one to an assertion id of the new cases, recorded in an assertion map per old file in this
  spec's evidence/ folder.
- **FR-003**: Expected values MUST be hand-written in the test source or be the oracle's own outputs; never computed by
  the evidence tool.
- **FR-004**: Before the Python files are deleted, old and new MUST run side by side on the real tree and on oracle
  mutants with equal verdicts; each reachable assertion id MUST be caught by at least one mutant, ids that only guard
  fixed inputs are named in the map; logs kept in evidence/.
- **FR-005**: The oracle MUST stay the pre-MG-964 evidence.py run as a subprocess; the subject MUST stay the evidence
  tool's `cleanroom` and `run-all` verbs run as subprocesses.
- **FR-006**: The planted roots MUST come from the existing shared compiled ports, with no second copy.
- **FR-007**: The census, family D map, slice plan (MG-1083c5 replaced by a completion comment), MG-965 reconciliation
  and honesty reasons MUST match the tree; pipeline_plant.py and oracle_evidence.py stay while imported, classed by
  their remaining importers.
- **FR-008**: No registration or deviation file, frozen record, evidence_registry/frozen.json, gated spec, pinned doc or
  live scripts/experiments Python is changed; no holdout path is read, listed or hashed; no provider is called.

### Key Entities

- **Assertion map**: old line, old check, new assertion id, subject (old and new), expected-value source.
- **Mutant**: a copy of the oracle export with one planted change in evidence.py, and the tests expected to fail on it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 tests pass on the converted tree; 0 of the removed Python files remain.
- **SC-002**: 100% of the old assertions appear in the assertion maps with a new id; 0 dropped without a recorded reason.
- **SC-003**: On every mutant and on the baseline, old and new give the same verdict per test (100% agreement).
- **SC-004**: The census check reports OK; family D and the slice plan have 0 rows naming MG-1083c5.

## Assumptions

- The compiled planted pipeline root (tests/r6/hb) and the compiled clean-room tests of MG-970 already cover the
  helpers' own planting and bundle-pair building.
- selfcheck_common.py (historical parity, imported by tests/evidence/registry/oracle.py) keeps pipeline_plant.py
  imported; the historical oracles keep oracle_evidence.py imported.
