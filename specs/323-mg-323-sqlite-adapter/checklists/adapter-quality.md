# SQLite Adapter Requirements Quality Checklist: MG-323 SQLite adapter

**Purpose**: Reviewer-owned unit tests for the adapter requirements (engine settings, prepared statements, foreign
keys, migrations, error mapping, thread affinity, Qt-free core, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied. Generated unchecked;
`/speckit-implement` reads but does not modify these markers.

## Requirement Completeness

- [x] CHK001 - Are all three durability settings and their read-back verification required, with a refusal code? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the minimum engine version stated with its reason (STRICT tables)? [Completeness, Spec §FR-003]
- [x] CHK003 - Are new-file migration, existing-file verification and newer-schema refusal all specified? [Completeness, Spec §FR-004]
- [x] CHK004 - Is every engine error class mapped to a typed code? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "prepared statements" stated operationally, including how it is enforced? [Clarity, Spec §FR-005, §Clarifications]
- [x] CHK006 - Is "foreign keys effective" distinguished from "declared" with an observable acceptance? [Clarity, Spec §US2]
- [x] CHK007 - Is the thread-affinity rule precise about which thread owns a store? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK008 - Is the adapter's transaction model consistent with the MG-322 storage port contract (one writer, rollback on drop)? [Consistency, Spec §FR-001, §FR-006]
- [x] CHK009 - Are the blob rules consistent with MG-321 (verified reads, byte-compared dedupe, 64 MiB bound)? [Consistency, Spec §FR-007]
- [x] CHK010 - Is the library placement consistent with ADR R3-0001 (separate from mg_qtsupport, no Qt Network)? [Consistency, Spec §FR-012]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-004 measurable by automated tests and an independent reader? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK012 - Are reopen/round-trip, read-only, busy and hostile-text scenarios each covered? [Coverage, Spec §US1..US4]
- [x] CHK013 - Is a failed migration (partial schema) addressed? [Coverage, Spec §Edge Cases]

## Edge Case Coverage

- [x] CHK014 - Are non-workspace files, symlinked paths, missing read-only files and newer schemas addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Are disk-full and permission errors specified even where they cannot be produced in tests, and is that limitation stated? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK016 - Is the Qt-free/network-free core requirement verifiable at build time? [NFR, Spec §FR-012, §SC-004]
- [x] CHK017 - Is it stated that process-kill and power-cut durability are not claimed by this feature? [NFR, plan.md Constitution VI]
- [x] CHK018 - Is the privacy rule for stored data and logs (no credentials, no personal paths) stated? [NFR, plan.md Constitution VII]
- [x] CHK019 - Is keyboard/UI accessibility explicitly out of scope (no UI)? [NFR, Gap]

## Dependencies & Assumptions

- [x] CHK020 - Is the dependency on Qt's bundled engine version, and its re-verification on Qt upgrades, documented? [Assumption, Spec §Assumptions]
- [x] CHK021 - Is the local-filesystem-only assumption documented with its source? [Assumption, Spec §Assumptions]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; compare-and-commit, verified pragmas, single writer, OS lock release and immutable read models cross-checked against the native tests.
