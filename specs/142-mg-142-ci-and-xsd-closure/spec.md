# Feature Specification: MG-142 CI and XSD closure

**Feature Branch**: `main` (spec directory `142-mg-142-ci-and-xsd-closure`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-142 CI and XSD closure: inspect current GitHub Actions and the official MusicXML XSD rights; run CI and schema validation if permitted. Acceptance: actual workflow and XSD evidence or a precise external blocker; no fabricated pass; separate real-validation sub-gate for real CI and MusicXML validation."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Should CI move to the same Qt release as the developer machine instead of fixing the code for the older one? → A: No. Keep the runner on its pinned older Qt (6.8.3) as a compatibility floor and fix the code/tests to work on both; a version bump would hide portability problems.
- Q: Which run counts as evidence for this feature? → A: A successful run whose commit is the commit gated locally for MG-142 (or a descendant that only adds evidence files); earlier failing runs are kept as history in the evidence notes.
- Q: Does this feature download or vendor the MusicXML schema? → A: No. Schema validation stays blocked until the owner approves obtaining the official files; the sub-gate records the license and the exact files (musicxml.xsd and its imported xlink.xsd, xml.xsd).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Continuous integration that actually runs and passes (Priority: P1)

The owner has authorized pushing to GitHub, so every push runs the hosted Windows workflow. The owner
needs that workflow to pass on the hosted runner (not only on the developer machine) and needs the
real run recorded as evidence: run identifier, commit, conclusion and per-step results.

**Why this priority**: Round-1 MG-008 stayed blocked because CI had never run; a real green run closes that gap with external evidence.

**Independent Test**: Push a commit; the hosted workflow completes with a successful conclusion; the recorded evidence file names the run, its commit and every job step's result.

**Acceptance Scenarios**:

1. **Given** a push to the main branch, **When** the hosted workflow completes, **Then** its conclusion is success and every test in both configurations passes on the runner.
2. **Given** a completed run, **When** the evidence recorder is run, **Then** it writes the run identifier, commit, conclusion, step outcomes and a link, and fails if the run did not succeed or does not match the recorded commit.
3. **Given** a test that fails only on the runner, **When** the workflow runs, **Then** the failing test's output and per-function results are visible in the run log.

---

### User Story 2 - Runner-only failure explained and fixed (Priority: P1)

A test suite passes locally but fails on the runner, which uses an older Qt release than the
developer machine. The developer needs the exact failing function and cause, and a fix that keeps
the test meaningful on both Qt versions.

**Why this priority**: CI cannot be green until this is resolved; masking the failure would be a fabricated pass.

**Independent Test**: The diagnosis output names the failing test function; after the fix the same function passes on the runner and locally.

**Acceptance Scenarios**:

1. **Given** the diagnosis step, **When** the runner executes it, **Then** each test function's exit status is listed.
2. **Given** the fix, **When** both configurations run on the runner, **Then** the previously failing function passes without being skipped or weakened.

---

### User Story 3 - MusicXML schema validation status is explicit (Priority: P2)

The owner needs to know exactly why formal MusicXML schema validation has not run and what single
action unblocks it.

**Independent Test**: The ledger's real-validation sub-gate for this feature shows the schema part as blocked with the license name, the exact files needed and the owner action; no schema-validity claim appears anywhere.

**Acceptance Scenarios**:

1. **Given** no approval to obtain the official schema files, **When** the feature is recorded, **Then** the schema sub-gate is blocked with the precise owner action and no document claims schema validity.

### Edge Cases

- A run is still in progress or was cancelled: the recorder refuses to record it as evidence.
- The run's commit differs from the commit being gated: the recorder fails rather than attaching unrelated evidence.
- GitHub is unreachable from the developer machine: the recorder exits with an error; nothing is fabricated.
- The runner's Qt version lacks an API used by the product: the build must fail visibly (it did not; the failure is at run time).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The hosted workflow MUST build and test both configurations on every push to the main branch with no secrets.
- **FR-002**: Test failures on the runner MUST print their output, and a failing studio suite MUST be broken down per function in the log.
- **FR-003**: The cause of the runner-only studio failure MUST be identified and fixed without skipping or weakening the affected assertions.
- **FR-004**: A recorder MUST capture a completed run's identifier, commit, conclusion, step outcomes and URL into the evidence store, refusing in-progress, cancelled, failed or commit-mismatched runs. The record MUST include a SHA-256 of the raw run data it was built from.
- **FR-005**: The real-validation sub-gate MUST record CI as passed only with a recorded successful run, and MusicXML schema validation as blocked with the owner action until the owner approves obtaining the schema files.
- **FR-006**: The historical MG-008 and MG-102 records MUST remain unchanged.

### Key Entities

- **CI run evidence**: run id, commit, workflow, conclusion, steps[{name, conclusion}], URL, recorded time.
- **Schema validation sub-gate**: state, license, required files, owner action.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least one hosted run on the gated commit concludes successfully with 100% of tests passing in both configurations.
- **SC-002**: The recorder refuses 100% of tested invalid run states (in progress, failed, commit mismatch).
- **SC-003**: The schema sub-gate states the owner action in one sentence; 0 documents claim schema validity.
- **SC-004**: The baseline-integrity check still reports 136/136 historical records unchanged.

## Assumptions

- The owner's push authorization covers triggering hosted CI; no paid runners or secrets are used.
- Obtaining the MusicXML 4.0 XSD is an unapproved download until the owner approves it (license: W3C Community Final Specification Agreement); no download occurs in this feature.
