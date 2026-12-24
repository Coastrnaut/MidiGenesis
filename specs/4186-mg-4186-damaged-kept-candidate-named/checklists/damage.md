# Damaged Kept Record Checklist: A damaged kept candidate is named and the rest stay usable

**Purpose**: Requirements quality for MG-4186 (reading kept candidates past damaged records)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all per-record failure kinds that must be set aside listed, and separated from whole-store failures? [Completeness, Spec §FR-001, §FR-008] (met: Met: FR-001 lists fetch, read, match and restore failures; FR-008 keeps store-wide failures failing.) (reader ae11, 2026-12-23)
- [x] CHK002 - Is each damaged record's reason code tied to the failing check? [Completeness, Spec §FR-002] (met: Met: FR-002 gives the code per check (store code, candidate.record, candidate.altered, restore code).) (reader ae11, 2026-12-23)
- [x] CHK003 - Are both places (the tab and the command line) given requirements for the damaged list? [Completeness, Spec §FR-006, §FR-007] (met: Met: FR-006 (tab) and FR-007 (command line).) (reader ae11, 2026-12-23)
- [x] CHK004 - Is the command's syntax, default branch, output fields and exit code specified? [Completeness, Spec §FR-007, Clarifications] (met: Met: FR-007 and the clarification: syntax, main by default, fields, exit 0 / shared open-failure exits.) (reader ae11, 2026-12-23)

## Requirement Clarity

- [x] CHK005 - Is "its number" defined precisely enough that two readers count the same? [Clarity, Spec §FR-002] (met: Met: FR-002 defines the 1-based position among the branch's kept records in keeping order; research R2 adds that discarded ones keep their number.) (reader ae11, 2026-12-23)
- [x] CHK006 - Is "nothing is deleted" stated as no delete, rewrite or addition of stored records and events? [Clarity, Spec §FR-004] (met: Met: FR-004 "MUST NOT delete, rewrite or add any stored record or event".) (reader ae11, 2026-12-23)
- [x] CHK007 - Is the refusal for applying or discarding a damaged record named by its code and by the tab's behaviour? [Clarity, Spec §FR-005] (met: Met: FR-005 names candidate.unknown and the disabled Apply and Discard.) (reader ae11, 2026-12-23)
- [x] CHK008 - Is the place of damaged rows in the tab stated? [Clarity, Spec §FR-006, Clarifications] (met: Met: FR-006 and the clarification: after the readable rows in number order.) (reader ae11, 2026-12-23)

## Requirement Consistency

- [x] CHK009 - Do FR-003 (readable ones unchanged) and FR-006 (extra rows) agree on the order of the readable rows? [Consistency] (met: Met: FR-003 keeps order and states; FR-006 puts damaged rows after them, so no conflict.) (reader ae11, 2026-12-23)
- [x] CHK010 - Are the scope limits (validate, health, MCP and the child edit out) consistent between Clarifications and Assumptions? [Consistency] (met: Met: both say validate and health unchanged; Assumptions add MCP and the child edit as out of scope.) (reader ae11, 2026-12-23)

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria counts (2 of 2, 1 of 1, 0, 0) objectively measurable? [Measurability, Spec §SC-001..004] (met: Met: SC-001..004 are fixed counts on a fixed planted song.) (reader ae11, 2026-12-23)
- [x] CHK012 - Does each acceptance scenario name a planted fault its test must catch? [Acceptance Criteria, Spec §SC-005] (met: Met: SC-005 names the planted faults; quickstart maps each test to one.) (reader ae11, 2026-12-23)

## Scenario and Edge Case Coverage

- [x] CHK013 - Are all-damaged, damaged parent, discarded, re-kept, store failure and old records covered? [Coverage, Spec §Edge Cases] (met: Met: Edge Cases list the six.) (reader ae11, 2026-12-23)
- [x] CHK014 - Is the no-damage case defined for the command (empty list, no line)? [Coverage, Spec §US2.3] (met: Met: US2 scenario 3.) (reader ae11, 2026-12-23)

## Non-Functional

- [x] CHK015 - Is it required that the words never contain stored record bytes? [Security, Spec §FR-009] (met: Met: FR-009.) (reader ae11, 2026-12-23)
- [x] CHK016 - Is it stated that reading opens the song read-only and contacts nothing? [Non-Functional, Spec §FR-007, Plan Constitution Check] (met: Met: FR-007 says read-only; the plan's Constitution Check says nothing is contacted.) (reader ae11, 2026-12-23)

## Dependencies & Assumptions

- [x] CHK017 - Are the other agents' areas that must not change, and slot 6's agreement, recorded? [Assumption, Spec §Assumptions] (met: Met: Assumptions name candidate_record.cpp, apply/undo/approvals and slot 6's agreement of 2026-12-22.) (reader ae11, 2026-12-23)
- [x] CHK018 - Which public page names this behaviour, and does it change with this feature? [Docs, Gap] (docs/cli/README.md:4118 describes the `candidates` command; the short table has no `candidates` row; no page describes the damaged row in the tab) -> wrong, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md: the Kept candidates tab was on no page; HH's paragraph added to docs/guides/professional.md after "Promote a candidate"; open for a second look (right on second look, reader GG round 2 at 96d06b42c9, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md: professional.md:1054-1055 true of candidate_flow_panel.cpp:118-137) (reader ae11, 2026-12-23)
