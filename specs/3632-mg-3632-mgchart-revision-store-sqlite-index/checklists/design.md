# Design Artifacts Requirements Quality Checklist: MG-3632

**Purpose**: Requirements quality of the backfilled design artifacts (research.md, data-model.md,
contracts/revision-store.md, quickstart.md) against spec.md and amendment 001
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

## Requirement Completeness

- [x] CHK001 Are all store records (artifact, revision, trusted original, pointer, journal, lease, correction) documented with their write rule (once, atomic replace, append-only)? [Completeness, Spec FR-1, FR-3; Amendment 001 FR-13]
- [x] CHK002 Are the revision statuses and the failure reason documented, with what makes a revision verified? [Completeness, Spec FR-2]
- [x] CHK003 Does the contract list a refusal code for every failure the spec names (stale generation, stale parent, lease, evidence changed, unavailable, correction held, invalid, unverified)? [Completeness, Spec FR-3..FR-5, FR-11; Amendment 001]

## Requirement Clarity

- [x] CHK004 Is the order of the five durable boundaries stated exactly as FR-9 gives it? [Clarity, Spec FR-9]
- [x] CHK005 Is the recovery outcome at each boundary stated, including the no-prior-pointer fallback to the trusted original? [Clarity, Spec FR-9, FR-10]
- [x] CHK006 Is "stale" defined by generation, not bytes, with the rollback-to-same-bytes case named? [Clarity, Spec FR-4, Scenario 3]
- [x] CHK007 Is the transaction identity (title, expected parent, candidate, expected generation) stated? [Clarity, Spec FR-10]

## Requirement Consistency

- [x] CHK008 Is the index's own database file consistent with the divergence note and FR-8's MG-323 adapter wording? [Consistency, Spec FR-8, Divergence note]
- [x] CHK009 Is the correction record's "no lease, moves nothing" rule consistent with FR-11 (lease only for promotion and rollback)? [Consistency, Spec FR-11; Amendment 001 FR-14]
- [x] CHK010 Is the location of the core code (src/workspace in mg_core) consistent with T001's "src/core" wording, or the difference explained? [Consistency, tasks.md T001]

## Acceptance Criteria Quality

- [x] CHK011 Does the quickstart name a test for each success criterion SC-1..SC-6? [Traceability, Spec SC-1..SC-5; Amendment 001 SC-6]
- [x] CHK012 Is the installed-reference hashing stated as the measure for SC-5? [Measurability, Spec SC-5]

## Scenario and Edge Case Coverage

- [x] CHK013 Are the spec's edge cases (first selection, corrupt child receipt, retried verified transaction, quarantined or partial record, O-S-F lineage) each placed in an artifact? [Coverage, Spec Edge cases]
- [x] CHK014 Is the "index never decides a selection" boundary stated? [Coverage, Spec FR-1]
- [x] CHK015 Is it stated that the private step leaves the trusted pointer and the 9A allowance (in MG-3609 title memory) unchanged? [Coverage, Spec FR-6, SC-4]

## Non-Functional Requirements and Dependencies

- [x] CHK016 Are Qt-free core, offline and nothing-downloaded stated? [Non-functional, Spec FR-8]
- [x] CHK017 Is the client-path rule of FR-7 addressed given that no CLI exists yet? [Coverage, Spec FR-7]
- [x] CHK018 Are the dependencies (MG-3629 lease, MG-3631, MG-3609, MG-3628 FR-4, F25 for the CLI) named? [Dependency, Spec Assumptions]

## Notes

- Review 2026-12-18 (slot-4): all 18 items met. CHK010 and CHK018 were fixed before ticking: research.md now
  explains that the core code is in src/workspace (mg_core, Qt-free) rather than src/core, and names every dependency.

- `/speckit-implement` reads checklist state but does not modify markers.
