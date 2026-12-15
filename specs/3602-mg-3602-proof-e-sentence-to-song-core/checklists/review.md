# Review Checklist: Proof E requirements quality

**Purpose**: Unit tests for the proof E requirements (consent and preview, open sends, one backend, person-only apply,
offline fallback, brief fields and comparison, tests over captured replies)
**Created**: 2026-12-15
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/proof-e.md](../contracts/proof-e.md)

`[x]` means the reviewer found the requirement-quality criterion met; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 - Are preview and consent required before every kind of send (interpreter, writer, repair)? [Spec FR-004, FR-007, FR-009]
- [x] CHK002 - Is the content of "call cost" defined (calls, outbound bytes, guard state, backend; estimate apart from actual)? [Spec Clarifications]
- [x] CHK003 - Are all Brief v1 fields of steer d40c4f92a section 2 listed, with their grouping into Band, Feel, Form, Sound? [Spec FR-002, data-model]
- [x] CHK004 - Is the durable record of each send defined (written before and after the send, where it lives)? [Spec FR-012, research R7]
- [x] CHK005 - Are the fields of the brief comparison enumerated, including what is not checked (tuning)? [Spec FR-014, Clarifications]
- [x] CHK006 - Is what "locks" means for a new song defined? [Spec FR-002, FR-014]
- [x] CHK007 - Is the outcome defined when errors remain after the repair loop? [Spec FR-009]

## Requirement Clarity

- [x] CHK008 - Is the interpreter reply form specified precisely enough to refuse anything else (`mg.brief/1`, one object, size limit)? [Spec Clarifications, FR-004]
- [x] CHK009 - Is "one backend per run" unambiguous about who may change it and what a change starts? [Spec FR-017]
- [x] CHK010 - Is "person-only apply" tied to one path (MG-3589 Create Apply) and to the main line only? [Spec FR-012, plan R1]
- [x] CHK011 - Is the offline stand-in (no industrial engine preset) stated rather than hidden? [research R4, Spec Clarifications]
- [x] CHK012 - Are the two proof sentences named, so "the two proof sentences" in SC-001 is measurable? [Spec Assumptions]

## Requirement Consistency

- [x] CHK013 - Do FR-012 and SC-004 agree on what Cancel leaves (draft-branch records, no main version)? [Spec FR-012, SC-004, US3]
- [x] CHK014 - Is the open-send rule the same for brief, write and repair sends? [Spec FR-010, research R7]
- [x] CHK015 - Is MG-3589's exclusion of the brief cited and is the Create request reused without changing MG-3589 requests? [Spec Input, research R2]
- [x] CHK016 - Is proof E kept separate from proof B's historical requests in both spec and plan? [Spec Context, research R2]

## Acceptance Criteria Quality

- [x] CHK017 - Are success criteria countable (calls per path, 0 unconsented sends, 0 resends, 0 unshown mismatches)? [Spec SC-001..SC-005]
- [x] CHK018 - Does every user story have an independent test over captured replies? [Spec US1..US3]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are exception flows covered: invalid brief reply, oversize reply, uncertain or cancelled send, declined repair, fragment reply, route-limit overflow? [Spec Edge Cases]
- [x] CHK020 - Is the stale case covered (brief edited after preview; main moved before Apply)? [Spec Edge Cases, contract applyKept]
- [x] CHK021 - Is the no-genre and two-genre sentence case defined without a preset list? [Spec Clarifications, Edge Cases]

## Non-Functional, Privacy and Testing

- [x] CHK022 - Is it stated that tests use captured or mock replies only and mocks are never reported as real models? [Spec FR-016]
- [x] CHK023 - Are accessibility needs of the brief editor stated (keyboard, non-colour marks)? [Spec FR-002]
- [x] CHK024 - Is the Qt-free boundary of the flow stated? [Spec FR-016, plan Constitution Check]
- [x] CHK025 - Is a performance bound given for brief, check and comparison? [plan Technical Context]

## Notes

- Reviewed by the feature agent against spec, plan, research, data model and contract on 2026-12-15. Gaps found and fixed
  in the spec before ticking: reply size limit, locks meaning, keyboard and non-colour marks, declined repair outcome,
  errors-remain outcome, the two proof sentences. `/speckit-implement` reads these markers and does not change them.
