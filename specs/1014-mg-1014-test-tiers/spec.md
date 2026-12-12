# Feature Specification: Test tiers T0-T3 with full gate and extended presets (MG-1014)

**Feature Branch**: `round8/mg-1011-1014-buildci`

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1014 (Round 8 F27-D / F26, R8F26-AC05 full gate, R8F26-AC06 extended). Test tiers T0
fast, T1 gate, T2 extended, T3 release; paid is never a test. Mechanism only, no default membership change before X06
and the OD-R8-10/15 every-test audit: a label map gives every registered test exactly one primary tier (gate by
default, fail-safe); extended and release only from map entries that name a disposition; presets select tiers; a full
gate preset and an extended preset; membership manifests reconcile with the full default run. AC05: an unrelated
critical mutant is detected by the full gate although the targeted selection passes; no retry masking. AC06: an
unavailable extended check is recorded as not run with a follow-up, never counted as passed. No tier CI jobs until
tiers have members. Predecessor MG-1007. Planning note F27 §6, §9."

## Context

Today every registered test runs in every full test run, and agents pick ad hoc name patterns for their targeted
runs. Round 8 (planning note F27 §6, proposal P8) introduces named test tiers so agents, the batch gate and CI run a
named tier instead of hand-written patterns, and so slow historical comparisons can later move out of the ordinary gate.
Moving any test out of the gate is forbidden until X06 and the every-test audit (OD-R8-10, OD-R8-15). This feature
therefore delivers the tier mechanism with today's membership unchanged: the gate tier holds every test, and the
extended and release tiers are empty until audited dispositions name members.

| Tier | Label | Meaning | Members at delivery |
|---|---|---|---|
| T0 fast | `tier_fast` | quick edit-loop subset of the gate (governance/docs smoke and listed fast checks) | the listed subset; each also stays in T1 |
| T1 gate | `tier_gate` | everything the batch gate and CI must run; the default for any unlisted test | every registered test |
| T2 extended | `tier_extended` | historical parity, long campaigns, sanitizers; run when affected and at qualification | none |
| T3 release | `tier_release` | release-candidate checks (path-independent repro, packaging, manual-adjacent) | none |
| Paid | (none) | operator-only paid runs | never a registered test |

## Clarifications

### Session 2026-12-09

- Q: How is a "test that starts a paid run" recognised at configure time? → A: A registered test is refused when one of
  its command arguments is the paid-run subcommand name `real_validation`, or when it carries the label `paid`; the
  real tree has none today (reversible lead default; the paid entry points stay operator-only).
- Q: Which build families get tier presets in this feature? → A: The agent Ninja Release build and the Windows gate
  Release builds (VS and Ninja); Linux and macOS tier presets follow with the tier CI jobs after X06 (reversible
  default; FR-011 keeps CI unchanged).
- Q: Which tests form the initial fast tier? → A: Every `governance.*` and `docs.*` test (the agent smoke set) plus the
  `build.*` script checks; nothing else until MG-1036 selection (reversible default).
- Q: How is an unavailable extended check shown as "not run"? → A: It is registered as a disabled test whose name,
  reason and follow-up id are in its declaration; the test runner lists it under tests that did not run, and the
  manifest lists it with reason and follow-up id; it is never counted in passed (reversible default).
- Q: How is a pass that happened only on the rerun reported? → A: Through the gate's existing known-flaky reporting
  (the counted attempt failed, the uncounted retry passed); the planted check feeds a real tier run log to that same
  reporting and expects the test listed as flaky (the gate rule itself is unchanged).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every test has one tier and the gate still runs everything (Priority: P1)

A lead or agent configures the build and asks which tests are in which tier. Every registered test carries exactly one
primary tier; a test nobody listed falls into the gate tier. Running the full gate tier runs the same set of tests as
today's default full run.

**Why this priority**: The tier labels are the foundation for every later speed change; if they can silently drop a
test from the gate, the speed work would hide failures.

**Independent Test**: Configure the real tree, list the members of each tier preset and of the default full run, and
compare the lists.

**Acceptance Scenarios**:

1. **Given** the real tree configured with tests, **When** the members of the full gate tier are listed, **Then** they
   equal the members of the default full run (same names, same count) and the extended and release tiers are empty.
2. **Given** a planted test registered without any tier entry, **When** the tree is configured, **Then** that test is in
   the gate tier.
3. **Given** a planted tier entry that moves a test to the extended tier without a disposition reference, **When** the
   tree is configured, **Then** configuration stops with an error that names the test and the missing disposition.
4. **Given** a planted tier entry naming a test that is not registered, **When** the tree is configured, **Then**
   configuration stops with an error naming the stale entry.
5. **Given** a planted test labelled `paid`, **When** the tree is configured, **Then** configuration stops with an error
   stating that paid runs are never tests; a planted test whose command names `real_validation` fails the membership
   reconciliation the same way.

---

### User Story 2 - The full gate catches what a targeted run misses (Priority: P1, R8F26-AC05)

An agent runs only the fast tier for its change and it passes. A critical test in an unrelated area fails. The full
gate tier must still find that failure, and the gate's single rerun must not turn a deterministic failure into a pass.

**Why this priority**: The fast tier is a convenience; the full gate is the safety net. AC05 requires the net to hold.

**Independent Test**: A planted test project with a passing fast test and a failing unrelated critical test, run once
through the fast tier and once through the full gate tier with one rerun allowed.

**Acceptance Scenarios**:

1. **Given** the planted project, **When** the fast tier is run, **Then** it passes and does not run the unrelated test.
2. **Given** the planted project, **When** the full gate tier is run with one rerun allowed, **Then** the run fails and
   names the unrelated critical test.
3. **Given** a planted test that fails on the first attempt and passes on the rerun, **When** the full gate tier is
   run, **Then** the run reports that test as passed only on the rerun (flaky) rather than as a plain pass.

---

### User Story 3 - Unavailable extended checks are reported, never counted (Priority: P2, R8F26-AC06)

An extended check such as a sanitizer build cannot run on this host. It is registered as not run, with the reason and
the follow-up id, and every run of the extended tier shows it as not run. It never counts as passed.

**Why this priority**: Prevents invented coverage once the extended tier gets members.

**Independent Test**: A planted project declares one unavailable extended check; the extended tier run is examined.

**Acceptance Scenarios**:

1. **Given** an unavailable extended check declared with a reason and a follow-up id, **When** the extended tier is
   run, **Then** the check is reported as not run, its reason and follow-up id appear in the run output, and the passed
   count does not include it.
2. **Given** an unavailable extended check declared without a reason or without a follow-up id, **When** the tree is
   configured, **Then** configuration stops with an error naming the missing field.

---

### User Story 4 - Named tier presets for agents and the gate (Priority: P2)

An agent runs `fast`, the gate runs `gate`, a qualification run uses `extended`, a release candidate uses `release`,
each by preset name instead of a hand-written pattern.

**Why this priority**: Removes ad hoc regexes; enables MG-1036 (selection) and later relabels.

**Independent Test**: List each tier preset's members and check them against the tier labels.

**Acceptance Scenarios**:

1. **Given** the agent build, **When** each tier preset is listed, **Then** each lists exactly the tests labelled with
   its tier, and the gate preset equals the default full run.
2. **Given** the membership manifests written for each tier, **When** they are reconciled, **Then** every registered
   test appears in exactly one of gate, extended or release, and every fast test also appears in gate.

### Edge Cases

- A test carries an existing unrelated label (for example `governance`, `evidence`, `windows_only`, `bench`): tier
  labels are added beside it; existing labels are kept.
- A test is registered only on one platform (Windows-only registry): it gets its tier on that platform; the
  reconciliation runs per configuration.
- A tier entry names a test twice or in two tiers: configuration stops and names the duplicate.
- The fast list names a test that is not registered in this configuration (for example a Qt test in a Qt-off build):
  ignored for that configuration only when the entry is marked conditional; otherwise configuration stops (stale entry).
- Tests are registered late (after tests/, for example by the top-level file): the tier pass runs once at the end of
  configuring the whole tree, after every registration, so no test escapes it; the reconciliation confirms no test lacks
  a tier.
- A run of the extended tier with zero members: reported as "0 tests", which is the delivered state, not an error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every registered test MUST carry exactly one primary tier label among `tier_gate`, `tier_extended` and
  `tier_release`; a test not named by any tier entry MUST get `tier_gate` (fail-safe).
- **FR-002**: `tier_fast` MUST mark a subset of the gate: every `tier_fast` test MUST also carry `tier_gate`. At
  delivery `tier_fast` holds every test named `governance.*`, `docs.*` or `build.*` plus any fast tier entries.
- **FR-003**: A tier entry moving a test to `tier_extended` or `tier_release` MUST name a disposition reference (the
  audit row id under OD-R8-15); an entry without one MUST stop configuration with an error naming the test.
- **FR-004**: A tier entry naming an unregistered test, a duplicate entry, or a test placed in two primary tiers MUST
  stop configuration with an error naming the entry (an entry marked conditional for a configuration-specific test is
  skipped where that test is not registered).
- **FR-005**: A registered test with the label `paid` MUST stop configuration, and a registered test with a command
  argument `real_validation` MUST fail the membership reconciliation (FR-009); both errors name the test; paid runs are
  never tests.
- **FR-006**: At delivery the extended and release tiers MUST have no members, and the gate tier MUST equal the default
  full run in the agent Ninja Release configuration, the configuration the reconciliation check runs on (no
  membership change before X06 and the audit). Other configurations (core, Linux, macOS) are reconciled when their
  tier presets arrive after X06.
- **FR-007**: Test presets MUST exist for each tier (fast, gate, extended, release) on the agent Ninja Release build and
  on the Windows gate Release builds (VS and Ninja), selecting members by tier label; the gate preset is the "full gate"
  preset. Linux and macOS tier presets come with the tier CI jobs after X06.
- **FR-008**: An unavailable extended check MUST be declarable with a reason and a follow-up id; it MUST be registered as
  a disabled test so the test runner lists it among tests that did not run in every run that selects it, MUST never count as passed, and a declaration missing either field MUST stop
  configuration.
- **FR-009**: A membership manifest per tier preset (sorted test names, one per line, with a count) MUST be producible
  from the configured tree, and a reconciliation check MUST fail when a test is in no primary tier or in two, when a fast
  test is outside the gate, or when the gate differs from the default full run while extended and release are empty.
- **FR-010**: Planted-project checks MUST prove US2 (an unrelated deterministic failure is found by the gate tier although
  the fast tier passes; one rerun does not mask it; a rerun-only pass is reported as flaky) and US3.
- **FR-011**: No CI workflow gains tier jobs in this feature; CI keeps running its current full sets until tiers have
  members after X06.
- **FR-012**: The feature MUST NOT change Windows build outputs (no compile or link change) and MUST NOT read or write
  custody paths (out/r6-evidence, out/r6-holdout, the holdout backup, the freeze worktree).

### Key Entities

- **Tier entry**: test name, tier (fast, extended or release), disposition reference (required for extended and
  release), optional conditional marker.
- **Unavailable check declaration**: name, tier (extended), reason, follow-up id.
- **Membership manifest**: tier, configuration, sorted test names, count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the agent configuration, 100% of registered tests carry exactly one primary tier, and the gate tier list
  equals the default full run list (difference 0 names).
- **SC-002**: The extended and release tiers have 0 members at delivery.
- **SC-003**: Each of the 6 planted configure refusals (missing disposition, stale entry, duplicate entry, two primary
  tiers, `paid` label, incomplete unavailable declaration) stops configuration with an error naming the cause, and the
  planted `real_validation` command fails the membership reconciliation (7 of 7 refused).
- **SC-004**: The planted full-gate scenario finds the unrelated failure in 1 of 1 gate runs while the fast run passes,
  and the rerun-only pass is reported as flaky in 1 of 1 runs.
- **SC-005**: The planted unavailable extended check appears as not run (passed count unchanged) with its reason and
  follow-up id in 1 of 1 runs.
- **SC-006**: 0 compile or link changes in the Windows build (the build graph commands are unchanged).

## Assumptions

- MG-1007 (capability catalog) lands before implementation; the tier map is designed to take its rows later, and is
  delivered with only the fast subset and no extended or release members.
- The disposition reference is a free-form audit row id string (for example `R8-AUDIT-0123`); its existence is checked
  by the audit tooling (F24/F05), not by this feature.
- The initial fast subset is every `governance.*` and `docs.*` test plus the `build.*` script checks; choosing more fast
  members is later work (MG-1036 selection).
- The gate's existing single rerun and known-flaky reporting (cmake/gate.cmake) stay as they are; this feature proves
  they hold for tier runs and does not change them.
- Tier CI jobs and the sanitizer jobs (MG-1094) come after X06.
