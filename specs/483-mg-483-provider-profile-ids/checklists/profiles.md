# Provider Profile Requirements Checklist: MG-483

**Purpose**: Unit tests for the requirements of nonsecret provider profiles (reviewer gate)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the lead judged the requirement-quality criterion satisfied. Defaults: standard depth, PR reviewer, with the focus on secrecy and import behaviour.

## Completeness and clarity

- [x] CHK001 Is the ID format specified precisely enough to test (prefix, length, alphabet)? [Clarity, Spec §FR-002]
- [x] CHK002 Are the inputs of the ID derivation, and their canonicalization, fully defined? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK003 Is "secret" defined (keys, tokens, e-mail addresses, paths, secret-like field names)? [Clarity, Spec §FR-003]
- [x] CHK004 Is the set of stored capabilities enumerated, with its source (user configuration, never a provider query)? [Completeness, Clarifications]
- [x] CHK005 Is the actionable message content for a missing profile specified (kind, origin, model, action)? [Clarity, Spec §FR-005]

## Consistency and coverage

- [x] CHK006 Is the account and workspace-id exclusion consistent with the "no e-mail" rule? [Consistency, Clarifications Q2]
- [x] CHK007 Are tampered and mismatched references covered as distinct from missing ones? [Coverage, Spec §FR-004]
- [x] CHK008 Is the offline profile's always-resolvable behaviour defined? [Coverage, Spec §FR-006]
- [x] CHK009 Are limits (registry size, label/model length) stated with numbers? [Measurability, Spec §Edge Cases]
- [x] CHK010 Is the change-of-model-gives-new-ID consequence stated, so users are not surprised? [Assumption]

## Persistence, privacy and evidence

- [x] CHK011 Is the settings location and versioning of the registry defined, and is the workspace deferral explicit? [Completeness, Spec §FR-007, Assumptions]
- [x] CHK012 Is the "settings file contains no key text" outcome measurable? [Measurability, Spec §SC-001]
- [x] CHK013 Is it stated that no network contact occurs in creating or resolving profiles? [Gap, Assumptions]
- [x] CHK014 Is the dependency divergence (MG-481 pending; MG-482 in branch) recorded? [Traceability]
- [x] CHK015 Are lock/revision, durability and keyboard impacts explicitly stated as none? [Gap, Assumptions]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; factory-only construction, consent/failover rules and profile/routing contracts cross-checked against the arch check and tests.
