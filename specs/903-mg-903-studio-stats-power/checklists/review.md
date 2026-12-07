# Review Checklist: `studio stats power` (MG-903)

**Purpose**: Requirements-quality review before implement: numeric parity, simulation draws, entry text parsing,
input validation, catalog/envelope, condition 9 real captures, error handling, evidence
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item (not that code is done). Evaluated by the
slot-5 agent at the reviewer's request (autonomous run); items that failed were fixed in spec.md first.

## Numeric parity

- [x] CHK001 Is the stats.py oracle function named for every form and every design test? [Completeness, Spec FR-002, FR-004]
- [x] CHK002 Is "equal" defined as exact (bit for bit, same JSON types) for the parity test, with the reference-case tolerance kept separate? [Clarity, Spec FR-006, FR-007, SC-002]
- [x] CHK003 Is the JSON shape of stats.py functions that return a bare number defined? [Clarity, Spec FR-004]
- [x] CHK004 Are None, NaN and infinities mapped to JSON explicitly (type_m infinite, spearman halfwidth NaN)? [Clarity, Spec US2, Edge Cases]
- [x] CHK005 Is the parity case set enumerated (reference cases, every design test, every entry with searches off, two with searches on)? [Coverage, Spec FR-008]

## Simulation draws

- [x] CHK006 Is the random generator of the simulated tests specified (the random.Random port, gauss as CPython 3.12)? [Completeness, Spec FR-006]
- [x] CHK007 Are the search replications and seed rule (search_reps = max(1000, reps // 5), same seed) specified? [Clarity, Spec Clarifications, FR-005]
- [x] CHK008 Is behaviour without a Wilcoxon critical value specified (power 0, draws still taken)? [Edge Case, Spec Edge Cases]

## Entry text parsing

- [x] CHK009 Is the entry section and field reading rule specified (## Exx section, field pattern, CRLF as LF)? [Completeness, Spec FR-003]
- [x] CHK010 Are the accepted entry id forms and the echoed id defined? [Clarity, Spec FR-003, Clarifications]
- [x] CHK011 Are the text normalization rules (whitespace collapse, ASCII-only case folding) and their limits stated? [Assumption, Spec Edge Cases, Assumptions]
- [x] CHK012 Are all size_entry outcomes covered (precision-only with and without half-width, census, no n, default alpha, cluster size, McNemar without rates, no d)? [Coverage, Spec Edge Cases, US1]

## Input validation

- [x] CHK013 Is the closed params set listed with types, ranges and which form each belongs to? [Completeness, Spec FR-001, FR-004]
- [x] CHK014 Are design arguments a test does not take refused, and are reps/seed limited to simulated designs? [Consistency, Spec FR-004, FR-009]
- [x] CHK015 Are the search rules per test consistent between FR-005 and the Clarifications (McNemar mde null, others refused)? [Consistency, Spec FR-005, Clarifications]

## Catalog and envelope

- [x] CHK016 Are catalog presence on both hosts, schemas, side effect, exit codes, executed examples and regenerated artifacts required? [Completeness, Spec FR-011]
- [x] CHK017 Are the result schema name and top-level keys defined for each form? [Clarity, Spec Key Entities]
- [x] CHK018 Is the overrides rule stated for reps and seed? [Consistency, Spec FR-010]

## Condition 9 real captures

- [x] CHK019 Does the spec require every result-schema key to appear in a committed real capture? [Completeness, Spec FR-011]

## Error handling

- [x] CHK020 Are exit and diagnostic codes given for each refusal class and for the stats.py overflow? [Completeness, Spec FR-009, Edge Cases]
- [x] CHK021 Are the refusal messages for bad and missing entry ids given verbatim? [Clarity, Spec US3, FR-009]

## Non-functional, evidence and scope

- [x] CHK022 Is the performance target quantified (one entry with searches under 30 s)? [Measurability, Spec SC-003]
- [x] CHK023 Is the evidence named (ctest logs of the named tests, the equivalence log file)? [Completeness, Spec FR-013]
- [x] CHK024 Is it stated that stats.py and freeze.py stay unchanged and keep their bindings until MG-905? [Consistency, Spec FR-012]
- [x] CHK025 Are offline operation, Qt-free core and the no-registered-input rule stated? [Completeness, Spec FR-012, Assumptions]

## Notes

- Fixed before ticking: CHK003 (bare-number rows as {"value": x}), CHK014 (unknown design arguments refused; reps and
  seed only with simulated designs), CHK023 (evidence and equivalence log named, FR-013).
