# Requirements Review Checklist: mg_evidence tool skeleton (MG-906)

**Purpose**: Unit tests for the requirements of MG-906 (completeness, consistency, testability, offline and Qt-free rules, determinism, evidence)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it says nothing about implementation.

## Requirement Completeness

- [ ] CHK001 - Are all commands the skeleton ships (help, version, canon) named with their arguments? [Completeness, Spec §FR-003, FR-007]
- [ ] CHK002 - Is the exit-code table fully enumerated with the meaning of each code? [Completeness, Spec §FR-005]
- [ ] CHK003 - Are the shared helpers later features rely on (sha256 raw and LF, atomic write, process runs) listed? [Completeness, Spec §FR-008]
- [ ] CHK004 - Are the schema files to be added named with their location? [Completeness, Spec §FR-009, contracts/evidence-cli.md]
- [ ] CHK005 - Are both CTest names and what each one proves stated? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK006 - Is each canonical form defined by an exact byte rule (indent, separators, ASCII escapes, trailing LF)? [Clarity, Spec §FR-006, data-model.md]
- [ ] CHK007 - Is the Python float layout (repr) specified precisely enough to reproduce 1e-05, 1e+16 and 100000.0? [Clarity, research.md D2]
- [ ] CHK008 - Is "byte-identical on repeat" tied to a concrete command and comparison? [Clarity, Spec §SC-001, SC-002]
- [ ] CHK009 - Are error codes and their message channel (stderr line vs envelope) defined for each failure class? [Clarity, contracts/evidence-cli.md]

## Requirement Consistency

- [ ] CHK010 - Is the link rule consistent between the spec (FR-002), the plan's complexity table and research D3? [Consistency]
- [ ] CHK011 - Do the Clarifications (plain output, LF-only stdout, fixed version) agree with FR-004, FR-007 and FR-003 wording? [Consistency, Spec §Clarifications]
- [ ] CHK012 - Is the version string identical across spec, contract and data model? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 - Is every success criterion countable (commands listed, bytes differing, cases refused, tests passing)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK014 - Are expected values for canon given by hand-written files rather than by the tool itself? [Acceptance Criteria, Spec §US2]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are failure scenarios (unknown command, unknown option, missing file, not JSON, unknown form) each specified? [Coverage, Spec §Edge Cases]
- [ ] CHK016 - Are non-finite numbers, out-of-range integers, duplicate keys and lone surrogates addressed? [Edge Case, Spec §Edge Cases, Assumptions]

## Non-Functional Requirements

- [ ] CHK017 - Are the no-network and Qt-free rules stated with the mechanism that enforces them at configure time? [Security, Spec §FR-002, US3]
- [ ] CHK018 - Is the no-holdout custody rule stated for this tool and its tests? [Security, Spec §FR-011]
- [ ] CHK019 - Are clock, host and absolute path excluded from results with the environment-block exception stated? [Determinism, Spec §FR-012]
- [ ] CHK020 - Is portability (no Windows-only header or call in tools/evidence) stated so Linux builds need no change? [Portability, plan.md Technical Context]

## Dependencies and Assumptions

- [ ] CHK021 - Is the predecessor (MG-752) and the role of later features named? [Dependency, Spec §Input]
- [ ] CHK022 - Are the assumptions (sorted keys suffice; value range) justified against the outputs this group ports? [Assumption, research.md D1]
- [ ] CHK023 - Are the evidence logs named (test names, pass lines) where the feature's proof will be recorded? [Traceability, quickstart.md]
