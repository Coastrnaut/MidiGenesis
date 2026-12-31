# Privacy Requirements Checklist: No raw track name in text sent to a model

**Purpose**: Unit tests for the requirements on withheld and private track names in model-bound text (MG-4717)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement text satisfied, not that code is done. Every box is left open for
the implementing agent's review before /speckit-analyze (CLAUDE.md, lesson 2026-12-03).

## Requirement Completeness

- [x] CHK001 - Are all three fallback cases (0 matches, 2+ matches, track missing from the snapshot) given an explicit output? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is every model-bound field of the window request (track, task, issue lines, issues) covered by a requirement? [Completeness, Spec §FR-003] [Reopened 2026-12-25: outside judge J4717 did not pass it (C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md); spec revised, left open for research's re-check] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK003 - Is the private-marked track case required both at route level and at the formatter level? [Completeness, Spec §FR-005]
- [x] CHK004 - Does the audit requirement name a minimum site list and a search method for the rest? [Completeness, Spec §FR-006]
- [x] CHK005 - Is the unparsable-draft line covered by the same rule as the issue lines? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 - Are the neutral-place words given verbatim, including the "counted from 0" wording? [Clarity, Spec §FR-002, contracts/window-place.md]
- [x] CHK007 - Is "sent name" defined once and used the same way across spec, plan and contract? [Clarity, Spec §Key Entities] [Ticked 2026-12-30, independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34c.md, sha256 81016a0246, read at 68949b46b3; the sentence is unchanged since] [Reopened 2026-12-30: C:/GIT/MidiGenesis-tmp/closeout/reads-g34b.md, sha256 c6da4c15e4, read at db82fdb4f3: no (Key Entities gave a safe form to cut names only); spec mended, open until the reader reads it again] [Reopened 2026-12-25: outside judge J4717 did not pass it (C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md); spec revised, left open for research's re-check] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK008 - Is "model-bound" defined (request text, tool results, tool inputs of earlier turns) so audit rows can be classified without judgment calls? [Ambiguity, Spec §FR-006]
- [x] CHK009 - Are the allowed audit decisions a closed list with the reason each needs? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK010 - Do FR-002 and the Clarifications agree that the window's name string is never a fallback? [Consistency, Spec §FR-002, §Clarifications]
- [x] CHK011 - Is SC-003 (unchanged bytes for unique plain names) consistent with FR-003's change of the task field? [Consistency, Spec §SC-003, §FR-003] [Reopened 2026-12-25: outside judge J4717 did not pass it (C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md); spec revised, left open for research's re-check] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK012 - Is the sharing setting treated the same in the edge cases, FR-004 and the Clarifications? [Consistency, Spec §FR-004]
- [x] CHK013 - Does the spec avoid changing MG-4303's route refusal while relying on it? [Consistency, Spec §FR-005, §Assumptions]

## Acceptance Criteria Quality

- [x] CHK014 - Are the outbound bytes defined as the bytes after the privacy layer, as the provider receives them? [Measurability, Spec §US1, §FR-007]
- [x] CHK015 - Is "no raw name" defined for short names (whole word) and for JSON-escaped forms? [Measurability, Spec §US1 AS3] [Reopened 2026-12-25: outside judge J4717 did not pass it (C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md); spec revised, left open for research's re-check] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK016 - Are all five plants tied to a success criterion with a count? [Acceptance Criteria, Spec §SC-001, §SC-002] [Reopened 2026-12-25: outside judge J4717 did not pass it (C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md); spec revised, left open for research's re-check] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-c.md]
- [x] CHK017 - Is "zero sends" for the marked song measurable as a provider request count? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are names with control characters, line breaks and over-long names addressed? [Edge Case, Spec §US1 AS4] [Reopened 2026-12-25: outside judge J4717 did not pass it (C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md); spec revised, left open for research's re-check] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK019 - Is a role-name track name (skipped by the alias layer) addressed? [Edge Case, Gap]
- [x] CHK020 - Is the case of a track id that differs between the reference and the base snapshot addressed? [Edge Case, research.md R2]
- [x] CHK021 - Are callers outside the product route (the experiment tool's formatter call) required to pass the track id too? [Coverage, plan.md Design 1]

## Non-Functional, Wording and Versioning

- [x] CHK022 - Is the change of the repair-turn text hash required to be recorded, and are runs with different hashes kept apart? [Traceability, Spec §FR-008]
- [x] CHK023 - Is it stated which new text is model-facing and which is person-visible, with owner wording marked for the latter? [Clarity, Spec §FR-009]
- [x] CHK024 - Is the Qt-free core constraint stated? [Non-Functional, Spec §FR-010]
- [x] CHK025 - Is telling research before the hash change lands a stated requirement or only a plan note? [Dependency, research.md R4]

## Dependencies and Assumptions

- [x] CHK026 - Are the overlaps with MG-4303, MG-3551, MG-179/611 and MG-3817 named with who owns what? [Dependency, research.md R6]
- [x] CHK027 - Is the proposed follow-up for chart repair's lane list stated with an owner (the lead) and a trigger? [Assumption, research.md R5 row 15]

## Lead addition: shared names cut before redaction (FR-011)

- [x] CHK028 - Is the order "the person's policy, then the cut" stated for every place a sent name is cut? [Completeness, Spec §FR-011] [Reopened 2026-12-25: outside judge J4717 did not pass it (C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md); spec revised, left open for research's re-check] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK029 - Is "fragment" defined measurably (prefixes of 3+ characters, case-insensitive)? [Measurability, Spec §SC-005] [Reopened 2026-12-25: outside judge J4717 did not pass it (C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md); spec revised, left open for research's re-check] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK030 - Is the way back from an answer that names the safe form required? [Coverage, Spec §FR-011]
- [x] CHK031 - Is the unchanged-bytes case (short names, no listed terms) required? [Consistency, Spec §FR-011, §SC-003] [Ticked 2026-12-30, independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1 (kept as reads-g34d-block1.md, sha256 e95547ca30), read at aeca7391c1; spec.md is unchanged since] [Reopened 2026-12-30: C:/GIT/MidiGenesis-tmp/closeout/reads-g34b.md, sha256 c6da4c15e4, read at db82fdb4f3: no (US4-3, FR-011 and FR-010 against US4-4 and FR-012); spec mended, open until the reader reads it again]

## Revision after outside judge J4717 (2026-12-25; open for research's re-check)

- [x] CHK032 - Is the sent `task` field required never to be built from a name, with its exact form (`track<i>@<from>-<to>`, `track@<from>-<to>`) and pattern stated? [Completeness, Spec §FR-003, Clarifications J4717] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK033 - Is it explicit that the internal window key stays unchanged and is never sent, and is SC-003 consistent with the changed `task` field? [Consistency, Spec §FR-003, §SC-003] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md] [Reopened 2026-12-28: the outside reader found that FR-003 and FR-008 contradict (C:/GIT/MidiGenesis-tmp/closeout/converge-4717-g14.md, F4); both revised since, open for a new reading] [Ticked 2026-12-28: confirmed by the outside reader at 76a6fbe416 in C:/GIT/MidiGenesis-tmp/closeout/converge-4717-g14.md, "Second reading", Requirements and boxes; FR-003, SC-003 and the sentences of FR-008 on the key are unchanged since]
- [x] CHK034 - Is "no raw name or fragment" defined so that a word joined with `_` counts (word boundary = any character that is not a letter or digit), with a substring search in name-derived fields? [Measurability, Spec §FR-007, §SC-005] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-c.md]
- [x] CHK035 - Is the FR-011 trigger defined as every numbered (cut) sent name, including 59-64-byte names that are not plain? [Clarity, Spec §FR-011, Edge Cases] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK036 - Is each plant required to fail with the fix removed, and are the plants that would pass without it (chain a duplicates, a unique control-character name, a doubled private name) replaced or limited to the chains where they discriminate? [Acceptance Criteria, Spec §US1, §US2, §SC-001] [Kept open 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md; revised since, for research's judgement on the built result] [Ticked 2026-12-28: confirmed by the outside reader at e2c97c9be4 in C:/GIT/MidiGenesis-tmp/closeout/converge-4717-g14.md, "Checklists, box by box"; the plants' runs are in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/plants-c/summary.txt]
- [x] CHK037 - Is the way planted names reach the route stated (the route's own builders and provider chain on planted base snapshots; the real-route tests for SC-003 and the id match)? [Completeness, Spec Clarifications J4717] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK038 - Is the renamed-track case split by whether the window's id is still in the base snapshot, with the outcome per chain? [Consistency, Spec §US1 AS2, AS2b, contracts/window-place.md] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK039 - Is the requirement for a unique private-marked track with a draft entry naming it stated (FR-005 "also when that name is unique")? [Coverage, Spec §US2] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK040 - Is the rule that a track id of 0 means "unknown", and that test songs and the canonical song use nonzero ids, stated with the effect on the text hash? [Clarity, Spec Edge Cases, Plan Design 5] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK041 - Is the consent preview required to show the bytes that are sent (the safe form), with what happens when a preview is built without the song tracks? [Completeness, Spec §FR-011] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK042 - Is the effect of the changed bytes on recorded plan approvals (decision 201) stated as the intended safe direction? [Assumption, Spec Assumptions] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]
- [x] CHK043 - Are the plan-feedback turn, the caller's draft validator, the window tool results and the raw lane names of chart repair each an audit row with one decision from the closed list? [Coverage, Spec §FR-006, research.md R5 rows 15, 17a-17d] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-c.md]
- [x] CHK044 - Is the limit of FR-004 ("safe on its own") for the window tool results stated rather than implied? [Clarity, Spec §FR-004] [Ticked 2026-12-25 per research re-check C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md]

## Notes

- /speckit-implement reads checklist state but does not modify markers.
- Outside review (2026-12-25): all 31 items ticked after these fixes: FR-002/contract (a unique sent name under 3 characters or
  a track with a private part is named by position; entry lines leave such names out) for CHK015, CHK003, FR-005; FR-003 (issues
  are codes only) for CHK002; FR-006 (closed decision list, search method) for CHK004, CHK009; Key Entities (model-bound text,
  sent name after the privacy layer) for CHK007, CHK008; FR-007 (whole word, JSON-escaped, every attempt) for CHK014, CHK015;
  FR-008 (separate arms, research told before the join) for CHK022, CHK025; SC-003 narrowed for CHK011; Assumptions name
  MG-179/611 and MG-3817 for CHK026; FR-011 (policy first, today's cut kept, collision rule, 200-byte cut of other names as
  audit row 16) for CHK028, CHK031; US4 and SC-005 define a fragment as a whole word for CHK029. Plan: Testing names the three
  provider chains and the evidence logs in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/.
- Revision after `converge-4717-g14.md` (2026-12-28): FR-003, FR-008 and FR-012 changed, US5, US4 AS5, SC-006 and SC-007 are new, and
  research.md R5 has a third reading. No item above asks about the records' window name or about the program's own names; the
  next outside reader is asked to judge both beside CHK033.
- J4717 revision (2026-12-25): CHK002, 007, 011, 015, 016, 018, 028 and 029 reopened, and CHK032-CHK044 added open; all are left for research's re-check against the revised spec (judge report C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md).
