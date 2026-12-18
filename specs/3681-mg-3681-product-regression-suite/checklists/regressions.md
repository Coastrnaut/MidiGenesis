# Requirements Quality Checklist: MG-3681

**Created**: 2026-12-17 | `[x]` means the reviewer judged the requirement text adequate.

- [x] CHK001 Does every acceptance case appear in the case table, with exactly one status? [Completeness, FR-001, contracts/cases.md]
- [x] CHK002 Are "guarded", "covered by", "blocked" and "gap" defined? [Clarity, contracts/cases.md]
- [x] CHK003 Are the forbidden labels for regression tests named exactly? [Clarity, FR-002]
- [x] CHK004 Is the join fix defined by an exact trigger (schema, `joined` or turns > 1, file location)? [Clarity, FR-003]
- [x] CHK005 Does each new case state its planted input and the product code it checks? [Measurability, plan.md Design]
- [x] CHK006 Is the MG-3678 split stated, with no duplicate guards? [Consistency, Clarifications]
- [x] CHK007 Are the blocked guards named with their owners and never faked? [Boundary, Clarifications]
- [x] CHK008 Is the fixture restriction (dev and planted only, no private replay) stated? [Privacy, FR-004]
- [x] CHK009 Can SC-003 (a revert makes the case fail) be checked? [Measurability, SC-003]
- [x] CHK010 Are the Python-only gaps listed with their current windows_only tests? [Completeness, contracts/cases.md]

## Backfill review (2026-12-18, research, data model, quickstart)

- [x] CHK011 Is the status vocabulary consistent between FR-001, the case table and the data model (gap and rule stated as recorded readings)? [Consistency, FR-001, data-model.md]
- [x] CHK012 Are the joined-reply output fields defined for both cases (first_pass, joined_reply absent when not joined)? [Clarity, FR-003, data-model.md]
- [x] CHK013 Is each lead ruling of the clarifications recorded with its decision and the rejected alternative? [Traceability, research.md R1-R4]
- [x] CHK014 Is the term-set deviation stated with its reason (the term set is fixed per dialect and weights)? [Clarity, research.md R5, contracts/cases.md]
- [x] CHK015 Can SC-001, SC-002 and SC-003 each be traced to a quickstart step? [Measurability, quickstart.md]
- [x] CHK016 Is the guarded-list file format defined (one name per line, comments, the forbidden labels)? [Completeness, data-model.md]

Notes: CHK011 was first unmet (the table used `gap` and `rule`, which FR-001 does not name); fixed in data-model.md.
