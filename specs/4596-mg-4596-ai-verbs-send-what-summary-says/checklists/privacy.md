# Privacy Requirements Checklist: The AI verbs send what the privacy summary says

**Purpose**: Unit tests for the requirements of MG-4596 (privacy, outbound text, shown text, owner gates)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough; it says nothing about the code. The writer left
every box open (group brief, rules 5 and 8).

## Requirement Completeness

- [x] CHK001 - Are all places in a verb request where the title can appear named (song text, plain event lines, locks, maps, critique)? [Completeness, Spec §FR-001] (reader T1R, 2026-12-24: right, after the fix: FR-001 now names the chart title line, chart.h:258, which the old Clarification let through)
- [x] CHK002 - Are all places where a track name can appear named, including the locks text and the maps? [Completeness, Spec §FR-002] (reader T1R, 2026-12-24: right, after the fix: FR-002 now names plain event lines, chart lane name= values, scope and critique as well; verbs.cpp:296, :483, :501)
- [x] CHK003 - Is every verb that sends a song covered, and is the Create verb's exclusion stated with its reason? [Coverage, Spec §Clarifications] (reader T1R, 2026-12-24: right; Create sends no song, verbs.cpp:706)
- [x] CHK004 - Are both routes (Claude API and Claude Code) named in each outbound-text requirement? [Completeness, Spec §FR-001, §FR-002] (reader T1R, 2026-12-24: right, both routes now named by name in FR-001 and FR-002)
- [x] CHK005 - Is what the call record and an opted-in transcript keep after renaming specified? [Completeness, Spec §FR-009] (reader T1R, 2026-12-24: right; FR-009 now also says the raw reply is stored only with transcripts on and the map is never stored)

## Requirement Clarity

- [x] CHK006 - Is the withheld title form given exactly, and does it match the form the summary already promises? [Clarity, Spec §Words] (reader T1R, 2026-12-24: right; `(title withheld)` as privacy.cpp:152 writes it and privacy_summary.cpp:61 promises)
- [x] CHK007 - Is the role-name form (role and number, order of numbering) defined so that a test can predict it? [Clarity, Spec §Edge Cases] (reader T1R, 2026-12-24: right, after the fix: Words defines `<role> <n>` per role from 1, as privacy.cpp:304-315; the edge case that contradicted effectiveTrackAliases is corrected)
- [x] CHK008 - Is "the whole song" defined (which parts of the song are in the request)? [Clarity, Spec §FR-004, §FR-005] (reader T1R, 2026-12-24: right; Facts list notes as MGL or chart text, locks, maps, critique, verbs.cpp:705-716)

## Requirement Consistency

- [ ] CHK009 - Do the proposed summary sentence (FR-005) and the pages (FR-007) say the same thing? [Consistency] (reader T1R, 2026-12-24: open, waits for the owner's text: FR-005's sentence or its fallback must be chosen before the page wording can be compared)
- [x] CHK010 - Is FR-004 (whole song stays) consistent with the "Not sent" statements that remain? [Consistency, Spec §FR-004, §FR-005] (reader T1R, 2026-12-24: right; only title, track names and metadata stay "Not sent", none of which is a note)
- [ ] CHK011 - Is the decision that chart text and its comments are sent as they are reflected in the summary text? [Consistency, Spec §Clarifications] (reader T1R, 2026-12-24: open, waits for the owner's text; the comments clause was added to the proposed FR-005 sentence, which the owner has not yet approved)

## Owner Gates

- [x] CHK012 - Is every change to text sent to an AI marked as waiting for the owner, with what happens until the yes? [Completeness, Spec §FR-003] (reader T1R, 2026-12-24: right, after the fix: FR-003 now says nothing changes until the yes and what a decline does)
- [x] CHK013 - Is every changed shown sentence written out in full for the owner, with a fallback if FR-003 is declined? [Clarity, Spec §FR-005] (reader T1R, 2026-12-24: right; both sentences are in full in FR-005)
- [x] CHK014 - Is it stated where and how the owner's yes is recorded? [Traceability, Spec §FR-003] (reader T1R, 2026-12-24: right, after the fix: "this spec's notes" named no section; FR-003 now names an "Owner decisions" section and the ledger notes)

## Acceptance Criteria Quality

- [x] CHK015 - Can SC-001 and SC-002 be measured from captured outbound text without a network or a `claude` process? [Measurability, Spec §Assumptions] (reader T1R, 2026-12-24: right; the API route test records requests through a stand-in, test_api_verb_route.cpp:119, and the verbs GUI test uses stand-ins, test_ai_verbs_gui.cpp:152)
- [x] CHK016 - Does the planted fault of SC-003 turn exactly one named check red? [Measurability, Spec §SC-003, §FR-008] (reader T1R, 2026-12-24: right, after the fix: the route tests T003/T004 also go red, so SC-003 now names, per plant, exactly which tests turn red, and its logs; FR-008 and T008 agree on tests/unit/test_privacy.cpp; plants added for the MGL path, chart names, locks, role-name replies, the name map and the comments clause, tasks T011 and T015)
- [x] CHK017 - Are the acceptance scenarios written with concrete inputs (title, track names) and outcomes? [Acceptance Criteria, Spec §User Story 1] (reader T1R, 2026-12-24: right; "Winter Letters", "Anna's bass", "Lead")

## Scenario and Edge Case Coverage

- [x] CHK018 - Are the settings-on cases (title shared, names shared, one of each) covered? [Coverage, Spec §User Story 1] (reader T1R, 2026-12-24: right, after the fix: scenario 5 adds the one-of-each rows)
- [x] CHK019 - Is a reply that uses the person's real track name (not the role name) addressed? [Edge Case, Gap] (reader T1R, 2026-12-24: right; Edge Cases, mapped as today)
- [x] CHK020 - Are a song without a title, duplicate roles and a name equal to a role name addressed? [Edge Case, Spec §Edge Cases] (reader T1R, 2026-12-24: right, after the fix: "still replaced" contradicted the plan's reuse of effectiveTrackAliases, privacy.cpp:321; now left as it is)
- [x] CHK021 - Is a redaction secret that is also a track name addressed (which runs first)? [Edge Case, Gap] (reader T1R, 2026-12-24: right; names first, privacy.cpp:386)

## Dependencies and Assumptions

- [x] CHK022 - Is the dependency on MG-2356's summary and MG-611's role names stated? [Dependency, Spec §Input] (reader T1R, 2026-12-24: right, after the fix: an Assumptions line now states both)
- [x] CHK023 - Is the assumption that the stand-in providers capture both routes' text stated and checkable? [Assumption] (reader T1R, 2026-12-24: right; Assumptions line 1, checkable in the two test files)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
