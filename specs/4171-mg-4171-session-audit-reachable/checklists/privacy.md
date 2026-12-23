# Privacy Checklist: kept audit transcript (MG-4171 part A)

**Purpose**: Unit tests for the requirements on what the kept transcript holds
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement text meets the item. It does not mean the code is done. Boxes
stay open until a reader who did not write the spec judges them (lead rule 2026-12-22).

## Requirement Completeness

- [ ] CHK001 - Are all places a tool call can appear in an exchange (answer tool calls, request assistant turns, request tool results) named as redacted? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is it stated which parts of a tool call stay unchanged (name, id, object keys, numbers, booleans, null)? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the kind of private value covered (paths, e-mail addresses, keys, personal names) tied to the one existing text redaction rather than a new list? [Completeness, Spec §SC-001, Plan R1]
- [ ] CHK004 - Is the treatment of thinking blocks in requests stated? [Completeness, Spec §Clarifications]
- [ ] CHK005 - Is the behaviour with the transcript switched off stated for tool calls and tool results too, not only for text? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK006 - Is "redacted like text" defined as the same redaction the answer text gets, so the two cannot drift? [Clarity, Spec §FR-001]
- [ ] CHK007 - Is the line form of tool calls and tool results in the kept request text given exactly, including the error mark? [Clarity, Spec §Clarifications, Data model]
- [ ] CHK008 - Is the flag's meaning defined as one rule (any part a replay serves back was changed by redaction) rather than a list that could miss a part? [Clarity, Spec §FR-003]
- [ ] CHK009 - Is "changed by redaction" defined for the request text, given that the kept request text has no unredacted twin stored? [Clarity, Ambiguity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK010 - Do the user stories, FR-003 and SC-002 name the same four flag cases? [Consistency, Spec §US2, §SC-002]
- [ ] CHK011 - Is the widened flag meaning consistent with what a replay reports (MG-180 replay warning)? [Consistency, Spec §US2 AS4, §Assumptions]
- [ ] CHK012 - Is the claim that hashes are unchanged consistent with redacting the kept copy only? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK013 - Can SC-001 be checked by searching the serialised audit for each planted value? [Measurability, Spec §SC-001]
- [ ] CHK014 - Does SC-004 name which existing assertions must keep their values? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are tool inputs that are not objects (array, string, number, null) covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Are nested values at any depth covered? [Edge Case, Spec §US1 Independent Test, Plan R2]
- [ ] CHK017 - Is a private value placed in an object key addressed (kept as sent) and its risk stated? [Edge Case, Gap, Spec §Edge Cases]
- [ ] CHK018 - Is reading an audit written before this change covered (fields, version, stored flag)? [Coverage, Spec §FR-006, §Edge Cases]
- [ ] CHK019 - Is the replay of a redacted tool call (what input is served back) stated? [Coverage, Spec §Clarifications]

## Non-Functional, Dependencies and Scope

- [ ] CHK020 - Is the Qt-free and network-free rule for the recorder stated? [Non-Functional, Spec §FR-007]
- [ ] CHK021 - Is the split (AC-2 and the accepted score hash in part B) stated with the ruling it needs and who gives it? [Scope, Spec §AC-1 decision]
- [ ] CHK022 - Is the AC-1 decision backed by named file and line references that a reader can check? [Traceability, Spec §AC-1 decision]
- [ ] CHK023 - Is it stated that no person can reach this path today, so no test the person's way exists in this part? [Assumption, Plan §Reachability]

## Credential Names and One Rule (2026-12-23)

- [ ] CHK024 - Is every credential name listed, with how spellings are compared (case, `_`, `-`)? [Completeness, Spec §Clarifications 2026-12-23]
- [ ] CHK025 - Is it stated what is kept for a number, a list, an object and null under a credential name? [Completeness, Spec §FR-001, §Clarifications 2026-12-23]
- [ ] CHK026 - Does FR-001 require one rule shared with the send path, so that a later change of the names reaches both? [Consistency, Spec §FR-001]
- [ ] CHK027 - Is the difference between a credential and the product's own revision `token` stated? [Clarity, Spec §Clarifications 2026-12-23]
- [ ] CHK028 - Do FR-003 and the edge cases agree on the flag for a value that already is `[secret]`? [Consistency, Spec §FR-003, §Edge Cases]
- [ ] CHK029 - Does SC-001 name the saved file as well as the kept record as a place where no planted value may stand? [Measurability, Spec §SC-001]
- [ ] CHK030 - Is it stated what happens to a file written before this rule? [Coverage, Spec §Edge Cases]
- [ ] CHK031 - Which public page names this behaviour, and does it change with this feature? [Completeness, Plan, docs/guides/ai-composer.md "Transcripts and replay"]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
