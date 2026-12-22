# Blend Requirements Quality Checklist: MG-2396

**Purpose**: Requirements quality for the blend coverage rules, the old route and the refusals
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that code is done. `/speckit-implement` reads
checklist state but does not change markers.

## Coverage rules

- [ ] CHK001 - Is "register collision" defined by reference to the existing metric's exact rule? [Clarity, Spec §Input terms, FR-001]
- [ ] CHK002 - Is it stated that a blend covers only its two tracks and only its bars? [Completeness, Spec §FR-003, US1-2, US1-3]
- [ ] CHK003 - Is track order in a declaration stated not to matter? [Clarity, Spec §US1-5]
- [ ] CHK004 - Is a declaration without bars defined (every bar)? [Completeness, Spec §US1-4]
- [ ] CHK005 - Is the bar a collision belongs to defined (later note start, 1-based, song meter)? [Clarity, Spec §Edge Cases, FR-002]
- [ ] CHK006 - Is overlap of two declarations for one pair resolved (first named)? [Edge Case, Spec §Edge Cases]
- [ ] CHK007 - Is the interval range of an allowed blend stated (any collision within 2 semitones)? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is finding order (bar, then pair track order) specified? [Clarity, Spec §FR-002]

## Old route

- [ ] CHK009 - Is behaviour with no declarations specified and tied to the metric's count? [Measurability, Spec §FR-004, SC-002]
- [ ] CHK010 - Is it stated the metric value is unchanged with declarations? [Completeness, Spec §FR-005, US2-2]
- [ ] CHK011 - Is it stated that MG-246 strategies are not changed? [Scope, Spec §Assumptions]

## Refusals and edges

- [ ] CHK012 - Are unknown, unpitched and ambiguous track names each refused with a named error? [Exception Flow, Spec §FR-006]
- [ ] CHK013 - Is a pair naming one track twice refused? [Exception Flow, Spec §FR-006]
- [ ] CHK014 - Is a bad bar range defined (start above end, below 1)? [Clarity, Spec §US3-2]
- [ ] CHK015 - Are drum tracks and songs with fewer than two pitched tracks covered? [Edge Case, Spec §Edge Cases]

## Output, planted faults, scope

- [ ] CHK016 - Are the schema literal, counts and both text line formats stated? [Completeness, Spec §FR-007]
- [ ] CHK017 - Are the three planted wrong diagnoses named? [Measurability, Spec §US3-1, FR-009]
- [ ] CHK018 - Is "read only" measurable (song byte-identical)? [Measurability, Spec §SC-004]
- [ ] CHK019 - Is the CLI wiring explicitly out of scope as a later split? [Scope, Spec §Assumptions]
- [ ] CHK020 - Is the declaration input shape stated? [Completeness, Spec §Clarifications, FR-006]
