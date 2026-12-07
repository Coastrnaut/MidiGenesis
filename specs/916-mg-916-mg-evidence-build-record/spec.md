# Feature Specification: `mg_evidence build freeze/check` and the CLI reference target

**Feature Branch**: `feat/mg-913-916-corpus-runner-build`

**Created**: 2026-12-07

**Status**: Draft

**Input**: Round 7 plan entry MG-916: port of evidence.py build-freeze (the MG-769 precondition verdict) and build-check
(record, after-products, configurations); evidence.py cli-reference becomes an output target of the studio catalog page
generator. Nothing here runs the freeze.

## Clarifications

### Session 2026-12-07

- Q: Where does the generator get the envelope field list that cli.md prints? → A: From the envelope the in-process studio host builds for `studio --help --json` (the same builder the programs use), so no program is started.
- Q: Which modes does the cli.md target have? → A: The same as the command catalog page: check by default (stale or missing file fails), `--write` rewrites; both pages are written together by the goldens catalogs class.
- Q: Which branch counts as main for the on-main rule? → A: The local `main` ref of `--root`, as evidence.py (planted repositories create it).
- Q: Where does the human `evidence build <check>: OK` line go? → A: Into the outcome text printed without `--json`, only for outcomes ok and pre_freeze; the JSON result is the contract.
- Q: What does a check that cannot read its inputs return? → A: Exit 3 for a missing ledger or failing git start, exit 5 for a record or JSON input that is not valid JSON, exit 0 for every reached verdict including failures.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check the evidence-build record (Priority: P1)

The person who keeps the evidence pack (or CI through the governance tests) asks whether the committed evidence-build
record still holds: no build input changed after the freeze commit, every freeze predecessor is an ancestor and the
record's checked list matches, and the configuration fields describe the three frozen configurations correctly.

**Why this priority**: These checks guard every run of record after MG-769; they run on every gate.

**Independent Test**: On planted git repositories with planted records, each of the three checks gives the same outcome
and problem list as evidence.py build-check.

**Acceptance Scenarios**:

1. **Given** a repository without a record, **When** any of the three checks runs, **Then** the outcome is
   `pre_freeze` with no problems.
2. **Given** a record and a later commit changing a build input (src/, include/, cmake/, CMakePresets.json, a
   CMakeLists.txt outside tests/), **When** `build check record` runs, **Then** the outcome is
   `build_input_after_freeze` naming the commit (12 characters) and the path; docs, tests and scripts/experiments
   changes pass.
3. **Given** a record whose source commit is not in the history, **When** a check runs, **Then** the outcome is
   `history_missing`, never a pass.
4. **Given** a record whose checked list differs from the ledger predecessors of MG-769 plus the precondition ids, or a
   predecessor that is open or not an ancestor, **When** `build check after-products` runs, **Then** the outcome is
   `checked_list_differs` or `predecessor_open` with evidence.py's texts.
5. **Given** records with a missing field, an absolute path, a wrong fp or Qt split, two compilers, a folder outside
   the bin root or undecided parser inputs, **When** `build check configurations` runs, **Then** the outcome is
   respectively `record_incomplete`, `absolute_path_in_record`, `fp_split_wrong`, `qt_split_wrong`,
   `compiler_differs`, `built_outside_bin_root` or `parser_inputs_undecided`.

---

### User Story 2 - Freeze precondition verdict without building (Priority: P1)

Before MG-769 runs the freeze, the lead asks whether a commit may be frozen: it is main or an ancestor, every required
id passed with a gated revision that is an ancestor, and both prompt-parser branches are merged or excluded.

**Why this priority**: The verdict decides when the freeze can start; it must agree with evidence.py.

**Independent Test**: `build freeze --check-only --commit REV` on planted repositories gives evidence.py's outcome
(`preconditions_ok`, `refused_commit_not_on_main`, `refused_preconditions`, `refused_parser_inputs`) and problems.

**Acceptance Scenarios**:

1. **Given** a planted ledger whose MG-769 predecessors all passed at ancestor revisions and decided parser inputs,
   **When** the check-only verdict runs, **Then** the outcome is `preconditions_ok` with the checked rows and the
   parser decisions.
2. **Given** an open predecessor, a revision not in the history or not an ancestor, **Then** the outcome is
   `refused_preconditions` with one problem per id in evidence.py's wording.
3. **Given** `build freeze` without `--check-only` (or with `--rebuild` / `--rehearse`), **Then** the tool refuses
   with a usage error that names evidence.py as the owner of the build path (nothing here builds).

---

### User Story 3 - CLI reference from the catalog generator (Priority: P2)

The evidence pack's studio CLI reference (cli.md) is written by the same generator that writes the command catalog
page, from the same catalog, so the two never drift.

**Why this priority**: Removes a second Python renderer; byte identity keeps the paper's part (d) unchanged.

**Independent Test**: The generator's write mode produces cli.md byte-identical to `evidence.py cli-reference write`
from the same studio program; its check mode reports a stale file.

**Acceptance Scenarios**:

1. **Given** the built studio program, **When** the catalog generator writes its targets, **Then** cli.md equals the
   evidence.py rendering byte for byte (LF endings).
2. **Given** an edited cli.md, **When** the generator's check runs, **Then** it reports cli.md stale.

### Edge Cases

- The record file exists but is not JSON: validation error (exit 5), as evidence.py.
- The ledger is missing for after-products: unreadable input (exit 3).
- `--check-only` together with `--rebuild` or `--rehearse`: usage error (exit 2).
- `--commit` that does not resolve: usage error (exit 2).
- No local binaries for the configurations check: the runner check is skipped, as evidence.py.
- A shallow clone without the freeze commit: `history_missing`.
- The holdout is never touched: the record names only the committed hash file path, and in tests its hash comes from
  a planted file in a planted repository.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence build check record|after-products|configurations [--root DIR]` MUST give evidence.py
  build-check's outcome and problem list for every outcome named in User Story 1, reading the record at
  docs/lab/engineering/rounds/round6/evidence-build.json; exit 0 whenever a verdict was reached (the `evidence build <check>: OK` line in the text output for ok and pre_freeze), 3 for unreadable inputs, 5 for invalid JSON.
- **FR-002**: The build-input rule MUST be evidence.py's: paths under src/, include/, cmake/, CMakePresets.json, and
  any CMakeLists.txt outside tests/.
- **FR-003**: The record-field rules (required fields, schema, 40-hex source commit, fixture and hash-file
  sub-fields, parser inputs, non-empty checked list, exactly the three configurations release, core-release and
  fp-fast-probe, each with every configuration field) MUST match evidence.py.
- **FR-004**: The configurations check MUST, when the local bin root for the record's commit exists, run the MG-915
  evidence-build check against those binaries and report `runner_check_failed` with its reason.
- **FR-005**: `mg_evidence build freeze --check-only [--commit REV] [--root DIR]` MUST give evidence.py's precondition
  verdict (schema midigenesis.r6.evidence_build_freeze.v1, outcome, problems, checked rows, parser decisions) using
  only read-only git queries against the local `main` ref; without `--check-only` it MUST refuse with exit 2 and build nothing.
- **FR-006**: The required ids MUST be the ledger's MG-769 predecessors plus the ids of
  evidence-build-preconditions.json, read at the freeze commit; an id passes when it is `pass` (or `not_applicable`
  without a revision) with a gated revision that exists and is an ancestor of the commit.
- **FR-007**: The studio catalog page generator MUST gain cli.md
  (docs/lab/engineering/rounds/round6/evidence-release/cli.md) as an output target, byte-identical to evidence.py
  cli-reference write for the same program, with a check mode (default) reporting a stale or missing file and `--write`; the envelope field list comes from the in-process host's `studio --help --json` envelope; the catalogs class of the
  goldens update writes it.
- **FR-008**: Output MUST be canonical JSON in the mg.evidence.cli/1 envelope with schemas under docs/cli/schema/,
  repository-relative paths only, no clock, host or random value.
- **FR-009**: The tool MUST stay Qt-free and network-free and evidence.py MUST stay unchanged (its wrapper is MG-964);
  `governance.r6_evidence_build_record` MUST pass unchanged.
- **FR-010**: Tests MUST use planted git repositories and planted records only, recorded in
  specs/916-mg-916-mg-evidence-build-record/equivalence.md with evidence.py's outputs; never the holdout, never a
  provider call, never the freeze itself.

### Key Entities

- **Evidence-build record**: schema midigenesis.r6.evidence_build.v1; source commit, bin root, fixture set, hash file
  path and sha256, parser inputs, checked rows, configurations (three, each with preset, flags, fp mode, Qt, compiler,
  CLIs, folders, informational binary sha256).
- **Check verdict**: check name, outcome, problems.
- **Freeze verdict**: commit, outcome, problems, checked rows, parser decisions.
- **CLI reference**: the cli.md text rendered from the studio catalog.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every build-check outcome (at least 12 planted cases covering all outcomes of User Story 1) equals
  evidence.py's outcome and problem list.
- **SC-002**: The four precondition outcomes on planted repositories equal evidence.py's.
- **SC-003**: cli.md written by the catalog generator equals evidence.py cli-reference write byte for byte.
- **SC-004**: `ctest -R "^(evidence\.r7_build_record|governance\.r6_evidence_build_record)$"` passes, the governance
  test unchanged.

## Assumptions

- MG-915's evidence-build check (CLI `--version --json` fields against the record) is on the branch first.
- The build, rebuild and rehearse paths of build-freeze stay in evidence.py until a later feature (MG-964/MG-971)
  decides their port; MG-769 runs the freeze with evidence.py.
- The studio catalog page generator is the existing r6_studio_catalog_check writer used by the goldens catalogs class.
