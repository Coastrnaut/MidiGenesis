# Privacy Requirements Checklist: Realising a score to MIDI never contacts a provider (MG-1294)

**Purpose**: Unit tests for the privacy and offline-egress requirements of the spec and plan
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is every kind of provider contact the probe counts listed (transport attempts, host lookups, network objects, connections)? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK002 - Is the measured window (the one realise operation) defined precisely enough that unrelated work cannot fall inside it? [Clarity, Spec §FR-003, Key Entities]
- [x] CHK003 - Are both realise inputs (MGL score and workspace song) required to pass? [Coverage, Spec §US1]
- [x] CHK004 - Is "playable" defined with checkable properties? [Clarity, Spec Clarifications]

## Planted Failures

- [x] CHK005 - Is a planted route that sends exactly one request required to fail, with the moved counter named? [Completeness, Spec §FR-004, §US2]
- [x] CHK006 - Is a planted attempt refused by the policy before connecting also required to fail? [Coverage, Spec §US2 scenario 2]

## Credentials and Consent

- [x] CHK007 - Is it stated that only a fake key is used and that it never appears in output or written files? [Completeness, Spec §FR-006]
- [x] CHK008 - Is it stated that nothing is written to the person's real key store or consent store? [Completeness, Spec §FR-009]
- [x] CHK009 - Is the provider set-up (key, consent, reachable stand-in) specified as the worst case for an accidental send? [Clarity, Spec Clarifications]

## Offline and No-Live-Call Rules

- [x] CHK010 - Is the rule that nothing leaves 127.0.0.1 and no real model is reached stated, including MG_NO_LIVE_CALLS? [Completeness, Spec §FR-005]
- [x] CHK011 - Is it stated that the stand-in never counts as a real model? [Consistency, Spec §FR-005]

## Scope and Compatibility

- [x] CHK012 - Are the routes not checked (Qt-free CLI, studio core host, MCP, album/package export, studio window) named with the reason? [Scope, Spec Clarifications, Plan GUI note]
- [x] CHK013 - Is it stated that the realise command's behaviour, output and bytes do not change and older workspaces realise as before? [Consistency, Spec §FR-007]
- [x] CHK014 - Is the determinism requirement (two runs byte-identical) measurable? [Measurability, Spec §SC-003]
- [x] CHK015 - Is the CTest name fixed and does it match the ledger's acceptance text? [Traceability, Spec §FR-008]
- [x] CHK016 - Is serial execution required because the counters are process-wide? [Edge Case, Spec Edge Cases, Plan Testing]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
