# Review Checklist: MG-1367 offline silence, timing text, key-check audit, egress events

**Purpose**: Requirements quality for privacy, offline behaviour and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness

- [ ] CHK001 Are all offline states the walk must cover listed by name? [Completeness, Spec Assumptions, FR-001]
- [ ] CHK002 Are the fields of a key-check audit entry and of an egress event defined? [Completeness, Spec Key Entities]
- [ ] CHK003 Is the substitute for an operating-system packet capture stated, with its limit? [Gap, Spec Assumptions]

## Clarity

- [ ] CHK004 Is "timing text" defined by exact words and matching rule? [Clarity, Spec FR-002]
- [ ] CHK005 Is "no polling gap" turned into a measurable rule (events per network object, sequence without gaps)? [Clarity, Spec FR-004, SC-004]

## Consistency and Conflicts

- [ ] CHK006 Is the conflict with MG-1371 (remaining budget per turn) stated with a default and a ruling path? [Conflict, Spec Clarifications]
- [ ] CHK007 Is the overlap with the provider-key group (R7-G018) recorded? [Dependency, Spec Assumptions]
- [ ] CHK008 Is AC-5 stated as existing, with the record and test that cover it? [Scope, Spec "What already exists"]

## Privacy and Safety

- [ ] CHK009 Is it stated that the key never appears in an audit entry or event? [Privacy, Spec US3, FR-003]
- [ ] CHK010 Is it stated which parts of an address an egress event keeps (no user info, path or query)? [Privacy, Gap]
- [ ] CHK011 Is the case of audit retention 0 defined? [Edge Case, Spec US3 scenario 2]
- [ ] CHK012 Are tests limited to scripted testers, loopback stand-ins and the offline provider? [Safety, Spec FR-007]

## Replay

- [ ] CHK013 Is it stated that stored audits and call-identity logs read unchanged? [Replay, Spec FR-006]
