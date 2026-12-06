# Feature Specification: Round 6 Python test folders to CTest (claims docs, hardening, holdout seal, fixture manifest, style bands, critique stored, studio CLI)

**Feature Branch**: `feat/mg-866-752-pytests-client-exp`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-866 (R6-290 batch of the C++/CMake tooling consolidation): port the Round 6 Python test
folders tests/r6/claims_docs, tests/r6/hardening, tests/r6/holdout_sealed, tests/r6/fixture_manifest,
tests/r6/style_bands, tests/r6/critique/stored and tests/cli/studio/core/studio_cli_check.py to `mg_repo_check`
subcommands and `cmake -P` drivers under the same CTest names, with parity before deletion."

## Clarifications

### Session 2026-12-06

Autonomous run: each question was answered with the recommended option as a reversible lead decision.

- Q: Should the stored critique subset be ported to C++ although it selects records through the Python R6-220 reader? → A: No; its two Python files move unchanged to `tests/r6/corpus/critique_stored/` (permanently allowed experiment-pipeline tests), data files stay, CTest name and pass line unchanged (FR-008).
- Q: Does the development-only known-answer derivation get its own new CTest? → A: No; it becomes a subcommand (`--check`/`--write`) whose check of the two committed fixtures runs inside the helper self-test, so the test name list stays identical (FR-002).
- Q: How is the sixth holdout check (real holdout comparison) proven equal without reading the holdout? → A: On planted holdout roots only (self-test cases and parity cases); the current-tree parity case passes an absent `--holdout-root` so the comparison is skipped for both; the gate runs the real comparison (FR-006, SC-004).
- Q: Where do git results and product program output come from? → A: From CMake: the repository file list of `cmake/RepoCheckDriver.cmake` and the batch R6-277 job protocol (`r6-277-jobs.cmake`); `mg_repo_check` starts no process (FR-010).
- Q: Does the feature contact a provider or spend? → A: No. Offline, zero outbound connections, 0 USD; scripted mock providers only in the journey and studio checks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same tests pass with no Python in the ported folders (Priority: P1)

A maintainer runs the Release suite after this feature. Every CTest name that the seven folders registered before still
exists, still passes on the current tree and still fails on each of its planted defects, but no test of these folders
starts a Python interpreter; the folders `tests/r6/claims_docs`, `tests/r6/hardening`, `tests/r6/holdout_sealed`,
`tests/r6/fixture_manifest`, `tests/r6/style_bands` and `tests/r6/critique/stored` hold no `.py` file and
`tests/cli/studio/core/studio_cli_check.py` is gone.

**Why this priority**: it is the plan entry's purpose (owner C++-first rule, 2026-12-04): repository checks are portable
C++ and CMake, Python stays only in the experiment pipeline.

**Independent Test**: `ctest --preset windows-msvc-release -N` before and after list the same names (diff recorded);
the anchored ctest line of this feature passes; `governance.r6_no_python_tooling` passes with the seven MG-866
temporary allowlist entries removed.

**Acceptance Scenarios**:

1. **Given** the base commit's test list, **When** the feature's tree is configured, **Then** `ctest -N` lists exactly
   the same test names (the diff, empty, is recorded in `.autonomy/evidence/MG-866/ctest-names.diff`).
2. **Given** the feature's tree, **When** `governance.r6_readme_status`, `docs.r6_readme_loopback_wording`,
   `docs.r6_engines_determinism_scope`, `docs.r6_spec215_soft_tempo`, `governance.r6_style_band_sources`,
   `governance.r6_fixture_manifest`, `governance.round5_journey_record_hygiene`, `cli.r6_studio_core`,
   `cli.r6_studio_deterministic` and `cli.r6_studio_core_host_parity` run, **Then** each passes with the same pass
   line as before (the PASS_REGULAR_EXPRESSION of each name is unchanged).
3. **Given** the seven folders, **When** `governance.r6_no_python_tooling` scans the tree, **Then** it finds no
   Python file there and no MG-866 temporary allowlist entry remains.
4. **Given** each ported check's planted negative cases, **When** its self-test runs, **Then** every planted defect is
   rejected with the same defect wording as the Python check (wording a test or a guide matches is kept verbatim).

---

### User Story 2 - Parity is proven before anything is deleted (Priority: P1)

A reviewer opens `.autonomy/evidence/MG-866/parity.md` and `tests/repo_check/parity/mg-866.json` and sees, for every
deleted Python file, its replacement run beside it on the current tree and on every planted negative fixture of its
tests, with both verdicts (exit code, defect count, digest of the defect lines; full lines in parity.md) equal.

**Why this priority**: the plan entry's rule "parity before deletion"; a port that silently changes a verdict would hide
a regression.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes: every new registration has a record with equal
old and new verdicts, every replaced file is absent, and no recorded test name is lost.

**Acceptance Scenarios**:

1. **Given** the parity record, **When** batch-parity runs, **Then** every MG-866 registration has a `current-tree`
   case and one case per planted negative, old and new verdicts equal.
2. **Given** a replaced file still present, **When** batch-parity runs, **Then** it fails naming that file.
3. **Given** the deletion commit, **When** it is inspected, **Then** each old file is deleted in the same commit that
   switches its CTest registration.

---

### User Story 3 - The sealed holdout stays sealed while its check is ported (Priority: P1)

The holdout seal check (`governance.r6_holdout_sealed`) keeps all six of its checks in C++ (hash file shape and set
hash, brief-target schema, no repository file hashing to a holdout hash, the authoring record, the R6-245 batch rule
and, when the shared holdout directory exists, the per-file hash and sidecar comparison). Nobody working on this feature
opens, reads or hashes `out/r6-holdout` or its backup: parity of the sixth check is proven on planted holdout roots
only, and the real comparison runs in the lead's batch gate.

**Why this priority**: the holdout must stay unseen until R6-235 (MG-776); a port that read it during development would
break the seal.

**Independent Test**: the C++ self-test plants every defect of the Python self-test (including the holdout-root cases on
a temporary planted root and the staged and untracked copies of a holdout file in a temporary git repository) and
rejects each; the parity record lists the planted-root cases; the feature's evidence states that the real holdout root
was never passed to either implementation.

**Acceptance Scenarios**:

1. **Given** a planted holdout root whose file differs from its listed hash, **When** the check runs with
   `--holdout-root` pointing at it, **Then** it fails naming the file.
2. **Given** no holdout root, **When** the repository mode runs, **Then** the comparison is skipped and the skip is
   printed ("holdout directory ... not found; comparison skipped"), as before.
3. **Given** a repository copy of a holdout file (tracked, staged or untracked), **When** the check runs, **Then** it
   fails naming the copy.

---

### User Story 4 - Checks that run product programs run them through CMake (Priority: P2)

The journey-record hygiene check (MG-658) and the studio command family check (MG-662) start `mg_core_tests`,
`midigenesis_ws` and `midigenesis_studio_core`. After the port, program runs, timeouts, captured output and file hashes
go through CMake (`execute_process`, `file(SHA256)`) and CTest properties, never through a Python harness or a process
start inside `mg_repo_check`.

**Why this priority**: the portable rule allows process starts only in CMake; these two checks cannot be pure file
checks.

**Independent Test**: the tests pass on the Release build; with `midigenesis_ws` absent the journey hygiene check
prints its skip line for the process journey plus its OK line, as before.

**Acceptance Scenarios**:

1. **Given** the Release build, **When** `governance.round5_journey_record_hygiene` runs, **Then** two oracle
   regenerations are byte-identical and no journey record holds a time stamp, absolute path or UUID-shaped id.
2. **Given** a planted record with a time stamp, an absolute path or a UUID, **When** its scan runs, **Then** each is
   rejected.
3. **Given** the Release build, **When** `cli.r6_studio_core`, `cli.r6_studio_deterministic` and
   `cli.r6_studio_core_host_parity` run, **Then** they print `studio_cli_check: OK core|deterministic|parity`.

### Edge Cases

- A check whose Python version imports the experiment pipeline (`scripts/experiments/corpus.py`, the R6-220 single
  reader of recorded LLM data): the stored critique subset (`tests/r6/critique/stored`) selects records only through
  that reader. A C++ port would be a second reader, which R6-220 forbids. Its Python files therefore move, unchanged in
  behaviour, to the permanently allowed experiment-pipeline test folder `tests/r6/corpus/critique_stored/` (the data
  files `manifest.json` and `README.md` stay where they are, so no reference changes); the CTest name and its pass line
  stay. This is a reversible lead decision recorded in the commit, the roster note and Clarifications.
- The development-only known-answer derivation (`tests/r6/hardening/derive_known_answers.py`, no CTest of its own) is
  ported to a subcommand with `--check` and `--write`; its check of the two committed fixtures runs inside the
  repository-check helper self-test, so no new CTest name is added.
- The seeded target redraw of the fixture manifest uses Python's `random.Random(20261203)`; the port reproduces the
  same draw exactly (byte-identical sidecars), proven by the current-tree parity case.
- Checks that call `git` (repository file list, staged blob ids, the commit of the soft-tempo amendment) get those
  results from the CTest driver, not from a process start inside the program.
- Local-only evidence absent (fresh clone, CI): the same skip behaviour as the Python check.
- The journey-record hygiene check regenerates the process journey through `tests/scripts/round5_cli_journey.py`, a
  harness outside these folders that MG-869c ports (temporary allowlist entry "MG-869c (port)"). The ported check keeps
  calling it as a program run through CMake until MG-869c replaces it; when Python or `midigenesis_ws` is absent it prints
  its skip for the process journey plus its OK line, as before. This is the only Python program a ported check still
  starts, and it is owned by MG-869c, not by this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each Python check of the seven folders MUST become one `mg_repo_check` subcommand (or a mode of one), with
  the same options where its CTest registrations pass them and the same defect wording where a test, a guide or a pass
  regular expression matches it.
- **FR-002**: Every CTest name registered for these folders before the feature MUST exist afterwards with an unchanged
  PASS_REGULAR_EXPRESSION, SKIP_REGULAR_EXPRESSION and LABELS, and MUST pass on the current tree; `ctest -N` before and
  after MUST list the same names (diff recorded).
- **FR-003**: Every planted negative case of the Python checks and harnesses MUST remain a planted case of the port
  (self-test case, fixture file plus `WILL_FAIL`/`PASS_REGULAR_EXPRESSION` test, or `cmake -P` driver step); no harness
  stays in Python (the one Python program still started, the MG-869c harness of the process journey, is named under Edge Cases).
- **FR-004**: Before an old file is deleted its replacement MUST be run beside it on the current tree and on every
  planted negative; both verdicts (exit code and defect lines) MUST be recorded in `.autonomy/evidence/MG-866/parity.md`
  and summarised in `tests/repo_check/parity/mg-866.json`; the old file MUST be deleted in the same commit that switches
  its registration.
- **FR-005**: The new code and its CMake MUST be standard C++20 plus CMake/CTest only: no `windows.h`, COM, .NET, Win32
  calls, `cmd` or `powershell`; no process start inside `mg_repo_check` (program runs go through a `cmake -P` driver);
  Qt-free, offline, no download.
- **FR-006**: The holdout seal port MUST keep all six checks; during development and parity it MUST run only on planted
  holdout roots or with the comparison skipped; nothing in this feature opens, reads or hashes `out/r6-holdout` or its
  backup.
- **FR-007**: The fixture manifest port MUST reproduce the seeded sidecar redraw (seed 20261203) byte for byte.
- **FR-008**: The stored critique subset MUST keep reading recorded LLM data only through the R6-220 reader; its Python
  files move to `tests/r6/corpus/critique_stored/` (permanently allowed), leaving `tests/r6/critique/stored` without
  `.py` files.
- **FR-009**: The seven MG-866 temporary entries of `governance.r6_no_python_tooling` MUST be removed and no Python file
  may remain in the six folders or at `tests/cli/studio/core/studio_cli_check.py`.
- **FR-010**: Checks that need `git` results or product program output MUST receive them from a CMake driver (the batch
  R6-277 job protocol or the repository file list of `cmake/RepoCheckDriver.cmake`).
- **FR-011**: Guides and live references that name a deleted script MUST name its replacement (historical records under
  `docs/lab/`, `specs/` and `.autonomy/` stay as they are).

### Key Entities

- **Ported check**: a subcommand of `mg_repo_check` with a run mode, a planted self-test and its CTest names.
- **Parity record**: per check, the replaced files, the CTest names and one case per tree (current and planted) with
  old and new verdicts.
- **Batch list**: `tests/repo_check/batches/mg-866.cmake`, the registrations of this feature.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 Python files remain in the six folders and at the studio CLI check path; 0 MG-866 temporary allowlist
  entries remain.
- **SC-002**: 100% of the previously registered test names of these folders exist and pass; the before/after test name
  diff is empty.
- **SC-003**: 100% of the ported files have a parity record with a current-tree case and one case per planted negative,
  every pair of verdicts equal.
- **SC-004**: 0 reads of the real holdout directory by this feature (stated in the evidence; the self-test uses only
  planted roots).
- **SC-005**: `ctest --preset windows-msvc-release -R "^(governance\.r6_readme_status|governance\.r6_repo_check_batch_parity|docs\.r6_readme_loopback_wording|docs\.r6_engines_determinism_scope|docs\.r6_spec215_soft_tempo|governance\.r6_style_band_sources|governance\.r6_fixture_manifest|governance\.r6_critique_stored_corpus|governance\.round5_journey_record_hygiene|cli\.r6_studio_core|cli\.r6_studio_deterministic|cli\.r6_studio_core_host_parity|governance\.r6_repo_check_helpers|governance\.r6_no_python_tooling)$"`
  passes (`governance.r6_holdout_sealed` runs in the lead's gate, which may read the holdout hashes).

## Assumptions

- The predecessors that own these folders (MG-649, MG-650, MG-658, MG-659, MG-661, MG-662, MG-672) have passed; their
  checks are the behaviour to preserve.
- The batch R6-277 job protocol (`tests/repo_check/drivers/r6-277-jobs.cmake`) is the accepted way for a repository
  check to obtain program output.
- `governance.r6_critique_stored_corpus` keeps running Python (the experiment pipeline exception), now from the corpus
  test folder.
- Offline only, zero outbound connections, 0 USD.
