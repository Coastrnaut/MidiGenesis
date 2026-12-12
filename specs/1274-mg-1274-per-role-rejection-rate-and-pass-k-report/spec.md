# Feature Specification: Per-role rejection rate and pass^k report

**Feature Branch**: `feat/mg-1273-1281-evidence-arms` (group branch; ledger MG-1274)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "Per-role report of proposal rejection rate and pass^k success on fixed briefs and seeds. Source group PG-51 (research method; G-14; CX008-0123). Nearest: MG-794, MG-704."

## Background

Role experiments repeat the same brief and seed several times. Two numbers describe a role's reliability on those
repeats: how often its proposals are rejected, and pass^k, the chance that k independent repeats of the same task all
succeed (a strict reliability measure; it is not pass@k, the chance that at least one of k succeeds). Both must be per
role: pooling roles hides a weak role behind a strong one. Today no tool computes them from run records.

## Clarifications

### Session 2026-12-12

- Q: Do records of a task with fewer than k repeats count towards the role's rejection rate? → A: Yes: the rejection rate uses every record of the role; only pass^k and pass@k leave such tasks out (FR-005, US1 scenario 3).
- Q: Who decides what "success" means for a repeat? → A: The record producer: `success` is taken as given; the command does not re-derive it from other fields (Assumptions).
- Q: How are fractional values written? → A: As JSON numbers rounded to the nearest 6th decimal (halves away from zero) (so 1/3 is 0.333333), with null for undefined values; the expected fixture report is written with the same rule.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Per-role report from run records (Priority: P1)

A researcher has run records of role experiments (one record per role, brief, seed and repeat, with the number of
proposals made, how many were rejected and whether the repeat succeeded). They run `mg_evidence role-passk --records
FILE --k K` and get one row per role with the rejection rate, pass^k and, for contrast only, pass@k.

**Why this priority**: It is the deliverable.

**Independent Test**: CTest `evidence.r8_role_passk` on planted record files with hand-computed expected reports.

**Acceptance Scenarios**:

1. **Given** planted records for three roles at k = 3 (bass: one task 3/3 successes and one task 2/3; drums: one task
   with 4 repeats, 3 successes; critic: one task 3/3 with no proposals), **When** the report is computed, **Then** bass
   has pass^3 = 0.5 and pass@3 = 1.0, drums has pass^3 = 0.25 and pass@3 = 1.0, critic has pass^3 = 1.0 and a null
   rejection rate, and each role's rejection rate equals its rejected / proposals.
2. **Given** the same records, **When** a planted "pooled" or "any-of-k" computation is compared (planted failure), **Then**
   the expected report differs from it (pooled pass^3 or pass@3 in the pass^k field) and the test would fail on it.
3. **Given** a task with fewer than k repeats, **When** the report is computed, **Then** that task is counted in
   `tasks_excluded` and not in pass^k, while its records still count towards the rejection rate.

---

### User Story 2 - Offline and refusing bad input (Priority: P1)

The command runs from files only and refuses records it cannot use instead of guessing.

**Independent Test**: CTest `evidence.r8_role_passk_refusals`.

**Acceptance Scenarios**:

1. **Given** a record file with a line that is not a valid record (wrong schema, missing key, wrong type), a duplicate
   (role, brief, seed, repeat), a negative count or rejected > proposals, **When** the command runs, **Then** it exits 7
   with a refusal code naming the line, and writes no report.
2. **Given** missing `--records` or a `--k` below 1, **When** the command runs, **Then** it exits 2 (usage).
3. **Given** any input, **When** the command runs, **Then** it opens no network connection and calls no provider; the
   report states `provider_calls: 0`.

### Edge Cases

- A role with no task reaching k repeats: pass^k and pass@k are null, `tasks` is 0.
- A role with 0 proposals over all its records: rejection rate null (never 0).
- Repeats need not be numbered 1..n; only their count matters, duplicates are refused.
- An empty record file: a report with no roles (exit 0).
- Roles are listed in byte order of their ids; numbers are rounded to 6 decimals in the report (Clarifications).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command MUST read one JSON record per line with schema `mg.role_passk.record/1` and keys role (text),
  brief (text), seed (integer), repeat (integer), proposals (integer >= 0), rejected (integer, 0..proposals) and
  success (true/false). Any other key, or a missing one, makes the line invalid; blank lines are skipped.
- **FR-002**: A task MUST be the pair (brief, seed) within one role; roles MUST never be pooled.
- **FR-003**: For each task with n >= k repeats and c successes, the task's pass^k MUST be C(c,k) / C(n,k); the role's
  pass^k MUST be the mean over those tasks. Tasks with n < k MUST be counted as excluded.
- **FR-004**: The role's pass@k MUST be reported in a separate field as the mean over the same tasks of
  1 - C(n-c,k) / C(n,k), labelled as the any-of-k contrast.
- **FR-005**: The role's rejection rate MUST be the sum of rejected over the sum of proposals across all its records,
  and null when the sum of proposals is 0.
- **FR-006**: The report MUST use schema `mg.role_passk.report/1` with k, the record count, `provider_calls: 0` and one
  row per role (role, tasks, tasks_excluded, records, proposals, rejected, rejection_rate, pass_k, pass_at_k), written
  as canonical JSON to stdout or `--out FILE`.
- **FR-007**: Invalid input MUST be refused with exit 7 and a code (`role_passk.record_invalid`,
  `role_passk.duplicate`, `role_passk.count_invalid`) naming the 1-based line; usage errors exit 2; unreadable files
  exit 3.
- **FR-008**: The command MUST NOT contact any provider or network and MUST NOT read anything besides the named files.

### Key Entities

- **Record**: one repeat of one role on one brief and seed.
- **Task**: (role, brief, seed) with its n repeats and c successes.
- **Role row**: the per-role aggregate of FR-003..FR-005.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted fixture the report equals the hand-computed expected report byte for byte.
- **SC-002**: The fixture separates pass^k from pass@k (bass 0.5 vs 1.0) and per-role from pooled values.
- **SC-003**: Every planted invalid input is refused with exit 7 and the expected code; no report file is written.

## Assumptions

- Existing run records are converted to this record shape by the researcher (or a later adapter feature); this
  feature defines the shape and the computation, not converters for each experiment.
- The unbiased estimator C(c,k)/C(n,k) is used so tasks with more than k repeats contribute without discarding data;
  with n = k it is 1 only when all repeats succeed.
- No paid run is needed or made (ledger AC-2).
