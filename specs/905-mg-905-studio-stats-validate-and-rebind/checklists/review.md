# Review Checklist: `studio stats validate` and the re-binding (MG-905)

**Purpose**: Requirements-quality review before implement: reference validation parity, coverage simulation, the
re-binding without a window, governance guards, catalog/envelope, evidence
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item (not that code is done). Evaluated by the
slot-5 agent at the reviewer's request (autonomous run); items that failed were fixed in spec.md first.

## Reference validation

- [x] CHK001 Is the set of ids (the 20 VALIDATED_METHODS, MG-721 plus the MG-714 additions) stated explicitly? [Completeness, Spec US1, Assumptions]
- [x] CHK002 Are the tolerances and the mass check named as stats.py's? [Clarity, Spec US1, FR-002]
- [x] CHK003 Are failure texts specified for expectation failures, exceptions, unreadable files, zero cases and wrong functions? [Coverage, Spec Edge Cases, Clarifications]
- [x] CHK004 Is the planted-failure scenario specified with its comparison to stats.py? [Measurability, Spec US1]

## Coverage simulation

- [x] CHK005 Is the simulation design (cells, replications, resamples, seed rule, generators) fully specified? [Completeness, Spec US2, FR-003]
- [x] CHK006 Is byte identity with the committed record the acceptance measure? [Measurability, Spec SC-002]
- [x] CHK007 Is thread-count independence and the 4-thread cap stated? [Edge Case, Spec Edge Cases]
- [x] CHK008 Is the time budget quantified and the test that runs it named? [Measurability, Spec SC-003, Clarifications]

## Re-binding

- [x] CHK009 Is the binding record shape (function, command, oracle) and the deviation entry shape defined? [Clarity, Spec FR-004, Clarifications]
- [x] CHK010 Is the no-window rule stated as a commit order with its preconditions? [Consistency, Spec FR-005, Clarifications]
- [x] CHK011 Are the guards after the switch defined (byte equality, ids, one deviation per id, oracle agreement)? [Completeness, Spec FR-006]
- [x] CHK012 Is the runner gate's behaviour before and after the switch required and evidenced on both commits? [Measurability, Spec FR-008, FR-013]
- [x] CHK013 Is the treatment of the power and multiverse functions (not ids) consistent between FR-004 and Assumptions? [Consistency, Spec FR-004, Assumptions]
- [x] CHK014 Is the change to test_validation.py bounded (oracle comparison kept, bytes moved)? [Scope, Spec FR-009]

## Coverage reporting

- [x] CHK015 Is the parity coverage report and its failure condition specified? [Completeness, Spec US4, FR-007]

## Catalog, envelope, errors

- [x] CHK016 Is the single catalog side effect consistent with writing only the named outputs? [Consistency, Spec FR-011]
- [x] CHK017 Are exit codes defined, including exit 0 with failed ids reported in the document? [Clarity, Spec FR-010]
- [x] CHK018 Are result keys defined and required in a real capture? [Completeness, Spec Key Entities, FR-011]
- [x] CHK019 Is the no-absolute-path rule reconciled with output paths in the result? [Consistency, Spec FR-012]

## Evidence and scope

- [x] CHK020 Is the evidence named (ctest logs, equivalence log with shas)? [Completeness, Spec FR-013]
- [x] CHK021 Is it stated that stats.py stays unchanged and what happens if its old validate is run by hand? [Assumption, Spec FR-012, Assumptions]
- [x] CHK022 Are the inputs limited to reference, synthetic and simulated data? [Assumption, Spec Assumptions]

## Notes

- Fixed before ticking: CHK012/CHK020 (FR-013 evidence with before/after shas), CHK013 (`notes.ported` in FR-004),
  CHK016 (side effect write limited to the named files), CHK019 (`written` lists file names only).
