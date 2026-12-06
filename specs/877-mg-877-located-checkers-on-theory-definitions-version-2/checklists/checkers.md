# Requirements Quality Checklist: Located checkers on theory definitions version 2 (MG-877)

**Purpose**: Unit tests for the MG-877 requirements (version 2 readings, version 1 identity, seam code map, V13, pop
scope, oracle independence, evidence)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 - Is every "pending" change of the version 2 change log in scope (C5, C6, C7, C8, C11, C13) mapped to at least one FR? [Completeness, Spec §FR-002..FR-008]
- [x] CHK002 - Are all seven MG-877 disposition rows named and is their target disposition text specified? [Completeness, Spec §FR-013]
- [x] CHK003 - Are the twelve acceptance fixtures listed by id in one place consistent with the ledger acceptance? [Completeness, Spec §FR-010]
- [x] CHK004 - Is the report-level record of the definitions version and of preprocessing specified for both checkers? [Completeness, Spec §FR-008, §FR-009]
- [x] CHK005 - Are the evidence logs that prove the acceptance (test names, output line) named? [Gap]

## Requirement Clarity

- [x] CHK006 - Is "the note sounding at tc - 1" and the fallback of V8 item 2 stated without ambiguity about which note is checked? [Clarity, Spec §FR-002, §FR-003]
- [x] CHK007 - Is "at most one other note between" defined (which notes count, same-pitch re-strikes)? [Clarity, Spec §FR-003]
- [x] CHK008 - Is persistence (start and end of measurement, one beat in ticks) quantified? [Clarity, Spec §FR-004]
- [x] CHK009 - Is `sep/1` ranking defined for equal pitches and for line note ends? [Clarity, Spec §FR-006, Edge Cases]
- [x] CHK010 - Are the `pre/1` snap window, tie rule, minimum length and bridging thresholds given in ticks? [Clarity, Spec §FR-008]
- [x] CHK011 - Is "pop passage", "melody" and "C1" defined for passages and songs? [Clarity, Spec §FR-007, Clarifications]

## Requirement Consistency

- [x] CHK012 - Is the V6 requirement consistent with amendment A1.1 (one inverted onset lasting a beat is a finding)? [Consistency, Spec §FR-004]
- [x] CHK013 - Do the pop-scope severities in FR-007 agree with amendment A1.2 (melody leading-tone findings at `info`)? [Consistency, Spec §FR-007]
- [x] CHK014 - Is the split of `sep/1` between MG-877 (voice checkers) and MG-890 (cadence scope) stated consistently in spec, plan and research? [Consistency, Spec §Assumptions, Plan]
- [x] CHK015 - Does FR-012 (seam files untouched) agree with the cadence-side V13 requirement in FR-008? [Consistency, Spec §FR-008, §FR-012]

## Acceptance Criteria Quality

- [x] CHK016 - Is version 1 identity measurable (which inputs, byte-level comparison)? [Measurability, Spec §FR-001, §SC-003]
- [x] CHK017 - Is the oracle comparison rule (matching keys, severity on the acceptance list, which passages) stated? [Measurability, Spec §FR-010, §SC-002]
- [x] CHK018 - Does every user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are refusal scenarios (performed without `pre/1`, performed under version 1, version 2 rule under version 1, bad version) specified with error codes? [Coverage, Exception Flow, Spec §FR-008, Edge Cases]
- [x] CHK020 - Is behaviour specified when MG-887 later changes two labels and the reference? [Coverage, Spec §Assumptions]
- [x] CHK021 - Are the boundary cases of persistence (exactly 480 ticks) and of the resolution window (tc + 480 closed) covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Independence

- [x] CHK022 - Is the independence requirement (no reference path named in sources) and any known limitation of it stated honestly? [Assumption, Spec §FR-014]
- [x] CHK023 - Are offline / no-provider / Qt-free constraints stated (no network, no spend, no resend applies)? [Non-Functional, Spec §FR-015]
- [x] CHK024 - Is the no-peek rule (no seam, cadence or key measure on boundary-aware output of R6-004 songs or E17 variants) stated for this feature's tests? [Gap]
- [x] CHK025 - Are the predecessor dependencies (MG-742, MG-753, MG-874, MG-875, MG-885) and the freeze-path timing documented? [Dependency, Spec §Context]
