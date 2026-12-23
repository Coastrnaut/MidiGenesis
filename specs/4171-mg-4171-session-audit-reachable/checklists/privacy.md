# Privacy Checklist: kept audit transcript (MG-4171 part A)

**Purpose**: Unit tests for the requirements on what the kept transcript holds
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement text meets the item. It does not mean the code is done. Boxes
stay open until a reader who did not write the spec judges them (lead rule 2026-12-22).

## Requirement Completeness

- [x] CHK001 - Are all places a tool call can appear in an exchange (answer tool calls, request assistant turns, request tool results) named as redacted? [Completeness, Spec §FR-001, §FR-002] (right, rechecks/round3-boxes-l.md: FR-001 the kept answer calls, FR-002 calls and results in the request turns)
- [x] CHK002 - Is it stated which parts of a tool call stay unchanged (name, id, object keys, numbers, booleans, null)? [Completeness, Spec §FR-001] (right, rechecks/round3-boxes-l.md: last sentence of FR-001; Edge Cases 1)
- [x] CHK003 - Is the kind of private value covered (paths, e-mail addresses, keys, personal names) tied to the one existing text redaction rather than a new list? [Completeness, Spec §SC-001, Plan R1] (right, rechecks/round3-boxes-l.md: SC-001 the kinds; FR-001 the same text redaction, one shared rule)
- [x] CHK004 - Is the treatment of thinking blocks in requests stated? [Completeness, Spec §Clarifications] (right, rechecks/round3-boxes-l.md: Clarifications 2 "never logged, hashed or written")
- [x] CHK005 - Is the behaviour with the transcript switched off stated for tool calls and tool results too, not only for text? [Completeness, Spec §FR-004] (right, rechecks/round3-boxes-l.md: FR-004)

## Requirement Clarity

- [x] CHK006 - Is "redacted like text" defined as the same redaction the answer text gets, so the two cannot drift? [Clarity, Spec §FR-001] (right, rechecks/round3-boxes-l.md: FR-001)
- [x] CHK007 - Is the line form of tool calls and tool results in the kept request text given exactly, including the error mark? [Clarity, Spec §Clarifications, Data model] (right, rechecks/round3-boxes-l.md: Clarifications 1; data-model.md)
- [x] CHK008 - Is the flag's meaning defined as one rule (any part a replay serves back was changed by redaction) rather than a list that could miss a part? [Clarity, Spec §FR-003] (right in the second reading of rechecks/round3-boxes-l.md, 2026-12-23: the question asks for FR-003's own rule, "any part a replay serves back"; first reading wrong: the question asked for "any kept part")
- [x] CHK009 - Is "changed by redaction" defined for the request text, given that the kept request text has no unredacted twin stored? [Clarity, Ambiguity, Spec §FR-003] (right, rechecks/round3-boxes-l.md: FR-003, redaction of the request does not set the flag; it shows by its markers, US2-AC2)

## Requirement Consistency

- [x] CHK010 - Do the user stories, FR-003 and SC-002 name the same four flag cases? [Consistency, Spec §US2, §SC-002] (right, rechecks/round3-boxes-l.md: US2 Independent Test, SC-002; FR-003 gives the same four results)
- [x] CHK011 - Is the widened flag meaning consistent with what a replay reports (MG-180 replay warning)? [Consistency, Spec §US2 AS4, §Assumptions] (right, rechecks/round3-boxes-l.md: US2-AC4, Assumptions 2)
- [x] CHK012 - Is the claim that hashes are unchanged consistent with redacting the kept copy only? [Consistency, Spec §FR-005] (right, rechecks/round3-boxes-l.md: FR-005, Edge Cases 6)

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-001 be checked by searching the serialised audit for each planted value? [Measurability, Spec §SC-001] (right, rechecks/round3-boxes-l.md: SC-001)
- [x] CHK014 - Does SC-004 name which existing assertions must keep their values? [Measurability, Spec §SC-004] (right, rechecks/round3-boxes-l.md: SC-004)

## Scenario and Edge Case Coverage

- [x] CHK015 - Are tool inputs that are not objects (array, string, number, null) covered? [Edge Case, Spec §Edge Cases] (right, rechecks/round3-boxes-l.md: Edge Cases 1)
- [x] CHK016 - Are nested values at any depth covered? [Edge Case, Spec §US1 Independent Test, Plan R2] (right, rechecks/round3-boxes-l.md: FR-001 "at any depth")
- [x] CHK017 - Is a private value placed in an object key addressed (kept as sent) and its risk stated? [Edge Case, Gap, Spec §Edge Cases] (right, rechecks/round3-boxes-l.md: Edge Cases 4)
- [x] CHK018 - Is reading an audit written before this change covered (fields, version, stored flag)? [Coverage, Spec §FR-006, §Edge Cases] (right, rechecks/round3-boxes-l.md: FR-006, last edge case)
- [x] CHK019 - Is the replay of a redacted tool call (what input is served back) stated? [Coverage, Spec §Clarifications] (right, rechecks/round3-boxes-l.md: Clarifications 3)

## Non-Functional, Dependencies and Scope

- [x] CHK020 - Is the Qt-free and network-free rule for the recorder stated? [Non-Functional, Spec §FR-007] (right, rechecks/round3-boxes-l.md: FR-007)
- [x] CHK021 - Is the split (AC-2 and the accepted score hash in part B) stated with the ruling it needs and who gives it? [Scope, Spec §AC-1 decision] (right, rechecks/round3-boxes-l.md: lines 23-26 of the spec)
- [x] CHK022 - Is the AC-1 decision backed by named file and line references that a reader can check? [Traceability, Spec §AC-1 decision] (wrong in rechecks/round3-boxes-l.md: two of four points had no file; wrong again in its second reading: audit.cpp:137 is not the line at 9562ff2ffb, 116 is; corrected again 2026-12-23; right in rechecks/round3-read-t.md, reader M, 07:20, after the correction db1b2132ba: markAccepted is at audit.cpp:116 at 9562ff2ffb, and provider_factory.cpp:422-432 and 440-441, transcripts.cpp:54, auditstore.cpp:105, 127, 137, 142 are right there too)
- [x] CHK023 - Is it stated that no person can reach this path today, so no test the person's way exists in this part? [Assumption, Plan §Reachability] (right, rechecks/round3-boxes-l.md: plan.md "Reachability"; nothing in src/ sets auditTranscript at 556753f787)

## Credential Names and One Rule (2026-12-23)

- [x] CHK024 - Is every credential name listed, with how spellings are compared (case, `_`, `-`)? [Completeness, Spec §Clarifications 2026-12-23] (right, rechecks/round3-boxes-l.md: second question of 2026-12-23)
- [x] CHK025 - Is it stated what is kept for a number, a list, an object and null under a credential name? [Completeness, Spec §FR-001, §Clarifications 2026-12-23] (right, rechecks/round3-boxes-l.md: FR-001 "of any type except null"; third question)
- [x] CHK026 - Does FR-001 require one rule shared with the send path, so that a later change of the names reaches both? [Consistency, Spec §FR-001] (right, rechecks/round3-boxes-l.md: FR-001 "one shared rule, no second one")
- [x] CHK027 - Is the difference between a credential and the product's own revision `token` stated? [Clarity, Spec §Clarifications 2026-12-23] (right, rechecks/round3-boxes-l.md: second question, last sentence)
- [x] CHK028 - Do FR-003 and the edge cases agree on the flag for a value that already is `[secret]`? [Consistency, Spec §FR-003, §Edge Cases] (right, rechecks/round3-boxes-l.md: FR-003 "differs from the same part as received"; Edge Cases 2)
- [x] CHK029 - Does SC-001 name the saved file as well as the kept record as a place where no planted value may stand? [Measurability, Spec §SC-001] (right, rechecks/round3-boxes-l.md: SC-001 "or the saved audit file")
- [x] CHK030 - Is it stated what happens to a file written before this rule? [Coverage, Spec §Edge Cases] (right, rechecks/round3-boxes-l.md: Edge Cases 3)
- [x] CHK031 - Which public page names this behaviour, and does it change with this feature? [Completeness, Plan, docs/guides/ai-composer.md "Transcripts and replay"] (right, rechecks/round3-boxes-l.md: plan.md source list names docs/guides/ai-composer.md; changed)

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
