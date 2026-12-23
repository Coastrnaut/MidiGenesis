# Feature Specification: Sealing guards for method minimums and varied fields (MG-1876, AC-3 and AC-4)

**Feature Branch**: `feat/r7-g049-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1876 (source CAP-0350, actor researcher, artifact MGL plan and diagnostics). The ledger row has four
acceptance criteria. This feature builds AC-3 and AC-4, the two guards that act when an experiment is sealed (frozen).
AC-1 (inclusion rules 1-4 per brief) and AC-2 (plan-conformance ablation) each stand alone and are proposed as a split
(see Scope); the whole row is estimated over 3 hours (decision 322).

- AC-3: "The minimum is read from each method's recorded validation (for example min_clusters in the stats validation
  record), never typed into the check. Sealing is refused when the planned n or cluster count is below it, naming the
  method. A method with no recorded minimum is reported as having no validated minimum, not passed."
- AC-4: "The varied-field list is read from the sealed registration's design, not set in the check. The check fails
  when any other request field differs, and also when two registered arms are identical, as E31's B and C were by
  construction. Hashes cover the request payload, never credentials."

## Clarifications

### Session 2026-12-22

Autonomous run: each question was answered with the recommended option and recorded as a reversible lead decision.

- Q: Which refusal codes and exit status do the new guards use? → A: The freeze's own refusal (exit 7, no lock written) with new codes that are not reused anywhere: `op.freeze.design` (unreadable or ill-typed design), `op.freeze.method_not_validated`, `op.freeze.method_minimum`, `op.freeze.unregistered_difference`, `op.freeze.identical_arms`, `op.freeze.credential`.
- Q: Which planned number does each recorded minimum compare against? → A: `min_clusters` against the design's `clusters`, `min_n` against its `planned_n`; a minimum whose planned number is missing refuses with `op.freeze.method_minimum` ("... not stated").
- Q: How are request fields named and compared? → A: By dotted path of object keys (`provider.tier`); an array is compared whole at its path; a varied field covers its path and everything below it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A design below a method's validated minimum cannot be sealed (Priority: P1)

A researcher seals an experiment whose design plans 8 clusters for a cluster bootstrap. The method's validation record
says it is validated only from 12 clusters. Today the freeze accepts it and the problem shows only after the run.

**Why this priority**: an experiment sealed below its method's minimum wastes the run and cannot support its claim.

**Independent Test**: freeze a scaffolded experiment with a design naming the cluster bootstrap at 8 and at 12 clusters.

**Acceptance Scenarios**:

1. **Given** a design naming `cluster_bootstrap_ci` with 8 clusters, **When** the experiment is frozen, **Then** the
   freeze is refused, names the method and both numbers (8 below 12), and writes no lock.
2. **Given** the same design with 12 clusters, **When** frozen, **Then** it is sealed and the lock lists the method as
   meeting its minimum.
3. **Given** a design naming a validated method with no recorded minimum (for example `wilson_ci`), **When** frozen,
   **Then** the lock reports it as "no validated minimum" (not passed) and the freeze is not refused for it.
4. **Given** a design naming a method that is not in the validation record, **When** frozen, **Then** the freeze is
   refused, naming the method as not validated.

### User Story 2 - Arms differ only in the registered varied fields (Priority: P1)

A researcher registers arms whose requests should differ only in the fields the design says it varies (for example
the provider tier). Two arms that are identical, or that differ in an unregistered field, make the comparison
meaningless; E31's arms B and C were identical by construction.

**Why this priority**: an unregistered difference or a duplicated arm silently breaks the experiment.

**Independent Test**: freeze designs with arms that differ only in varied fields, in another field, and not at all.

**Acceptance Scenarios**:

1. **Given** arms whose requests differ only in fields listed in the design's varied fields, **When** frozen, **Then**
   the experiment is sealed and the lock records each arm's request hash.
2. **Given** two arms whose requests differ in a field not listed, **When** frozen, **Then** the freeze is refused,
   naming the field and the two arms.
3. **Given** two arms with identical requests, **When** frozen, **Then** the freeze is refused, naming the two arms.
4. **Given** a request with a credential field (an API key, token, password or authorization header), **When** frozen,
   **Then** the freeze is refused and the credential value never enters a hash, the lock or the message.

### Edge Cases

- An experiment without a design file freezes exactly as today (the lock has no new keys).
- A design file that is not valid JSON, or whose fields have the wrong type, refuses the freeze with a named reason.
- A design with one arm passes the arm checks (nothing to compare) but still runs the method checks.
- Planned n and clusters are both optional; a method minimum whose planned number is missing refuses the freeze
  (`op.freeze.method_minimum`, "clusters not stated").
- After sealing, an edited design file is refused by the runner like the other sealed files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the experiment folder has a design file, the freeze MUST read the methods, the planned n, the planned
  cluster count, the varied fields and the arms from it; nothing about them is typed into the check.
- **FR-002**: Each method's minimum MUST be read from the methods validation record (`min_clusters`, `min_n` when
  present); the freeze MUST refuse when the planned count is below it, naming the method, the planned and the minimum
  value; a method with no recorded minimum is reported "no validated minimum" in the lock; a method missing or not
  validated in the record refuses the freeze.
- **FR-003**: The freeze MUST refuse when two arms' requests differ in a field not in the varied fields, naming the
  field (a dotted path) and both arms, and when two arms' requests are identical, naming both arms.
- **FR-004**: The lock MUST record the design file's hash, each arm's request hash and the method verdicts; request
  hashes cover the request payload only.
- **FR-005**: A request carrying a credential field (api_key, apikey, token, password, secret, authorization, case
  ignored, at any depth) MUST refuse the freeze without echoing the value.
- **FR-006**: Without a design file the freeze and its lock MUST be unchanged.
- **FR-007**: The runner MUST refuse a sealed experiment whose design file changed after sealing (freeze_mismatch).
- **FR-008**: Test `governance.r6_experiment_design_guards` MUST exist, pass and catch its planted faults (one per refusal
  above).

### Key Entities

- **Design file** (`design.json` in the experiment folder): methods (list of method ids), planned_n, clusters,
  varied_fields (list of dotted request paths), arms (list of {id, request}).
- **Method verdict**: method, minimum kind and value (or none), planned value, verdict (meets | no_validated_minimum).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted designs below a recorded minimum, with an unregistered difference, with identical arms or
  with a credential field are refused with the named reason, and no lock is written.
- **SC-002**: A design that meets every rule seals, and its lock names every method's verdict and every arm's hash.
- **SC-003**: Experiments without a design file seal byte-identically to today (0 changed locks).

## Scope

- Built: AC-3 and AC-4 as sealing guards of the experiment freeze.
- Proposed split (each stands alone, not built here): AC-1 inclusion rules 1-4 per brief at its own seed with a per-brief
  log and final-build drop rule (needs the REV-14 brief pipeline); AC-2 plan-conformance ablation on mocked or recorded
  role outputs (its capped real-model arm needs an owner spend decision).

## Assumptions

- The methods validation record is the one the evidence runner already reads (`scripts/experiments/validated_methods.json`).
- The freeze is the experiment's seal (MG-752 `op freeze`); offline, no provider call, no spend.
