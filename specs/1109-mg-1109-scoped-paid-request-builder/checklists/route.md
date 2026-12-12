# Requirements Quality Checklist: Scoped paid request builder (MG-1109)

**Purpose**: Unit tests for the requirements of MG-1109
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code exists.

## Request shape and template hashes

- [x] CHK001 Are the system turn's parts (shared constant, tail, no-imitation sentence) and its source named without copying the text? [Clarity, Spec FR-002]
- [x] CHK002 Are the user-turn members, canonical form and slots defined? [Completeness, Spec FR-003, FR-004, data model]
- [x] CHK003 Is the blanking rule for the template hash defined, including `hints` values only? [Clarity, Spec FR-004, research R4]
- [x] CHK004 Is the T_W = T_S minus `"scope":""` relation stated byte-exactly? [Measurability, Spec FR-005, US2]

## Pairing

- [x] CHK005 Is "built and stored once before any dispatch" defined, with the S-failure case? [Completeness, Spec FR-006, US3]
- [x] CHK006 Is the W pairing hash rule and its failure code defined? [Clarity, Spec FR-006, US2]
- [x] CHK007 Are the planted W changes that must fail enumerated? [Coverage, Spec US2]

## Locks and refusal code

- [x] CHK008 Is the typed refusal code's source (plan path, not MCP) and verbatim value stated? [Clarity, Spec FR-007, US4]
- [x] CHK009 Are the repair limit and the no-output scoring (P = 0/|L|, E = E_max) defined? [Completeness, Spec FR-007]
- [x] CHK010 Is the lock-refusal repair line's presence in T_S only stated? [Consistency, Spec FR-009, Clarifications]

## Lock-free copy

- [x] CHK011 Are the copy's lifetime and the never-promoted rule defined and testable? [Measurability, Spec FR-008, US3-4]
- [x] CHK012 Is scoring against the manifest's L (not the workspace table) stated for S-nolock and W? [Clarity, Spec FR-008]

## Safety

- [x] CHK013 Is zero transport defined by the three spy counters? [Measurability, Spec US5]
- [x] CHK014 Are consent, reserve, uncertain, mock-never-a-result and leak cases each stated with an outcome? [Completeness, Spec US5-3]
- [x] CHK015 Is the route's only entry point (`mg_real_run`) and the no-CTest rule stated? [Completeness, Spec FR-012]
- [x] CHK016 Are model, effort and size limits sourced and their refusals named? [Clarity, Clarifications, Edge Cases]
- [x] CHK017 Is "no silent switch" stated for a failed S cell? [Coverage, Spec Edge Cases]

## Bench route and held items

- [x] CHK018 Is "bench byte-unchanged" measurable (no diff, tests and goldens unchanged) with the reused pieces listed? [Measurability, Spec FR-011, SC-004]
- [x] CHK019 Are arm D, `declared_context`, T_D, `transaction` and the continuity oracle explicitly excluded? [Completeness, Spec FR-014]

## Dependencies and split

- [x] CHK020 Is the dependency line (with MG-1059 excluded) stated? [Dependency, Spec Assumptions]
- [x] CHK021 Is the rule-7 slice layout given with sizes and test mapping? [Completeness, Clarifications, plan Slices]
- [x] CHK022 Are the 13 tests traceable to study400 3.3? [Traceability, Spec FR-013, SC-001]

## Notes

- Fixes during review: mock-never-a-result outcome made precise (US5-3); dependency line and funding link added to
  Assumptions.
