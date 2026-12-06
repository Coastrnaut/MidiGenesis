# Feature Specification: Clean-room rebuild check

**Feature Branch**: `feat/mg-795-820-provenance`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-795 (R6-080), theme T16 (Autonomous evidence pipeline), Round 6 autonomous evidence pipeline; kind build;
cost offline. Informs paper reasons C20-R1, C20-R4; moves no claim reason. Builds on MG-786's orchestrator, MG-789's
journal and MG-791's bundle (`scripts/experiments/evidence.py`).

## Divergence note

pre-built before MG-769; pass needs the frozen-build run after MG-769, in bulk through MG-786. Specify..implement ran
and the named tests pass on development fixtures (planted git roots, synthetic bundles and the slot's Release binaries,
never of record). The real clean-room run of record (a fresh checkout of the R6-230 evidence commit, built with the
committed presets, compared against the bundle of the pipeline run of record) is exercised by E26 (MG-825) and stays
the only open task.

## Why

A result is only independent of the machine state that produced it if a second, fresh checkout and build of the same
commit reproduce it byte for byte (Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045: independent rebuilds reach
bit-identical artefacts; Peng 2011, doi:10.1126/science.1213847: reproducibility as the minimum standard). The check
compares the content part of two evidence bundles (MG-791) and keeps environment differences (times, host, paths,
binary hashes) apart, so a mismatch always means the evidence itself changed.

**Who**: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.

## Definitions

- **Reference bundle**: an existing evidence bundle (MG-791 `bundle.zip`) of a pipeline run.
- **Candidate bundle**: the bundle of the pipeline run made in the clean room.
- **Clean room**: a fresh detached checkout of the given commit in its own folder under `out/cleanroom/`, a fresh build
  tree inside it and a fresh run folder; it shares no build or run output with the main checkout.
- **Content difference**: a content file (bundle part `content/`) present in only one bundle or whose bytes differ;
  reported with its path and the first differing byte offset (or `missing in candidate` / `missing in reference`).
- **Environment difference**: an environment file (bundle part `environment/`) that differs; reported with its path
  and, for JSON files, the dotted names of the fields that differ (for example
  `E-81/manifest.json: binary_sha256_informational`).
- **Verdict** (`outcome`): `identical` (equal content roots and no content difference), `content_differs` (at least one
  content difference), `invalid_bundle` (a bundle fails MG-791 `verify`), `cleanroom_failed` (a clean-room step such as
  checkout, configure, build or pipeline run failed; the step and its exit code are named).

## Clarifications

### Session 2026-12-06

- Q: Worktree or archive export? → A: Detached `git worktree add` under out/cleanroom/, removed with `git worktree remove` afterwards; no branch, commit or tag is created.
- Q: Same machine counts as clean room? → A: Yes for this check (fresh source tree, fresh build tree, fresh run directory); a second machine is an optional extension (not part of pass).
- Q: Build cost? → A: Release targets only, `-j 8` at below-normal priority; no Debug build.
- Q: Binary identity? → A: Not required: binary hashes are environment fields; making binaries reproducible (/Brepro, path mapping) is outside this block and would be a separate product feature.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two bundles are compared content-first (Priority: P1)

The lead compares a reference bundle with a candidate bundle and learns whether the evidence content is identical,
which content file differs first and where, and which environment fields differ.

**Why this priority**: the comparator is the judgement of the whole check; a comparator that calls differing bundles
identical makes every clean-room run meaningless.

**Independent Test**: `governance.r6_cleanroom_compare` compares synthetic bundle pairs built from the MG-791 fixture
run folder: identical, binary-hash-only change, environment-only change, and checks the report files and the golden
summary `tests/r6/pipeline/cleanroom/compare-golden.json`.

**Acceptance Scenarios**:

1. **Given** two bundles of the same run folder, **When** `evidence.py cleanroom --reference A --candidate B` runs,
   **Then** it exits 0 with outcome `identical`, equal content roots and no content difference.
2. **Given** two bundles whose run folders differ only in a binary hash recorded in a manifest
   (`binary_sha256_informational`), **When** they are compared, **Then** the outcome is `identical` and the environment
   difference names that manifest file and the field `binary_sha256_informational`.
3. **Given** two bundles whose run folders differ only in run log text and timestamps, **When** they are compared,
   **Then** the outcome is `identical` and each differing environment file is listed.
4. **Given** any comparison, **When** it finishes, **Then** `cleanroom-report.json` and `cleanroom-report.md` are
   written to the report folder, and the JSON equals the summary on stdout.

---

### User Story 2 - A planted content change is named (Priority: P1)

A single changed content byte, a removed content file or an added content file is reported with its file and, for a
changed byte, the first differing offset.

**Why this priority**: detection of a real difference is the reason for the check (the failure line of the plan).

**Independent Test**: `governance.r6_cleanroom_planted_diff` plants one changed content byte, one removed file, one
added file and an invalid bundle, and runs the full clean-room lifecycle on a planted git root.

**Acceptance Scenarios**:

1. **Given** a candidate whose run folder has one changed content byte, **When** compared, **Then** the outcome is
   `content_differs` and the report names that file and its first differing byte offset in the canonical content.
2. **Given** a candidate missing one content file, or with one extra content file, **When** compared, **Then** the
   outcome is `content_differs` naming that file as missing in candidate or missing in reference.
3. **Given** a bundle that fails MG-791 `verify` (an edited entry), **When** compared, **Then** the outcome is
   `invalid_bundle` naming the bundle and the mismatches; no identity is reported.
4. **Given** a committed planted git root and a reference bundle of a pipeline run there, **When**
   `evidence.py cleanroom --commit HEAD --reference REF --dev-bin DIR` runs, **Then** it checks the commit out into a
   fresh detached worktree under `out/cleanroom/`, runs the pipeline there into a new run folder, bundles and compares
   it (outcome `identical`), removes the worktree afterwards, and the main checkout's HEAD, branch list, worktree list
   and `git status --porcelain` are unchanged.
5. **Given** a commit that does not exist, **When** `cleanroom --commit` runs, **Then** the outcome is
   `cleanroom_failed` naming the checkout step, nothing is left under `out/cleanroom/` but the report, and the main
   checkout is unchanged.

---

### User Story 3 - The real clean-room rebuild (Priority: P2)

On the evidence commit, `evidence.py cleanroom --commit <sha> --reference <bundle>` configures the fresh checkout with
the committed presets, builds the Release targets the pipeline calls (8 jobs, below-normal priority), runs the whole
pipeline on that build, bundles and compares.

**Why this priority**: this is the check of record, but it needs the frozen evidence build; E26 (MG-825) runs it.

**Independent Test**: exercised by E26; this feature tests the same lifecycle with development binaries
(User Story 2, scenario 4).

**Acceptance Scenarios**:

1. **Given** the evidence commit and its reference bundle, **When** the clean-room command runs without `--dev-bin`,
   **Then** it configures with the committed configure preset, builds only the Release targets named in the evidence
   build record, runs the pipeline with those binaries as the evidence build, and reports the comparison.

### Edge Cases

- `--candidate` and `--commit` together, neither of them, or a missing `--reference`: usage error (exit 2).
- A reference or candidate path that does not exist or is not a zip: exit 3.
- A bundle without a valid manifest: exit 5 (MG-791 classes).
- A leftover clean-room folder from an interrupted earlier run: a new run always uses a new folder name; leftovers are
  never reused.
- The clean-room worktree is removed even when a step fails; if removal itself fails the report says so and names the
  folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `evidence.py cleanroom --reference BUNDLE --candidate BUNDLE [--report-dir DIR]` MUST compare two
  bundles without any checkout or build.
- **FR-002**: `evidence.py cleanroom --reference BUNDLE --commit SHA [--dev-bin DIR] [--report-dir DIR]` MUST create a
  fresh detached worktree of SHA under `out/cleanroom/`, configure and build the Release targets the pipeline calls with
  the committed presets (Release only, no Debug, 8 jobs, below-normal priority; skipped with `--dev-bin`, which marks the run as development,
  never of record), run the whole pipeline there into a new run folder, bundle it and compare it with the reference.
- **FR-003**: The comparison MUST verify both bundles first (MG-791 `verify`); a bundle that fails gives
  `invalid_bundle`.
- **FR-004**: The verdict MUST be `identical` only when the content roots are equal and every content file is
  byte-identical; otherwise `content_differs` with every differing content file listed with its path and either the
  first differing byte offset or the side it is missing from.
- **FR-005**: Environment differences MUST be listed file by file, with the differing field names for JSON files
  (dotted paths, sorted), and MUST never change the verdict.
- **FR-006**: The report MUST be written as `cleanroom-report.json` and `cleanroom-report.md` (default report folder
  `out/cleanroom/<run-id>-report/` under the root) and printed as JSON on stdout.
- **FR-007**: The clean-room run MUST create no commit, branch or tag; MUST remove its worktree afterwards (also after a
  failed step); and MUST leave the main checkout's HEAD, branch list, worktree list and `git status --porcelain`
  unchanged; the report records the before and after state and `main_checkout_unchanged`.
- **FR-008**: Exit codes MUST be the R6-061 classes only: 0 (verdict in `outcome`), 2 usage, 3 io, 5 validation; a
  failed clean-room step is the verdict `cleanroom_failed` (exit 0) naming the step and its exit code.
- **FR-009**: The check MUST be offline (no provider, no network, 0 USD), MUST never read `out/r6-holdout` and MUST put
  no credential and no absolute path in the report (paths relative to the root, bundles by file name).

### Key Entities

- **Clean-room report** (`midigenesis.r6.cleanroom_report.v1`): outcome, mode (`compare`, `dev`, `registered`),
  commit, reference and candidate content roots, content differences, environment differences, steps (name, exit code),
  worktree path (relative to the root), worktree removed, main checkout state before and after, unchanged flag.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of planted single content changes (changed byte, removed file, added file) are named with file and
  offset or side; 0 of them are reported as identical.
- **SC-002**: A binary-hash-only change is classified as environment in 1 of 1 planted pairs.
- **SC-003**: After a development clean-room run, 0 worktrees, branches or files are added to the main checkout.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_cleanroom_compare|governance\.r6_cleanroom_planted_diff)"`
  passes.

## Assumptions

- Same machine counts as a clean room for this check (fresh source, build and run folders); a second machine is an
  optional extension.
- Binary identity is not required: binary hashes are environment fields.
- The real run happens only on the evidence commit with its reference bundle (E26); development runs use `--dev-bin`.
