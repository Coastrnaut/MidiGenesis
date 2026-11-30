# Structured Output Requirements Quality Checklist: MG-173 Structured outputs

**Purpose**: Reviewer-owned unit tests for the MG-173 requirements (semantic failure despite schema validity, provider subset, bounded parsing and repair, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Generated unchecked (autonomous run; depth Standard; audience: lead reviewer at gate).

## Requirement Completeness

- [x] CHK001 - Is the supported JSON-Schema subset enumerated keyword by keyword, including what happens to unknown keywords? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all semantic plan faults that must fail despite schema validity listed (at least the five fixtures) and tied to the existing plan validator? [Completeness, Spec §FR-005, §SC-001, Clarifications]
- [x] CHK003 - Are the provider-subset rules and numeric limits (24 optional, 16 union parameters) traced to the official page with access date? [Completeness, Spec §FR-002, research.md]
- [x] CHK004 - Is the published plan schema's required/optional field list documented? [Completeness, Spec §FR-008, research.md R5]

## Requirement Clarity

- [x] CHK005 - Are size, depth and node bounds stated with numbers and units? [Clarity, Spec §FR-004, data-model.md]
- [x] CHK006 - Is the repair turn content (excerpt length, reason text, final user turn) specified precisely? [Clarity, Clarifications]
- [x] CHK007 - Is "exactly one JSON value" for constrained replies distinguished clearly from "first JSON object" for unconstrained replies? [Clarity, Spec §FR-004]
- [x] CHK008 - Is the enum letter-case rule unambiguous for zero, one and several case-insensitive matches? [Clarity, Edge Cases, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the attempt default (2) consistent with the existing plan retry default and the bound on provider calls (SC-005)? [Consistency, Spec §FR-006, Assumptions]
- [x] CHK010 - Are the stop reasons treated as non-repairable consistent with MG-168's stop-reason handling? [Consistency, Spec §FR-007]
- [x] CHK011 - Is the offline-only fallback consistent with MG-167's "no silent remote fallback" rule? [Consistency, Spec §FR-010]

## Acceptance Criteria Quality

- [x] CHK012 - Can "invalid semantic plans fail even with schema-valid responses" be measured by counts (fixtures, returned plans, calls)? [Measurability, Spec §SC-001, §SC-005]
- [x] CHK013 - Is the wire-shape acceptance (output format in the request body) independent of the code under test (raw request bytes at a mock)? [Measurability, Spec §SC-006]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are provider transport failures (offline, consent, timeout) explicitly excluded from repair? [Coverage, Spec §FR-007, Edge Cases]
- [x] CHK015 - Are duplicate keys, invalid UTF-8 and out-of-range numbers addressed? [Edge Case, Spec Edge Cases]
- [x] CHK016 - Is behaviour for schemas used only locally (with range keywords) separated from wire schemas? [Coverage, Clarifications]

## Non-Functional (Security, Offline, Cost)

- [x] CHK017 - Is local refusal of unsupported schemas required before any provider call (no paid failing round trip)? [Cost, Spec §FR-002, §SC-003]
- [x] CHK018 - Is the requirement that the core module stays free of Qt and network stated? [Constraint, plan.md Constitution Check]
- [x] CHK019 - Is the bounded excerpt in repair turns justified against data minimisation? [Privacy, Spec Edge Cases]
- [x] CHK020 - Is provider output labelled nondeterministic wherever plans are recorded? [Honesty, Spec §FR-009]

## Dependencies, Evidence and Regression

- [x] CHK021 - Are historical plan APIs (`requestPlan`, `planWithFallback`, `planWithModelFallback`) declared unchanged with their tests in the gate? [Regression, plan.md Migration, Gate]
- [x] CHK022 - Is it stated that scripted providers are mocks and real model behaviour is MG-181? [Assumption, Spec Assumptions]
- [x] CHK023 - Is the threat register update (T02) tied to named tests? [Traceability, plan.md Summary]

## Notes

- Items are evaluated by the lead reviewer; `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the offline default with no built-in model id (a test scans src/ and include/), secure migration that never leaves key-like values in settings, the workspace-id pattern guarding header injection, schema-subset refusal before any provider call, unknown-tool refusal running no handler of that turn, and streaming off by default with no partial score commit; all tests use 127.0.0.1 mocks and fake keys, real provider validation stays MG-181.
