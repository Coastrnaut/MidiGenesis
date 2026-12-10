# Ledger Integrity Requirements Quality Checklist: MG-1001

**Purpose**: Unit tests for the requirements of the roundtrip, stale-write, status accounting, later-id ordering and
audit-split behaviour
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Are the record kinds of the roundtrip fixture (pass, blocked, pending, amended, edges, evidence) all named? [Completeness, Spec §FR-001]
- [x] CHK002 Is the independent comparison defined as not using the ledger tool's own code? [Completeness, Spec §FR-001]
- [x] CHK003 Are both stale triggers (named hash, change between load and save) specified, with the message and exit code? [Completeness, Spec §FR-003]
- [x] CHK004 Is the behaviour for a malformed expected hash specified? [Gap, Edge Cases]
- [x] CHK005 Are the successor and retirement field rules (form, existence, self, empty reason) complete? [Completeness, Spec §FR-004]
- [x] CHK006 Are the report additions (table columns, summary rows, Round 6 row note text and its condition) fully specified? [Completeness, Spec §FR-006, §FR-007]
- [x] CHK007 Is the later-id ordering text form and every refusal (unknown, self, cycle, pass before) specified? [Completeness, Spec §FR-008, §FR-009]
- [x] CHK008 Are all three round8 split conditions stated with planted cases? [Completeness, Spec §FR-010]
- [x] CHK009 Are the evidence each test leaves and the test names stated? [Completeness, Spec §FR-012]

## Requirement Clarity and Consistency

- [x] CHK010 Is "newly passed" defined so a retired feature with an original pass is not refused retroactively? [Clarity, Spec §FR-005]
- [x] CHK011 Is the choice of MG-1001 (not MG-1004) for the later-id ordering item stated? [Clarity, Clarifications]
- [x] CHK012 Is the decision about the round7 block consistent between the clarifications and FR-007? [Consistency]
- [x] CHK013 Is the bind (start) exemption consistent with the lead's "refuse to start or record" wording and justified? [Consistency, Edge Cases, Assumptions]

## Acceptance Criteria Quality

- [x] CHK014 Are the success criteria countable (0 differences, 100% refusals, 17 ordering entries)? [Measurability, Spec §SC-001..SC-005]

## Non-Functional and Safety

- [x] CHK015 Is it stated that tests never write the repository ledger and use no network? [Safety, Spec §FR-012]
- [x] CHK016 Is it stated that unchanged ledgers keep byte-identical output and existing case sets stay green? [Non-Functional, Plan]
- [x] CHK017 Is it stated whether privacy, consent and no-resend rules are engaged (they are not)? [Gap]

## Dependencies and Assumptions

- [x] CHK018 Are the base revision, the known failures and the S2 write order stated? [Assumption]
