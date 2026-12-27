# Review Checklist: MG-1367 offline silence, timing text, key-check audit, egress events

**Purpose**: Requirements quality for privacy, offline behaviour and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness

- [x] CHK001 Are all offline states the walk must cover listed by name? [Completeness, Spec Assumptions, FR-001] - met by Assumptions (eight states named) and FR-001.
- [x] CHK002 Are the fields of a key-check audit entry and of an egress event defined? [Completeness, Spec Key Entities] - met by Key Entities (entry and event fields).
- [x] CHK003 Is the substitute for an operating-system packet capture stated, with its limit? [Gap, Spec Assumptions] - met by Assumptions (in-process counters + census; capture is a manual owner check).

## Clarity

- [x] CHK004 Is "timing text" defined by exact words and matching rule? [Clarity, Spec FR-002] - met by FR-002 (whole words elapsed/remaining/allowance, case-insensitive, program-built text).
- [x] CHK005 Is "no polling gap" turned into a measurable rule (events per network object, sequence without gaps)? [Clarity, Spec FR-004, SC-004] - met by FR-004 and SC-004 (one open + one end per network object, gap-free sequence, 5 ms connection).

## Consistency and Conflicts

- [x] CHK006 Is the conflict with MG-1371 (remaining budget per turn) stated with a default and a ruling path? [Conflict, Spec Clarifications] - met by Clarifications Q1 (default off, declared category exemption, owner ruling).
- [x] CHK007 Is the overlap with the provider-key group (R7-G018) recorded? [Dependency, Spec Assumptions] - met by Assumptions (R7-G018 overlap flagged for the lead).
- [x] CHK008 Is AC-5 stated as existing, with the record and test that cover it? [Scope, Spec "What already exists"] - met by "What already exists" (MG-1228, ai.call_identity).

## Privacy and Safety

- [x] CHK009 Is it stated that the key never appears in an audit entry or event? [Privacy, Spec US3, FR-003] - met by FR-003 ("no key") and US3 independent test (key text 0 times).
- [x] CHK010 Is it stated which parts of an address an egress event keeps (no user info, path or query)? [Privacy, Gap] - met after fix: Key Entities now states host and port only, no user info, path, query, headers or body.
- [x] CHK011 Is the case of audit retention 0 defined? [Edge Case, Spec US3 scenario 2] - met by US3 scenario 2 and Clarifications Q3.
- [x] CHK012 Are tests limited to scripted testers, loopback stand-ins and the offline provider? [Safety, Spec FR-007] - met by FR-007.

## Replay

- [x] CHK013 Is it stated that stored audits and call-identity logs read unchanged? [Replay, Spec FR-006] - met by FR-006.
