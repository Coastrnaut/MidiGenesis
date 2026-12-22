# Review Checklist: MG-1368 cache the stable song context

**Purpose**: Requirements quality for caching marks, records and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness and Clarity

- [ ] CHK001 Is "stable song context" defined as a specific turn, with who declares it? [Clarity, Spec FR-001, FR-003, Clarifications]
- [ ] CHK002 Is "changing tail" defined (which turns may never carry a marker)? [Clarity, Spec FR-002]
- [ ] CHK003 Are the recorded cache settings listed field by field? [Completeness, Spec FR-004, Key Entities]

## Consistency

- [ ] CHK004 Are the new marks consistent with MG-1330's system and tool marks and the provider's breakpoint limit? [Consistency, Spec "What already exists", Edge Cases]
- [ ] CHK005 Is the local route's behaviour (no marker, no record) stated? [Consistency, Spec Edge Cases]

## Replay and Safety

- [ ] CHK006 Is it stated that caching-off bytes and hashes stay unchanged? [Replay, Spec FR-005, US1 scenario 2]
- [ ] CHK007 Is it stated that stored audits without the field read unchanged? [Replay, Spec US2 scenario 2]
- [ ] CHK008 Is the replayed tool conversation covered? [Replay, Spec Edge Cases]
- [ ] CHK009 Are tests limited to scripted providers with no spend? [Safety, Spec FR-006]
- [ ] CHK010 Is the fail mode (marker on the tail) given a planted case? [Acceptance, Spec US1 scenario 3, SC-003]
