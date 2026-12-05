# Feature Specification: Retire the round 3-5 migration audits and the R1/R2 frozen-history checks

**Feature Branch**: `feat/mg-867-retire-migration-audits`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-867 (R6-291): Retire the round 3-5 migration audits and the R1/R2 frozen-history checks. Frozen-history checks are retired with their last results kept as evidence; governance.round6_migration keeps its name and verdict in C++."

## Clarifications

### Session 2026-12-05

- Q: Are the historical records changed? → A: No: specs, the ledger, evidence folders and docs/lab records that name these checks stay as they are; only live code, CMake and tests stop referencing them.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Last verdicts of the retired checks are kept as evidence (Priority: P1)

A maintainer or agent who later asks "did the Round 3 migration audit (or the final reconciliation, the evidence map,
the research backlog, the round-1 benchmark audit) still pass when it was retired?" finds one record page,
`docs/lab/engineering/rounds/round6/retired-checks.md`, that lists every retired CTest name with its last verdict, exit
code, the sha256 of its stored output, the commit it ran on and the blob hash of the script it ran, and finds the
stored outputs under `.autonomy/evidence/MG-867/retired/` matching those hashes.

**Why this priority**: retiring without a record would lose the historical result; the owner decision ("Yes, retire
them", 2026-12-04) is conditional on keeping the last results.

**Independent Test**: CTest `governance.r6_retired_checks_recorded` reads the record page and the stored outputs and
passes only when every retired name has a complete row whose output hash matches.

**Acceptance Scenarios**:

1. **Given** the record page and the stored outputs, **When** `governance.r6_retired_checks_recorded` runs, **Then** it
   passes and reports 17 retired test names from 7 scripts, each with verdict, exit code, output sha256, commit and
   script blob hash.
2. **Given** a record page with one retired name's row removed, **When** the check runs, **Then** it fails naming the
   missing record ("a retired check has no recorded result").
3. **Given** a stored output whose bytes no longer match the recorded sha256, **When** the check runs, **Then** it fails
   naming that output.
4. **Given** a row with an empty or malformed commit, blob hash or exit code, **When** the check runs, **Then** it fails
   naming the row.

---

### User Story 2 - The retired checks and their references are gone (Priority: P1)

A maintainer running the test suite no longer runs the seven retired scripts (round3/4/5 migration audits, round-1
benchmark audit, round-2 evidence map, round-2 research backlog, final reconciliation); `ctest -N` lists exactly the
base commit's names minus the 17 retired names plus the one new record check; no live file outside `docs/lab/`,
`specs/` and `.autonomy/` names a deleted script or a retired test name.

**Why this priority**: a remaining reference is either a broken caller or a stale claim.

**Independent Test**: `governance.r6_retired_checks_recorded` scans the tracked files outside the three historical
folders for the retired script names and test names; the recorded `ctest -N` list diff shows exactly the retired names.

**Acceptance Scenarios**:

1. **Given** the feature's tree, **When** the record check scans tracked files outside `docs/lab/`, `specs/` and
   `.autonomy/`, **Then** it finds no retired script name and no retired test name.
2. **Given** a planted live file that names a retired script (for example a CMake line or a Python import), **When**
   the check runs, **Then** it fails naming that file and line ("a remaining check still references a retired one").
3. **Given** a planted reference only under `docs/lab/`, `specs/` or `.autonomy/`, **When** the check runs, **Then** it
   passes (historical records stay as they are).
4. **Given** the base commit's `ctest -N` list and the feature's list, **When** they are compared, **Then** the removed
   names are exactly the 17 retired names and the only added name is `governance.r6_retired_checks_recorded`; no other
   live test name disappears ("a live check is removed").
5. **Given** the remaining ledger tools (ledger extend and amend suites, release readiness, the handoff checks, the
   reconcile side-effect guard, the Round 6 amendment sequence), **When** the Release suite runs, **Then** they pass
   without the deleted scripts.

---

### User Story 3 - The Round 6 migration audit keeps its name and verdict (Priority: P1)

The Round 6 migration audit is still needed while Round 6 runs. A maintainer runs `governance.round6_migration` and
gets the same verdict as before: the Round 5 archive, the six plan documents, the Round 6 plan against the research
proposal, the id map and freeze reference, the append and amendment manifests, the ledger state and the Round 6 path
rules are audited, now by the `mg_repo_check round6-migration` subcommand, with the former Python negative cases run as
the subcommand's self-test.

**Why this priority**: removing the Round 5 audit must not remove the live Round 6 guard.

**Independent Test**: `governance.round6_migration` runs the live audit and every planted case; its parity with the old
script on the current tree and on each planted case is recorded before the old script is deleted.

**Acceptance Scenarios**:

1. **Given** the current repository, **When** `governance.round6_migration` runs, **Then** it prints
   `round6 migration: OK (amended)` and every planted case is detected, exit 0.
2. **Given** a planted defect (archive drift, a missing or duplicated Round 6 id, an active entry or index row drift, a
   stale Round 6 plan, an id map duplicate, gap or reorder, a freeze sha mismatch, a manifest header, state, note or
   identity drift, a wrong ledger state, a baseline digest mismatch, a tampered historical record, an amendment block,
   pair or manifest drift, a retired or misplaced path), **When** the self-test runs, **Then** each case reports the
   same problem lines the old script reported (exit 1 in the audit), and the accepted cases (CRLF checkouts, progress,
   batch drift, retired-path rule text) pass.
3. **Given** an unreadable ledger path or an unavailable Round 5 plan revision, **When** the subcommand runs, **Then** it
   exits 2 with the reason.
4. **Given** the parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every recorded case has
   equal old and new verdicts (exit code, defect count, defect digest) and the replaced files no longer exist.

### Edge Cases

- A retired script whose last run fails or prints a non-OK verdict: its verdict is recorded as observed (never
  re-run to change it).
- A stored output containing a user home path: the path is redacted to `%USERPROFILE%` before hashing and committing.
- The final reconciliation report files under `docs/lab/engineering/release/` stay as the last written records; they
  are no longer regenerated.
- Release readiness used constants of the final reconciliation script: it keeps the same values without importing it,
  and its committed report stays byte-identical.
- The Round 6 audit's validator step no longer runs the retired Round 5 audit; it still runs the ledger validator.
- The test-name snapshot used by the per-area test-list check drops the retired names only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before any deletion, each of the 17 retired CTest names (benchmark.round1_audit,
  benchmark.round1_audit_unit, governance.evidence_map, governance.evidence_map_negative, governance.final_reconcile,
  governance.final_reconcile_negative, governance.final_reconcile_round3_negative,
  governance.final_reconcile_round4_negative, governance.final_reconcile_round5_negative, governance.research_backlog,
  governance.research_backlog_negative, governance.round3_migration, governance.round3_migration_negative,
  governance.round4_migration, governance.round4_migration_negative, governance.round5_migration,
  governance.round5_migration_negative) MUST be run once on the feature's base commit with its registered command, and
  its output stored under `.autonomy/evidence/MG-867/retired/`.
- **FR-002**: `docs/lab/engineering/rounds/round6/retired-checks.md` MUST list, per retired CTest name: the script it
  ran, the verdict (pass or fail as CTest would judge it), the exit code, the sha256 of the stored output, the stored
  output path, the base commit and the blob hash of the script.
- **FR-003**: In one commit, the seven retired scripts, their harnesses under `tests/scripts/` and their CTest
  registrations MUST be deleted, and every reference to them MUST be removed from the remaining checks, CMake files and
  scripts; whatever the remaining tools still need MUST keep working (moved into the remaining tool or mg_ledger /
  mg_repo_check).
- **FR-004**: The Round 6 migration audit MUST be ported to the `mg_repo_check round6-migration` subcommand with the
  same inputs (overridable paths), the same audit rules, problem lines and exit codes (0 OK, 1 problems, 2 unreadable
  input or unavailable git revision), registered under the unchanged CTest name `governance.round6_migration`, which
  runs the live audit and the self-test cases of the former Python harness.
- **FR-005**: Before the old Round 6 audit and its harness are deleted, both MUST run on the current tree and on every
  planted case, and both verdicts (exit code and defect lines) MUST be recorded in `.autonomy/evidence/MG-867/parity.md`
  and summarized in `tests/repo_check/parity/r6-291.json`.
- **FR-006**: A new CTest `governance.r6_retired_checks_recorded` MUST fail when a retired name has no complete record,
  when a stored output's hash differs, or when a tracked file outside `docs/lab/`, `specs/` and `.autonomy/` names a
  retired script (its file stem as a whole word, e.g. `final_reconcile`) or a retired test name (the full name as a
  whole word); it MUST have a planted self-test of these failures.
- **FR-007**: `ctest --preset windows-msvc-release -N` MUST differ from the base commit by exactly the 17 retired names
  (removed) and `governance.r6_retired_checks_recorded` (added); the lists and their diff MUST be recorded as `.autonomy/evidence/MG-867/ctest-names-before.txt`,
  `ctest-names-after.txt` and `ctest-names.diff`.
- **FR-010**: The evidence MUST also hold the named-test run log, the full Release ctest log after the final merge of
  main, the count check and a summary with command, exit code, log sha256 and revision for each.
- **FR-008**: Historical records (specs, the ledger, evidence folders and docs/lab records that name these checks) MUST
  stay unchanged.
- **FR-009**: The feature MUST stay offline (zero outbound connections, 0 USD), add no Qt dependency and no product
  source change; the new code follows the portable rule (standard C++20 plus CMake and CTest, no Windows-only headers
  or calls, no `cmd` or `powershell` in new code or its CMake).

### Key Entities

- **Retired check record**: one row per retired CTest name: name, script, verdict, exit code, output sha256, output
  path, commit, script blob hash.
- **Parity record**: per check and case, old and new exit code, defect count and defect digest.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 17 of 17 retired CTest names have a complete record whose stored output matches its sha256.
- **SC-002**: 0 references to the 7 deleted scripts or the 17 retired test names in tracked files outside `docs/lab/`,
  `specs/` and `.autonomy/`.
- **SC-003**: The test name list differs from the base commit by exactly 17 removed and 1 added name.
- **SC-004**: `governance.round6_migration` passes with the verdict `OK (amended)` on the current tree, and 100% of the
  recorded parity cases have equal old and new verdicts.
- **SC-005**: The three named tests (`governance.r6_retired_checks_recorded`, `governance.round6_migration`,
  `governance.r6_repo_check_batch_parity`) and the full Release suite pass.

## Assumptions

- The owner decision of 2026-12-04 ("Yes, retire them") covers exactly the seven scripts and the 17 CTest names that
  run them or their harnesses; tests that merely also exercised a retired script (ledger extend suites, the reconcile
  side-effect guard, the Round 6 amendment sequence) are live and keep their names with the retired parts removed.
- The retired-path record page lives in engineering-owned `docs/lab/engineering/`; research-owned docs/lab files that
  name the deleted scripts are not edited and are listed in the final report.
- The final reconciliation and its generated report stop being regenerated after the merge; the lead's ledger helper
  is told which commands to stop running.
