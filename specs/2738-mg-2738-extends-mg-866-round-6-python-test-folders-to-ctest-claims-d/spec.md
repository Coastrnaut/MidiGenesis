# Feature Specification: Retired negative harnesses keep their failure reasons (MG-2738)

**Feature Branch**: `feat/mg-1083-2739-python-retire`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-2738, extends the passed MG-866 (rule 8; source R8-465: R-IDEA-31974, R-IDEA-32068;
full-review AC-3 from R-IDEA-6008). AC-1: retirement and governance clauses beyond the MG-866 port, traced to their
neighbouring items. AC-2: final verdict and checksum preservation kept distinct from the tooling guard and the
test-folder parity. AC-3: property registration exists; coverage of every retired negative harness and its correct
failure reason is unresolved."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every retired negative harness is shown with its failure reason (Priority: P1)

A reviewer of MG-866's port (the Round 6 Python test folders moved to C++ checks) wants proof that each retired
Python check's negative cases still fail for the same reason in C++. `backlog.mg_2738.sc001_real_records_covered`
fails when an MG-866 check that replaced a harness records no negative case, or when a recorded negative case does not
record its failure reason (no defect line).

**Why this priority**: a negative test that fails for the wrong reason, or a port that lost all its negatives, passes
every existing check today.

**Independent Test**: the batch-parity self-test runs planted records; the real records pass.

**Acceptance Scenarios**:

1. **Given** the committed MG-866 records, **When** the check runs, **Then** it passes: 6 checks record negatives
   with reasons (claims-docs 23, style-band-sources 7, journey-record-hygiene 4 plus known-answers 2,
   holdout-sealed 41, fixture-manifest 23) and studio-cli is the named check whose retired harness planted none.
2. **Given** a planted MG-866 record whose check replaces a harness and has only a current-tree case, **When** the
   check runs, **Then** it fails with "replaces a harness but records no negative case".
3. **Given** a planted MG-866 negative case with exit 1, 0 defects and the empty digest, **When** the check runs,
   **Then** it fails with "negative case records no failure reason".
4. **Given** the same planted record under another feature id, **When** the check runs, **Then** the new rule does not
   apply (other batches are not in this feature's scope).

---

### User Story 2 - The neighbouring clauses are traced, not re-implemented (Priority: P2)

A reviewer finds in `trace.md` where the source's other clauses live: retirement of the Round 3-5 audits and R1/R2
history checks with last verdicts and checksums (MG-867, recorded in
docs/lab/engineering/rounds/round6/retired-checks.md), the tooling guards (MG-868 `governance.r6_tooling_portable`,
MG-869 `governance.r6_no_python_tooling`) and the test-folder parity (MG-866, batch-parity), each kept distinct.

**Independent Test**: every test named in trace.md is registered.

**Acceptance Scenarios**:

1. **Given** the three concerns of the source, **When** a reviewer reads trace.md, **Then** each clause names one
   owning feature and one registered test or committed record, and none is listed as new work here.

### Edge Cases

- `known-answers` is recorded under `selftest_only` with its own negatives; it is covered like the other checks.
- studio-cli: the retired `tests/cli/studio/core/studio_cli_check.py` (deleted at 5b7781f10) raised on a mismatch and
  planted no case; its C++ port's in-process self-test plants 6 invalid envelopes, each with its expected reason. It is
  the only named exception, with that evidence.
- Exit 2 (input error) counts as a recorded reason (the parity note records such cases as one `<input error>` line).

## Clarifications

### Session 2026-12-12

- Q: Should the rule apply to every porting batch's records or only to MG-866's? → A: only MG-866's (the feature extends MG-866; applying it everywhere would fail r6-276's performance-gate cases, a separate decision). Lead default, reversible.
- Q: Where does the named exception live? → A: in the check's own source, with its evidence text (no parity record edit), so a reader sees the reason next to the rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For parity records of MG-866, every check (of `checks` and of `selftest_only`) with a non-empty `replaces` list MUST have at least one case
  whose old exit is not 0, unless it is a named exception with its evidence.
- **FR-002**: For those records, every case whose old exit is not 0 MUST have exit 2, or at least 1 defect and a digest
  other than the empty-lines digest `e3b0c44298fc1c14`.
- **FR-003**: The batch-parity self-test MUST plant: a clean MG-866 record with a negative; a record without negatives;
  a negative
  without reason; an input-error (exit 2) negative, which passes; a `selftest_only` check without negatives; the record
  under another feature id (not subject).
- **FR-004**: `trace.md` MUST map AC-1 and AC-2 to the owning features and tests, keeping the three concerns apart.
- **FR-005**: No parity record changes, and no registration, CTest name or pass pattern that existed on 2026-12-12 changes. Two
  registrations are added for this feature (tests/repo_check/batches/mg-2738.cmake): `backlog.mg_2738.ac01_negative_needs_a_reason`
  and `backlog.mg_2738.sc001_real_records_covered`. (Corrected 2026-12-30: the first text ruled out every new registration.)
  The named exception lives in the check's own source (`noNegativeHarness()`, tools/repo_check/checks/batch_parity.cpp:57), so it
  needs no change to a record or a registration. `governance.r6_repo_check_batch_parity` was retired on 2026-12-15 by Phase 2
  (cf1b87619f), not by this feature.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: the real tree passes: 7 of 7 MG-866 checks covered (6 by recorded negatives, 1 named exception).
  Test: `backlog.mg_2738.sc001_real_records_covered` (`mg_repo_check batch-parity --negatives`).
- **SC-002**: 3 of 3 planted failures refused with their message; the clean, input-error and other-feature records pass.
- **SC-003**: AC-1..AC-3 traced in trace.md.

## Assumptions

- Counts read from tests/repo_check/parity/mg-866-{claims,runs,seal}.json on 2026-12-12.
- The scope stays MG-866's records (rule 8 extension); 35 other records hold no negatives and r6-276 holds exit-1
  cases with 0 defects (performance-gate verdict lines); widening the rule is a separate decision.
