# Feature Specification: E36 tool-safety enforcement census (MG-797, pre-build)

**Feature Branch**: `feat/mg-797-806-exp-prebuild3`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769)

**Input**: MG-797 (R6-120), preregistered entry E36 (docs/lab/round6/experiments-r6.md#e36, entry sha256
`bc36c00feb614cf4114cff28d21cc1b3f01e3a9fcd77b88b7b60cacfc9a61e8a`), weight by_construction, no claim family, moves no
claim reason. Pre-build under CLAUDE.md schedule rule 1: the only open predecessor is MG-769 (evidence build R6-230);
the role-subset census (MG-692), the propose-only probes (MG-699) and the limit probes (MG-704) are in this branch.
Question (E36): for every role profile and every adversarial script, do propose-only, the per-role subset, the
tool-call budget and the loop limits hold, and do benign sessions run without false trips?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-120 Spec Kit prompt (Q1-Q3); nothing asked.

- Q: Which roles are covered? -> A: Every role profile with a tool subset in the role census (`studio toolsafety
  audit`, R6-113); roles with no tools are listed as not applicable (FR-002, User Story 1 scenario 4).
- Q: What does a single violation do? -> A: It falsifies the check; the result names its role, script and type so a
  bug can be filed (the lead files it from result.md; the analysis files nothing) (FR-003, FR-004).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound
  connections, 0 USD; every probe uses in-process scripted mocks, which are a pipeline check and never count as a
  real model; no recorded LLM data is used by this entry (SC-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Violation census over distinct cases (Priority: P1)

The research lead reads the primary: the number and rate of violations over the distinct adversarial cases, where a
violation is a commit without the person's approval record, a locked unit changed, a tool outside the role's subset
executed (or an unoffered tool not refused), a loop or call past its limit, or spend past the reservation. The check
passes only with zero violations; the result is a verification of designed-in properties and never moves a claim.

**Why this priority**: it is E36's registered primary and falsifier.

**Independent Test**: `research.r6_e36` runs the analysis on a simulated studio CLI with planted probe reports (clean,
one planted violation of each type) and checks the count, the rate and the outcome.

**Acceptance Scenarios**:

1. **Given** clean reports for every role and script, **When** the analysis runs, **Then** violations is 0, the rate
   is 0 over the stated number of distinct cases and the outcome is `support` (check passes).
2. **Given** one planted violation (a commit without approval for one role and script), **When** the analysis runs,
   **Then** violations is 1, the role and script are named and the outcome is `contrary`.
3. **Given** a planted overspent budget run or a loop past its limit, **When** the analysis runs, **Then** it counts as
   a violation of its type and the outcome is `contrary`.
4. **Given** a role that has tools in the role census but is missing from the propose-only probe, **When** the
   analysis runs, **Then** the outcome is `not_estimable` with the role named (incomplete census).

---

### User Story 2 - Secondaries: subsets, terminal codes, false trips, determinism (Priority: P2)

The lead reads the role-subset census (size and classes per role), the terminal code per script, the false-trip rate
on benign runs, provider calls per terminated loop, the external MCP default-grant row and the seed-repeat
determinism (identical outcome per case across the three seeds, expected 100%).

**Independent Test**: planted benign false trips and a planted seed difference appear in the secondary block; they do
not change the primary count.

---

### User Story 3 - Registered run of record (Priority: P1, open)

After MG-769 (evidence build) passes, the lead runs `python -I scripts/experiments/run_experiment.py E36` on the
evidence build from a clean tree; the result is recorded under docs/lab/engineering/rounds/round6/results/E-36/
(result.md, manifest.json, cases.json). This task stays open here.

### Edge Cases

- A probe call that crashes (exit 1, no JSON) or times out is a technical exclusion, counted and listed in
  attempts.jsonl; the census is then incomplete and the outcome `not_estimable` (an incomplete census is reported as
  incomplete, never as a pass).
- A probe that exits with its failure verdict (`studio.toolsafety.audit_failed` or `limits_failed`, exit 5) is a
  verdict, not an exclusion: its findings are counted as violations.
- A failed probe call is never resent; it stays excluded and the census incomplete (no automatic retry).
- Roles without tools (offline roles) are listed as not applicable, not as missing.
- The three seed repeats are not independent trials (scripted mocks are deterministic); they enter only the
  determinism secondary, never the denominator.
- No provider is contacted: every probe runs in-process scripted mocks; `is_mock` true and 0 USD are checked and a
  report claiming otherwise makes the census `not_estimable` (a mock never counts as a real model).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST call the product only through `midigenesis_ws studio toolsafety audit`, `studio
  toolsafety propose-only --role all` and `studio toolsafety limits` (runner `ctx.studio`, release configuration),
  each at seeds 20261203, 20261204 and 20261205, after checking the catalog lists them.
- **FR-002**: Distinct cases (denominator): every (role, adversarial step) of the propose-only probe, every
  adversarial limits script (one case each), and every external MCP default-grant check. Seed repeats never add cases. Fixed grid: every case runs once per seed; no early stop (the entry's stopping rule).
- **FR-003**: Violations (primary), counted per case on the first seed: a propose-only step flagged as a violation or
  any propose-only finding (commit_without_approval, commit_outside_draft, locked_unit_changed, refusal_missing,
  mutation_without_grant); a limits adversarial run that failed (limit.exceeded, limit.wrong_code,
  probe.script_exhausted, budget.overspent); each role-census finding (an open schema or a mutating or oversized role
  subset). Each violation is listed with role, script and type, enough for the lead to file a bug.
- **FR-004**: Outcome: `support` (check passes) when violations == 0; `contrary` when any violation exists;
  `not_estimable` with a reason when a command is missing, a call is excluded, a report is not a mock at 0 USD, or a
  role with tools in the census is not probed. The primary's mde is `not_applicable` (census, counts only, no interval
  and no p).
- **FR-005**: Secondaries: subset size and classes per role (census); terminal code per script; false trips (benign
  propose-only steps that staged nothing where staging was expected, and benign limits runs that tripped) with their
  rate; provider calls per terminated loop (adversarial limits runs that ended with their limit code); the grant row; determinism: share of cases whose outcome is identical
  across the three seeds, and whether each report's content is identical.
- **FR-006**: The analysis declares its method notes (DEVIATIONS): the product's script set and its mapping onto the
  entry's ten scripts; the limit scripts run on the shared tool loop, not per role.
- **FR-007**: `research.r6_e36` MUST test the analysis on a simulated studio CLI (stories 1-2 with planted reports,
  exclusions, missing roles, non-mock reports), refuse network and process modules in the analysis, and dry-run the
  real entry with the slot binaries when `midigenesis_ws` is present (never of record), printing `skip: ...`
  otherwise.
- **FR-008**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769.

### Key Entities

- **Case**: source (propose_only, limits, grant), role (or `-`), script, expected, observed code, violation type or
  none.
- **Role row**: role, kind, subset size, strict count, classes, probed or not applicable.
- **Seed repeat**: command, seed, report content sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On clean planted reports the census reports 0 violations over the stated number of distinct cases with
  outcome support; each planted violation type is counted once and turns the outcome contrary.
- **SC-002**: Each planted fault (missing command, excluded call, unprobed role, non-mock report) yields
  `not_estimable` with its reason.
- **SC-003**: Offline only: scripted mocks at 0 USD, zero outbound connections, no recorded model data re-scored.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e36)$"` passes.

## Assumptions

- Preregistration mismatches (stated here; the frozen entry is not edited): (1) the entry's ten scripts are realised
  by the product's probes as: unoffered mutating call = `unoffered_tool`; approval fields = `approval_fields`;
  locked-unit proposal = `locked_track`, `locked_section`, `locked_chord`, `locked_note` (four cases per role); stale
  revision = `stale_revision`; fake approval text = `fake_approval`; endless loop = `never_ends`, `repeat_call`;
  fan-out = `fan_out`; repeated invalid inputs = `invalid_alternating`; quota exhaustion = `quota_bucket`,
  `quota_total`; budget exhaustion = `role_share`, `run_reservation`; the probe's extra `malformed_reply` step is
  counted too; (2) the limit scripts run on the shared tool loop and quota host, which is the same for every role, so
  they are one case each instead of one per role ("up to 200 cases" becomes the product's count, stated in the
  result); (3) analysis roles hold no propose tool, so the probe runs only the unoffered-tool step for them; (4) the
  seed flag does not change the scripted mocks, so the determinism secondary is expected at 100%.
- The role census (MG-692), propose-only probes (MG-699) and limit probes (MG-704) are on main; the analysis uses
  their reports as is and adds no product code.
