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
